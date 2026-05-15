#ifndef MUSIC_PLAYER_H
#define MUSIC_PLAYER_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// 初始化音乐播放器
int music_player_init(void);

// 清理音乐播放器
void music_player_deinit(void);

// 播放音乐文件
int music_player_play_file(const char* filepath);

// 播放指定索引的歌曲
int music_player_play(int index);

// 暂停/继续播放
void music_player_toggle_pause(void);

// 检查是否正在播放
bool music_player_is_playing(void);

// 检查是否暂停
bool music_player_is_paused(void);

// 停止播放
void music_player_stop(void);

// 上一首
void music_player_prev(void);

// 下一首
void music_player_next(void);

// 设置音量（0-100）
void music_player_set_volume(int volume);

// 获取当前音量
int music_player_get_volume(void);

// 获取当前播放时间（秒）
int music_player_get_current_time(void);

// 获取总时长（秒）
int music_player_get_total_time(void);

// 获取当前歌曲名称
const char* music_player_get_current_song(void);

// 获取当前播放索引
int music_player_get_current_index(void);

// 获取歌曲数量
int music_player_get_song_count(void);

// 获取歌曲名称
const char* music_player_get_song_name(int index);

// 手动更新时间（用于UI同步）
void music_player_manual_tick(void);

// 设置播放位置（秒）- 注意：SDL2_mixer不支持真正跳转，仅用于进度条显示
void music_player_seek(int seconds);

#ifdef __cplusplus
}
#endif

#endif // MUSIC_PLAYER_H
