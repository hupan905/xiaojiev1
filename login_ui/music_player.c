#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"
#include "music_player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <pthread.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/soundcard.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define MAX_MP3_FRAMES 25000

static struct {
    int16_t* audio_data;
    int audio_data_samples;
    int total_seconds;
    int sample_rate;
    int channels;
    int current_sample;
    bool is_playing;
    bool is_paused;
    bool song_finished;
    int volume;
    int dsp_fd;
    pthread_mutex_t audio_mutex;
    char current_song_name[128];
    int current_song_index;
    char base_path[512];
    int song_durations[256];
    bool using_demo_tone;
    int demo_tone_phase;

    uint8_t* mp3_file_data;
    int mp3_file_size;
    int mp3_frame_count;
    int mp3_frame_sample_offsets[MAX_MP3_FRAMES];
    int mp3_frame_byte_offsets[MAX_MP3_FRAMES];
    bool is_mp3_mode;

    mp3dec_t mp3_dec;
    int mp3_cur_frame;
    int mp3_cur_frame_sample_off;
    int16_t mp3_decode_buf[MINIMP3_MAX_SAMPLES_PER_FRAME];
    int mp3_decode_buf_samples;
    int mp3_decode_buf_read_pos;
} g;

static const char* song_list[] = { "\xb0\xae\xce\xd2\xbb\xb9\xca\xca\xc7\xcb\xfb", "\xcf\xc2\xcd\xea\xd5\xe2\xb3\xa1\xd3\xea" };
static const char* song_filenames[] = { "M500000hCulp3ii9ln.mp3", "M500002FsceO4WxKyF.mp3" };
static const int song_count = 2;

static void get_full_path(char* buf, size_t size, const char* name) {
    if (!buf || !size) return; buf[0]='\0';
    if (g.base_path[0]) snprintf(buf,size,"%s/%s",g.base_path,name);
    else snprintf(buf,size,"./music/%s",name);
}

typedef struct {
    int sample_rate;
    int channels;
    int bits_per_sample;
    int16_t* pcm_data;
    int pcm_samples;
    int num_frames;
    int total_seconds;
} wav_file_t;

static int load_wav(const char* path, wav_file_t* wf) {
    memset(wf,0,sizeof(*wf));
    FILE* f=fopen(path,"rb");
    if(!f){fprintf(stderr,"[Music] Cannot open: %s\n",path);return -1;}

    unsigned char hdr[44];
    if(fread(hdr,1,44,f)<44){fclose(f);return -1;}

    if(memcmp(hdr,"RIFF",4)!=0||memcmp(hdr+8,"WAVE",4)!=0){
        fprintf(stderr,"[Music] Not a WAV file: %s\n",path);fclose(f);return -1;}
    int fmt_size=*(int*)(hdr+16);
    short fmt_code=*(short*)(hdr+20);
    wf->channels=*(short*)(hdr+22);
    wf->sample_rate=*(int*)(hdr+24);
    wf->bits_per_sample=*(short*)(hdr+34);

    if(fmt_code!=1){
        fprintf(stderr,"[Music] Not PCM WAV (format=%d): %s\n",fmt_code,path);fclose(f);return-1;}
    if(wf->bits_per_sample!=16){
        fprintf(stderr,"[Music] Only 16bit supported (%dbit): %s\n",wf->bits_per_sample,path);fclose(f);return-1;}

    long pos=12+8+fmt_size;
    fseek(f,pos,SEEK_SET);
    char chunk_id[4];int chunk_size;
    while(fread(chunk_id,1,4,f)==4&&fread(&chunk_size,4,1,f)==1){
        if(memcmp(chunk_id,"data",4)==0)break;
        fseek(f,chunk_size,SEEK_CUR);
    }
    if(memcmp(chunk_id,"data",4)!=0){fprintf(stderr,"[Music] No data chunk\n");fclose(f);return-1;}

    int data_bytes=chunk_size;
    wf->pcm_samples=data_bytes/sizeof(int16_t);
    wf->num_frames=wf->pcm_samples/wf->channels;
    wf->total_seconds=wf->sample_rate>0?wf->num_frames/wf->sample_rate:0;

    wf->pcm_data=(int16_t*)malloc(data_bytes);
    if(!wf->pcm_data){fclose(f);return -1;}
    size_t rd=fread(wf->pcm_data,1,data_bytes,f);
    fclose(f);

    printf("[Music] Loaded WAV: %dHz %dch %dbit %dframes %ds\n",
           wf->sample_rate,wf->channels,wf->bits_per_sample,
           wf->num_frames,wf->total_seconds);
    return 0;
}

