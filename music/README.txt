# 音乐播放器说明

## 使用方法

1. 将你的音乐文件（MP3、WAV、OGG等格式）放入此目录
2. 修改 `login_ui/music_player.c` 中的 `song_list` 和 `song_paths` 数组，添加你的歌曲信息
3. 重新编译项目

## 示例配置

当前配置的歌曲文件：
- summer_vibes.mp3
- chill_out.mp3
- night_drive.mp3
- morning_coffee.mp3
- sunset_beach.mp3

## 添加自定义歌曲

编辑 `login_ui/music_player.c` 文件，修改以下部分：

```c
static const char* song_list[] = {
    "你的歌曲名1",
    "你的歌曲名2",
    // ... 添加更多歌曲
};

static const char* song_paths[] = {
    "music/你的文件名1.mp3",
    "music/你的文件名2.mp3",
    // ... 添加更多文件
};

static const int song_count = 你的歌曲数量;
```

## 依赖

确保已安装 SDL2_mixer 库：
- Ubuntu/Debian: `sudo apt-get install libsdl2-mixer-dev`
- Arch Linux: `sudo pacman -S sdl2_mixer`
- macOS (Homebrew): `brew install sdl2_mixer`
