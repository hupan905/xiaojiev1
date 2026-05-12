#include <stdio.h>
#include "lv_conf.h"
#include <sdl/sdl.h>
#include "lvgl/lvgl.h"
#include "lv_drivers/display/fbdev.h"
#include "lv_drivers/indev/evdev.h"
#include <sys/time.h>
#include <unistd.h>
#include "ui.h"
#define  DISP_BUF_SIZE  800*480
void lvgl_init_framebuffer_ts();
#define USE_SDL 1

// static lv_obj_t* kb = NULL;
// static void ta_event_cb(lv_event_t * e)
// {
//     lv_event_code_t code = lv_event_get_code(e);  //获取事件
//     lv_obj_t * ta = lv_event_get_target(e);  //获取焦点组件
//     if(code == LV_EVENT_CLICKED || code == LV_EVENT_FOCUSED) {
//         /*Focus on the clicked text area*/
//         if(kb != NULL) lv_keyboard_set_textarea(kb, ta);
//     }
//     else if(code == LV_EVENT_DEFOCUSED) {
//         /*Hide keyboard when text area loses focus*/
//         if(kb != NULL) lv_keyboard_set_textarea(kb, NULL);
//     }
//     else if(code == LV_EVENT_READY) {
//         LV_LOG_USER("Ready, current text: %s", lv_textarea_get_text(ta));
//     }
// }

// static void btn_click_event_cb(lv_event_t * e)
// {
//     lv_event_code_t code = lv_event_get_code(e);
//     if(code == LV_EVENT_CLICKED) {
//         /*Hide keyboard when login button is clicked*/
//         if(kb != NULL) lv_keyboard_set_textarea(kb, NULL);
//         LV_LOG_USER("Login button clicked!");
//     }
// }

int main(void)
{
    lvgl_init_framebuffer_ts();
    ui_init();
    //zuixin
    // //初始化
    // lvgl_init_framebuffer_ts();
    // //设计一个登录界面
    // lv_obj_t *mainwin = lv_obj_create(lv_scr_act());
    // lv_obj_set_align(mainwin,LV_ALIGN_TOP_MID);
    // lv_obj_set_size(mainwin,1024,600);
    // lv_style_t style;
    // lv_style_init(&style);
    // lv_color_t color = lv_color_hex(0xff7F82BB);
    // lv_style_set_bg_color(&style,color);
    // lv_obj_add_style(mainwin,&style,0);
    // lv_obj_t *button = lv_btn_create(mainwin);
    // lv_obj_align(button,LV_ALIGN_CENTER,0,-50);
    // lv_obj_set_size(button,100,40);
    // lv_obj_t *btn_label = lv_label_create(button);
    // lv_label_set_text(btn_label, "Log In");
    // lv_obj_add_event_cb(button, btn_click_event_cb, LV_EVENT_CLICKED, NULL);
    // lv_obj_t* username = lv_textarea_create(mainwin);
    // lv_textarea_set_placeholder_text(username,"username");
    // lv_obj_align(username,LV_ALIGN_CENTER,0,-150);
    // lv_obj_set_size(username,400,40);
    // lv_textarea_set_one_line(username, true);
    // lv_textarea_set_placeholder_text(username,"username");

    // lv_obj_t* password = lv_textarea_create(mainwin);
    // lv_textarea_set_placeholder_text(password,"username");
    // lv_obj_align(password,LV_ALIGN_CENTER,0,-100);
    // lv_obj_set_size(password,400,40);
    // lv_textarea_set_one_line(password, true);
    // lv_textarea_set_placeholder_text(password,"password");


    // kb = lv_keyboard_create(lv_scr_act());
    // lv_obj_set_size(kb, lv_disp_get_hor_res(lv_disp_get_default()), lv_disp_get_ver_res(lv_disp_get_default()) / 3);
    // lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    // lv_obj_add_event_cb(username, ta_event_cb, LV_EVENT_ALL, kb);
    // lv_obj_add_event_cb(password, ta_event_cb, LV_EVENT_ALL, kb);
    // lv_textarea_set_password_mode(password,true);
    // lv_obj_set_style_outline_width(username, 2, LV_STATE_FOCUSED);
    // lv_obj_set_style_outline_width(password, 2, LV_STATE_FOCUSED);

    while(1) {
        lv_timer_handler();
        usleep(5000);
    }
    return  0;
}

void lvgl_init_framebuffer_ts()
{
    /*LittlevGL init*/
    lv_init();
#if USE_SDL
    sdl_init();
#else
    //配置显示接口
    fbdev_init();
    //初始化输入接口
    evdev_init();
#endif
    //输入接口
    static lv_color_t buf[DISP_BUF_SIZE]; //显示缓冲区
    static lv_color_t buf1[DISP_BUF_SIZE]; //显示缓冲区
    static lv_disp_draw_buf_t disp_buf;
    lv_disp_draw_buf_init(&disp_buf, buf, buf1, DISP_BUF_SIZE);

    //设置显示缓冲区属性
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf   = &disp_buf;
#if USE_SDL
    disp_drv.flush_cb = sdl_display_flush;
#else
    disp_drv.flush_cb   = fbdev_flush;
#endif
    disp_drv.hor_res    = 800;
    disp_drv.ver_res    = 480;
    lv_disp_drv_register(&disp_drv);


    static lv_indev_drv_t indev_drv_1;
    lv_indev_drv_init(&indev_drv_1); /*Basic initialization*/
    indev_drv_1.type = LV_INDEV_TYPE_POINTER;  //设置输入事件类型
    //设置具体采集输入数据接口
#if USE_SDL
    indev_drv_1.read_cb = sdl_mouse_read;
#else
    indev_drv_1.read_cb = evdev_read;
#endif
    lv_indev_t *mouse_indev = lv_indev_drv_register(&indev_drv_1);

    static lv_indev_drv_t indev_drv_2;
    lv_indev_drv_init(&indev_drv_2); /*Basic initialization*/
    indev_drv_2.type = LV_INDEV_TYPE_KEYPAD;  //设置输入事件类型为键盘
#if USE_SDL
    indev_drv_2.read_cb = sdl_keyboard_read;
#else
    indev_drv_2.read_cb = evdev_read;
#endif
    lv_indev_t *keyboard_indev = lv_indev_drv_register(&indev_drv_2);

}
/*Set in lv_conf.h as `LV_TICK_CUSTOM_SYS_TIME_EXPR`*/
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

    uint32_t time_ms = now_ms - start_ms;
    return time_ms;
}