static void free_wav(wav_file_t* wf){
    if(wf->pcm_data){free(wf->pcm_data);wf->pcm_data=NULL;}
    memset(wf,0,sizeof(*wf));
}

typedef struct {
    int sample_rate;
    int channels;
    int total_seconds;
    int total_pcm_samples;
} mp3_info_t;

static int load_mp3_scan(const char* path, mp3_info_t* mi) {
    memset(mi,0,sizeof(*mi));
    FILE* f=fopen(path,"rb");
    if(!f){fprintf(stderr,"[MP3] Cannot open: %s\n",path);return -1;}

    fseek(f,0,SEEK_END);
    long file_size=ftell(f);
    fseek(f,0,SEEK_SET);
    if(file_size<=0||file_size>100*1024*1024){
        fprintf(stderr,"[MP3] Invalid file size: %ld\n",file_size);fclose(f);return -1;}

    g.mp3_file_data=(uint8_t*)malloc(file_size);
    if(!g.mp3_file_data){
        fprintf(stderr,"[MP3] malloc failed for %ld bytes\n",file_size);
        fclose(f);return -1;
    }
    if((long)fread(g.mp3_file_data,1,file_size,f)!=file_size){
        free(g.mp3_file_data);g.mp3_file_data=NULL;fclose(f);return -1;}
    fclose(f);
    g.mp3_file_size=(int)file_size;

    mp3dec_t dec;
    mp3dec_init(&dec);

    mp3dec_frame_info_t info;
    int total_pcm_samples=0;
    g.mp3_frame_count=0;
    int pos=0;

    while(pos<g.mp3_file_size&&g.mp3_frame_count<MAX_MP3_FRAMES){
        g.mp3_frame_byte_offsets[g.mp3_frame_count]=pos;
        g.mp3_frame_sample_offsets[g.mp3_frame_count]=total_pcm_samples;

        mp3d_sample_t pcm_buf[MINIMP3_MAX_SAMPLES_PER_FRAME];
        int samples=mp3dec_decode_frame(&dec,g.mp3_file_data+pos,g.mp3_file_size-pos,pcm_buf,&info);
        if(samples<=0)break;

        if(g.mp3_frame_count==0){
            mi->sample_rate=info.hz;
            mi->channels=info.channels;
        }
        total_pcm_samples+=samples*info.channels;
        pos+=info.frame_bytes;
        g.mp3_frame_count++;
    }

    if(g.mp3_frame_count==0){
        free(g.mp3_file_data);g.mp3_file_data=NULL;g.mp3_file_size=0;
        fprintf(stderr,"[MP3] No valid frames found in %s\n",path);
        return -1;}

    mi->total_pcm_samples=total_pcm_samples;
    mi->total_seconds=mi->sample_rate>0?total_pcm_samples/(mi->sample_rate*mi->channels):0;

    printf("[MP3] Scanned: %ld bytes, %d frames, %dHz %dch, total %ds (streaming mode)\n",
           file_size,g.mp3_frame_count,mi->sample_rate,mi->channels,mi->total_seconds);
    return 0;
}

static void free_mp3_resources(void){
    if(g.mp3_file_data){free(g.mp3_file_data);g.mp3_file_data=NULL;}
    g.mp3_file_size=0;
    g.mp3_frame_count=0;
    g.is_mp3_mode=false;
}

static void mp3_stream_reset(void){
    mp3dec_init(&g.mp3_dec);
    g.mp3_cur_frame=0;
    g.mp3_cur_frame_sample_off=0;
    g.mp3_decode_buf_samples=0;
    g.mp3_decode_buf_read_pos=0;
}

static int mp3_stream_read_samples(int16_t* out, int max_samples){
    int copied=0;
    while(copied<max_samples){
        if(g.mp3_decode_buf_read_pos<g.mp3_decode_buf_samples){
            int avail=g.mp3_decode_buf_samples-g.mp3_decode_buf_read_pos;
            int need=max_samples-copied;
            int take=avail<need?avail:need;
            memcpy(out+copied,g.mp3_decode_buf+g.mp3_decode_buf_read_pos,take*sizeof(int16_t));
            g.mp3_decode_buf_read_pos+=take;
            copied+=take;
            g.mp3_cur_frame_sample_off+=take/g.channels;
        } else {
            if(g.mp3_cur_frame>=g.mp3_frame_count)return copied;
            int byte_pos=g.mp3_frame_byte_offsets[g.mp3_cur_frame];
            mp3dec_frame_info_t info;
            int samples=mp3dec_decode_frame(&g.mp3_dec,
                g.mp3_file_data+byte_pos,g.mp3_file_size-byte_pos,
                (mp3d_sample_t*)g.mp3_decode_buf,&info);
            if(samples<=0)return copied;
            g.mp3_decode_buf_samples=samples*info.channels;
            g.mp3_decode_buf_read_pos=0;
            g.mp3_cur_frame++;
            g.mp3_cur_frame_sample_off=0;
        }
    }
    return copied;
}

