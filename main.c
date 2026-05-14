#include <stdio.h>
#define USE_SDL 0
#if USE_SDL
#include <sdl/sdl.h>
#endif
#include "lvgl/lvgl.h"
#include "lv_drivers/display/fbdev.h"
#include "lv_drivers/indev/evdev.h"
#include <sys/time.h>
#include <unistd.h>
#include "ui.h"
#define DISP_BUF_SIZE (800*480)
void lvgl_init_framebuffer_ts(void);

int main(void)
{
    lvgl_init_framebuffer_ts();
    deepseek_init();
    music_player_init();
    weather_api_init();
    ui_init();

    while(1) {
        lv_timer_handler();

        // Audio tick: call EVERY loop iteration for smooth playback
        // Each tick writes ~512 frames (~12ms audio at 44100Hz)
        // Loop runs at ~200Hz (5ms sleep), so audio stays filled
        music_player_manual_tick();

        usleep(5000);
    }
    return 0;
}

void lvgl_init_framebuffer_ts(void)
{
    lv_init();

#if USE_SDL
    sdl_init();
#else
    fbdev_init();
    evdev_init();
#endif

    static lv_color_t buf[DISP_BUF_SIZE];
    static lv_color_t buf1[DISP_BUF_SIZE];
    static lv_disp_draw_buf_t disp_buf;
    lv_disp_draw_buf_init(&disp_buf, buf, buf1, DISP_BUF_SIZE);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf = &disp_buf;
#if USE_SDL
    disp_drv.flush_cb = sdl_display_flush;
#else
    disp_drv.flush_cb = fbdev_flush;
#endif
    disp_drv.hor_res = 800;
    disp_drv.ver_res = 480;
    lv_disp_drv_register(&disp_drv);

    static lv_indev_drv_t indev_drv_1;
    lv_indev_drv_init(&indev_drv_1);
    indev_drv_1.type = LV_INDEV_TYPE_POINTER;
#if USE_SDL
    indev_drv_1.read_cb = sdl_mouse_read;
#else
    indev_drv_1.read_cb = evdev_read;
#endif
    lv_indev_t *mouse_indev = lv_indev_drv_register(&indev_drv_1);

    static lv_indev_drv_t indev_drv_2;
    lv_indev_drv_init(&indev_drv_2);
    indev_drv_2.type = LV_INDEV_TYPE_KEYPAD;
#if USE_SDL
    indev_drv_2.read_cb = sdl_keyboard_read;
#else
    indev_drv_2.read_cb = evdev_read;
#endif
    lv_indev_t *keyboard_indev = lv_indev_drv_register(&indev_drv_2);
}

uint32_t custom_tick_get(void)
{
    static uint64_t start_ms = 0;
    if(start_ms == 0) {
        struct timeval tv_start;
        gettimeofday(&tv_start, NULL);
        start_ms = (tv_start.tv_sec * 1000000 + tv_start.tv_usec) / 1000;
    }
    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    uint64_t now_ms;
    now_ms = (tv_now.tv_sec * 1000000 + tv_now.tv_usec) / 1000;
    return (uint32_t)(now_ms - start_ms);
}
