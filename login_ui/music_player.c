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
} g;

static const char* song_list[] = { "Song 1", "Song 2" };
static const char* song_filenames[] = { "song1.wav", "song2.wav" };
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

    printf("[Music] Loaded: %dHz %dch %dbit %dframes %ds\n",
           wf->sample_rate,wf->channels,wf->bits_per_sample,
           wf->num_frames,wf->total_seconds);
    return 0;
}

static void free_wav(wav_file_t* wf){
    if(wf->pcm_data){free(wf->pcm_data);wf->pcm_data=NULL;}
    memset(wf,0,sizeof(*wf));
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
        int freq=440;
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

int music_player_init(void){
    memset(&g,0,sizeof(g));g.volume=50;g.dsp_fd=-1;
    pthread_mutex_init(&g.audio_mutex,NULL);
    for(int i=0;i<song_count&&i<256;i++)g.song_durations[i]=180;
    strncpy(g.base_path,"./music",sizeof(g.base_path)-1);
    printf("[Music] Init (OSS /dev/dsp + WAV mode)\n");
    int found_any=0;
    for(int i=0;i<song_count;i++){
        char p[512];get_full_path(p,sizeof(p),song_filenames[i]);
        wav_file_t wf;if(load_wav(p,&wf)==0){g.song_durations[i]=wf.total_seconds;free_wav(&wf);found_any++;}
        else printf("  Song%d: file not found, will use demo tone\n",i+1);
    }
    if(!found_any)printf("  [Warning] No WAV files found - demo tone will be used\n");
    return 0;
}
void music_player_deinit(void){music_player_stop();if(g.dsp_fd>=0){close(g.dsp_fd);}pthread_mutex_destroy(&g.audio_mutex);}

int music_player_play_file(const char* fp){
    if(!fp)return -1;music_player_stop();
    wav_file_t wf;
    g.using_demo_tone=false;
    if(load_wav(fp,&wf)<0){
        printf("[Music] File not found, using demo tone instead\n");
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
    g.current_sample=0;g.song_finished=false;
    if(oss_open(g.sample_rate,g.channels)<0){free(g.audio_data);g.audio_data=NULL;return -1;}
    g.is_playing=true;g.is_paused=false;
    printf("[Music] Playing: %s (%smode)\n",fp,g.using_demo_tone?"DEMO":"FILE");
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
    if(!g.audio_data||g.sample_rate<=0||g.channels<=0)return;
    if(sec<0)sec=0;if(sec>g.total_seconds)sec=g.total_seconds;
    int t=sec*g.sample_rate*g.channels;
    if(t>g.audio_data_samples)t=g.audio_data_samples;
    pthread_mutex_lock(&g.audio_mutex);
    ioctl(g.dsp_fd,SNDCTL_DSP_POST,0);g.current_sample=t;g.song_finished=false;
    pthread_mutex_unlock(&g.audio_mutex);
}
int music_player_get_total_time(void){
    return(g.current_song_index>=0&&g.current_song_index<song_count)?g.song_durations[g.current_song_index]:180;
}
const char* music_player_get_current_song(void){return g.current_song_name;}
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