static int oss_open(int rate,int channels){
    if(g.dsp_fd>=0){close(g.dsp_fd);g.dsp_fd=-1;}
    const char* devs[]={"/dev/dsp","/dev/dsp1","/dev/audio","/dev/audio1",NULL};
    for(int i=0;devs[i];i++){
        g.dsp_fd=open(devs[i],O_WRONLY);
        if(g.dsp_fd>=0){printf("[Audio] Opened: %s\n",devs[i]);break;}
    }
    if(g.dsp_fd<0){fprintf(stderr,"[Audio] Cannot open any /dev/dsp device!\n");return -1;}
    int fmt=AFMT_S16_LE;
    ioctl(g.dsp_fd,SNDCTL_DSP_SETFMT,&fmt);
    ioctl(g.dsp_fd,SNDCTL_DSP_CHANNELS,&channels);
    ioctl(g.dsp_fd,SNDCTL_DSP_SPEED,&rate);
    printf("[Audio] Config: %dHz %dch S16_LE\n",rate,channels);
    return 0;
}

static void oss_write_audio(void){
    if(!g.is_playing||g.is_paused||g.dsp_fd<0)return;

    static int16_t mix_buf[4096];
    int write_frames=512;
    float vol=g.volume/100.0f;

    if(g.using_demo_tone){
        for(int i=0;i<write_frames;i++){
            g.demo_tone_phase++;
            double t=(double)g.demo_tone_phase/44100.0;
            int note_freq=((g.demo_tone_phase/(44100/2))%2==0)?440:554;
            int16_t sample=(int16_t)(32000.0*vol*sin(2.0*M_PI*note_freq*t));
            mix_buf[i*2]=sample;
            mix_buf[i*2+1]=sample;
        }
        ssize_t w=write(g.dsp_fd,mix_buf,write_frames*sizeof(int16_t)*2);
        if(w>0)g.current_sample+=(int)(w/(sizeof(int16_t)*g.channels));
        int max_samples=g.sample_rate*g.total_seconds*g.channels;
        if(g.current_sample>=max_samples)g.song_finished=true;
        return;
    }

    if(g.is_mp3_mode){
        int need_samples=write_frames*g.channels;
        int got=mp3_stream_read_samples(mix_buf,need_samples);
        if(got<=0){g.song_finished=true;return;}
        for(int i=0;i<got;i++)
            mix_buf[i]=(int16_t)(mix_buf[i]*vol);
        ssize_t w=write(g.dsp_fd,mix_buf,got*sizeof(int16_t));
        if(w>0)g.current_sample+=(int)(w/(sizeof(int16_t)*g.channels));

        if(g.mp3_cur_frame>=g.mp3_frame_count&&
           g.mp3_decode_buf_read_pos>=g.mp3_decode_buf_samples)
            g.song_finished=true;
        return;
    }

    if(!g.audio_data||g.audio_data_samples<=0)return;
    int avail=g.audio_data_samples-g.current_sample;
    if(avail<=0){g.song_finished=true;return;}
    if(write_frames>avail/g.channels)write_frames=avail/g.channels;
    if(write_frames<=0){g.song_finished=true;return;}

    for(int i=0;i<write_frames*g.channels;i++)
        mix_buf[i]=(int16_t)(g.audio_data[g.current_sample+i]*vol);

    ssize_t w=write(g.dsp_fd,mix_buf,write_frames*sizeof(int16_t)*g.channels);
    if(w>0)g.current_sample+=(int)(w/(sizeof(int16_t)*g.channels));
    if(g.current_sample>=g.audio_data_samples)g.song_finished=true;
}

static int generate_demo_tone(int16_t** out_data, int* out_samples, int* out_duration_sec){
    int rate=44100,ch=2,dur=10;
    int total_samples=rate*dur*ch;
    *out_data=(int16_t*)malloc(total_samples*sizeof(int16_t));
    if(!*out_data)return -1;
    *out_samples=total_samples;
    *out_duration_sec=dur;
    int phase=0;
    for(int i=0;i<dur*rate;i++){
        double t=(double)i/rate;
        int note_freq=440;
        if((i/(rate/2))%2==0)note_freq=440;
        else note_freq=554;
        int16_t s=(int16_t)(28000.0*sin(2.0*M_PI*note_freq*t));
        (*out_data)[i*ch]=s;
        (*out_data)[i*ch+1]=s;
        phase++;
    }
    printf("[Music] Generated demo tone: %dHz %ch %ds\n",rate,ch,dur);
    return 0;
}

static const char* get_ext(const char* path){
    const char* dot=strrchr(path,'.');
    return dot?dot:"";
}

int music_player_init(void){
    memset(&g,0,sizeof(g));g.volume=50;g.dsp_fd=-1;
    pthread_mutex_init(&g.audio_mutex,NULL);
    for(int i=0;i<song_count&&i<256;i++)g.song_durations[i]=180;
    strncpy(g.base_path,".",sizeof(g.base_path)-1);
    printf("[Music] Init (OSS /dev/dsp + WAV/MP3 streaming)\n");
    int found_any=0;
    for(int i=0;i<song_count;i++){
        char p[512];get_full_path(p,sizeof(p),song_filenames[i]);
        const char* ext=get_ext(song_filenames[i]);
        if(strcasecmp(ext,".mp3")==0){
            mp3_info_t minfo;
            if(load_mp3_scan(p,&minfo)==0){
                g.song_durations[i]=minfo.total_seconds;
                free_mp3_resources();
                found_any++;
                printf("  Song%d: MP3 OK, duration=%ds\n",i+1,minfo.total_seconds);
            } else printf("  Song%d: MP3 load failed, will use demo tone\n",i+1);
        } else {
            wav_file_t wf;if(load_wav(p,&wf)==0){g.song_durations[i]=wf.total_seconds;free_wav(&wf);found_any++;}
            else printf("  Song%d: file not found, will use demo tone\n",i+1);
        }
    }
    if(!found_any)printf("  [Warning] No audio files found - demo tone will be used\n");
    return 0;
}
void music_player_deinit(void){music_player_stop();if(g.dsp_fd>=0){close(g.dsp_fd);}pthread_mutex_destroy(&g.audio_mutex);}

int music_player_play_file(const char* fp){
    if(!fp)return -1;music_player_stop();

    const char* ext=get_ext(fp);
    g.is_mp3_mode=false;
    g.using_demo_tone=false;

    if(strcasecmp(ext,".mp3")==0){
        mp3_info_t minfo;
        if(load_mp3_scan(fp,&minfo)<0){
            printf("[Music] MP3 load failed, using demo tone\n");
            int16_t* demo_data=NULL;int demo_samples=0,demo_dur=0;
            if(generate_demo_tone(&demo_data,&demo_samples,&demo_dur)<0)return -1;
            g.audio_data=demo_data;g.audio_data_samples=demo_samples;
            g.sample_rate=44100;g.channels=2;g.total_seconds=demo_dur;
            g.using_demo_tone=true;g.demo_tone_phase=0;
        } else {
            g.is_mp3_mode=true;
            g.audio_data=NULL;
            g.audio_data_samples=minfo.total_pcm_samples;
            g.sample_rate=minfo.sample_rate;
            g.channels=minfo.channels;
            g.total_seconds=minfo.total_seconds;
            g.current_sample=0;
            mp3_stream_reset();
            printf("[MP3] Streaming ready: %d frames, %ds\n",g.mp3_frame_count,g.total_seconds);
        }
    } else {
        wav_file_t wf;
        if(load_wav(fp,&wf)<0){
            printf("[Music] File not found, using demo tone\n");
            int16_t* demo_data=NULL;int demo_samples=0,demo_dur=0;
            if(generate_demo_tone(&demo_data,&demo_samples,&demo_dur)<0)return -1;
            g.audio_data=demo_data;g.audio_data_samples=demo_samples;
            g.sample_rate=44100;g.channels=2;g.total_seconds=demo_dur;
            g.using_demo_tone=true;g.demo_tone_phase=0;
        } else {
            g.audio_data=wf.pcm_data;wf.pcm_data=NULL;
            g.audio_data_samples=wf.pcm_samples;
            g.sample_rate=wf.sample_rate;g.channels=wf.channels;
            g.total_seconds=wf.total_seconds;
        }
    }

    g.current_sample=0;g.song_finished=false;
    if(oss_open(g.sample_rate,g.channels)<0){
        if(g.audio_data){free(g.audio_data);g.audio_data=NULL;}
        free_mp3_resources();return -1;
    }
    g.is_playing=true;g.is_paused=false;
    printf("[Music] Playing: %s (%smode)\n",fp,
           g.using_demo_tone?"DEMO":(g.is_mp3_mode?"MP3-STREAM":"WAV"));
    return 0;
}
int music_player_play(int idx){
    if(idx<0||idx>=song_count)return -1;g.current_song_index=idx;
    char p[512];get_full_path(p,sizeof(p),song_filenames[idx]);
    strncpy(g.current_song_name,song_list[idx],sizeof(g.current_song_name)-1);
    return music_player_play_file(p);
}
void music_player_toggle_pause(void){
    if(!g.is_playing||g.dsp_fd<0)return;
    pthread_mutex_lock(&g.audio_mutex);
    g.is_paused=!g.is_paused;
    printf("[Music] %s\n",g.is_paused?"Paused":"Resumed");
    pthread_mutex_unlock(&g.audio_mutex);
}
bool music_player_is_playing(void){return g.is_playing;}
bool music_player_is_paused(void){return g.is_paused;}
void music_player_stop(void){
    pthread_mutex_lock(&g.audio_mutex);
    if(g.dsp_fd>=0)ioctl(g.dsp_fd,SNDCTL_DSP_POST,0);
    if(g.audio_data){free(g.audio_data);g.audio_data=NULL;}
    g.is_playing=false;g.is_paused=false;g.song_finished=false;
    g.current_sample=0;g.audio_data_samples=0;g.using_demo_tone=false;
    free_mp3_resources();
    pthread_mutex_unlock(&g.audio_mutex);
}
void music_player_prev(void){music_player_play((g.current_song_index-1+song_count)%song_count);}
void music_player_next(void){music_player_play((g.current_song_index+1)%song_count);}
void music_player_set_volume(int v){if(v<0)v=0;if(v>100)v=100;g.volume=v;}
int music_player_get_volume(void){return g.volume;}
int music_player_get_current_time(void){
    if(!g.is_playing||g.sample_rate<=0||g.channels<=0)return 0;
    int s=g.current_sample/(g.sample_rate*g.channels);
    return s>g.total_seconds?g.total_seconds:s;
}
void music_player_seek(int sec){
    if(sec<0)sec=0;
    if(g.total_seconds>1&&sec>=g.total_seconds)sec=g.total_seconds-1;

    if(g.is_mp3_mode&&g.mp3_frame_count>0){
        int target_sample=sec*g.sample_rate*g.channels;
        int16_t discard_buf[MINIMP3_MAX_SAMPLES_PER_FRAME];

        while(g.current_sample<target_sample){
            int need=target_sample-g.current_sample;
            if(need>MINIMP3_MAX_SAMPLES_PER_FRAME)need=MINIMP3_MAX_SAMPLES_PER_FRAME;
            int got=mp3_stream_read_samples(discard_buf,need);
            if(got<=0)break;
            g.current_sample+=got;
        }

        ioctl(g.dsp_fd,SNDCTL_DSP_POST,0);
        printf("[Music] Seeked to %ds (fast-forward, now at sample %d)\n",sec,g.current_sample);
    } else if(g.audio_data){
        int t=sec*g.sample_rate*g.channels;
        if(t>g.audio_data_samples)t=g.audio_data_samples;
        g.current_sample=t;
        ioctl(g.dsp_fd,SNDCTL_DSP_POST,0);
        printf("[Music] Seeked to %ds\n",sec);
    } else {
        ioctl(g.dsp_fd,SNDCTL_DSP_POST,0);
    }

    g.song_finished=false;
}
int music_player_get_total_time(void){
    return(g.current_song_index>=0&&g.current_song_index<song_count)?g.song_durations[g.current_song_index]:180;
}
const char* music_player_get_current_song(void){return g.current_song_name;}
int music_player_get_current_index(void){return g.current_song_index;}
int music_player_get_song_count(void){return song_count;}
const char* music_player_get_song_name(int i){return(i>=0&&i<song_count)?song_list[i]:"";}
void music_player_manual_tick(void){
    pthread_mutex_lock(&g.audio_mutex);
    oss_write_audio();
    if(g.song_finished&&!g.using_demo_tone){
        g.song_finished=false;
        bool was=g.is_playing;
        pthread_mutex_unlock(&g.audio_mutex);
        if(was)music_player_next();
        return;
    }
    pthread_mutex_unlock(&g.audio_mutex);
}
