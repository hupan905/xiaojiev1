#include "../ui.h"
#include <stdbool.h>
#include <stdio.h>

lv_obj_t * ui_Music_Playing = NULL;
lv_obj_t * ui_Label_music_title = NULL;
lv_obj_t * ui_Button_music_back = NULL;
lv_obj_t * ui_Label_music_back = NULL;

lv_obj_t * ui_Label_song_name = NULL;
lv_obj_t * ui_Label_artist = NULL;
lv_obj_t * ui_Slider_progress = NULL;
lv_obj_t * ui_Label_time_current = NULL;
lv_obj_t * ui_Label_time_total = NULL;
lv_obj_t * ui_Button_play = NULL;
lv_obj_t * ui_Label_play = NULL;
lv_obj_t * ui_Button_prev = NULL;
lv_obj_t * ui_Label_prev = NULL;
lv_obj_t * ui_Button_next = NULL;
lv_obj_t * ui_Label_next = NULL;
lv_obj_t * ui_Label_volume = NULL;
lv_obj_t * ui_Slider_volume = NULL;

// 新增UI元素
lv_obj_t * ui_MP_album_art = NULL;
lv_obj_t * ui_MP_album_icon = NULL;
lv_obj_t * ui_MP_song_title_big = NULL;
lv_obj_t * ui_MP_artist_blue = NULL;
lv_obj_t * ui_MP_album_name = NULL;
lv_obj_t * ui_MP_btn_shuffle = NULL;
lv_obj_t * ui_MP_btn_repeat = NULL;
lv_obj_t * ui_MP_vol_icon = NULL;
lv_obj_t * ui_MP_vol_pct = NULL;
lv_obj_t * ui_MP_play_icon = NULL;
lv_obj_t * ui_MP_panel_right = NULL;
lv_obj_t * ui_MP_plist_title = NULL;
lv_obj_t * ui_MP_plist_count = NULL;
lv_obj_t * ui_MP_plist_items[5] = {NULL,NULL,NULL,NULL,NULL};
lv_obj_t * ui_MP_plist_num[5] = {NULL,NULL,NULL,NULL,NULL};
lv_obj_t * ui_MP_plist_song[5] = {NULL,NULL,NULL,NULL,NULL};
lv_obj_t * ui_MP_plist_artist[5] = {NULL,NULL,NULL,NULL,NULL};
lv_obj_t * ui_MP_plist_dur[5] = {NULL,NULL,NULL,NULL,NULL};

static lv_timer_t * ui_music_update_timer = NULL;
static bool is_slider_being_dragged = false;

static void format_time(char* buf, int seconds) {
    int mins = seconds / 60;
    int secs = seconds % 60;
    sprintf(buf, "%d:%02d", mins, secs);
}

static void update_music_ui(void) {
    const char* song_name = music_player_get_current_song();
    if(song_name && ui_Label_song_name) {
        lv_label_set_text(ui_Label_song_name, song_name);
    }
    if(song_name && ui_MP_song_title_big) {
        lv_label_set_text(ui_MP_song_title_big, song_name);
    }

    int current_time = music_player_get_current_time();
    int total_time = music_player_get_total_time();

    char buf1[32], buf2[32];
    format_time(buf1, current_time);
    format_time(buf2, total_time);

    if(ui_Label_time_current) lv_label_set_text(ui_Label_time_current, buf1);
    if(ui_Label_time_total) lv_label_set_text(ui_Label_time_total, buf2);

    if(ui_Slider_progress && !is_slider_being_dragged) {
        lv_slider_set_value(ui_Slider_progress, current_time, LV_ANIM_OFF);
        lv_slider_set_range(ui_Slider_progress, 0, total_time > 0 ? total_time : 225);
    }

    int volume = music_player_get_volume();
    if(ui_MP_vol_pct) {
        char vol_str[16];
        sprintf(vol_str, "%d%%", volume);
        lv_label_set_text(ui_MP_vol_pct, vol_str);
    }
    if(ui_Label_volume) {
        char vol_str[64];
        sprintf(vol_str, "Volume: %d%%", volume);
        lv_label_set_text(ui_Label_volume, vol_str);
    }

    bool is_playing = music_player_is_playing();
    bool is_paused = music_player_is_paused();
    if(ui_MP_play_icon) {
        if(!is_playing || is_paused) {
            lv_img_set_src(ui_MP_play_icon, &ui_img_pause_png);
        } else {
            lv_img_set_src(ui_MP_play_icon, &ui_img_pause_png);
        }
    }

    // 更新播放列表高亮
    int cur_idx = music_player_get_current_index();
    int plist_total = music_player_get_song_count();
    if(plist_total > 5) plist_total = 5;
    for(int i=0;i<plist_total;i++){
        if(ui_MP_plist_items[i]) {
            if(i == cur_idx) {
                lv_obj_set_style_border_width(ui_MP_plist_items[i], 3, LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_border_color(ui_MP_plist_items[i], lv_color_hex(0x4488EE), LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_bg_opa(ui_MP_plist_items[i], 40, LV_PART_MAIN | LV_STATE_DEFAULT);
            } else {
                lv_obj_set_style_border_width(ui_MP_plist_items[i], 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_bg_opa(ui_MP_plist_items[i], 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
}

static void music_update_timer_cb(lv_timer_t* timer) {
    update_music_ui();
}

static void ui_event_play(lv_event_t * e) {
    if(!music_player_is_playing()) {
        music_player_play(0);
    } else {
        music_player_toggle_pause();
    }
    update_music_ui();
}

static void ui_event_prev(lv_event_t * e) {
    music_player_prev();
    update_music_ui();
}

static void ui_event_next(lv_event_t * e) {
    music_player_next();
    update_music_ui();
}

static void ui_event_volume(lv_event_t * e) {
    if(ui_Slider_volume) {
        int vol = lv_slider_get_value(ui_Slider_volume);
        music_player_set_volume(vol);
        update_music_ui();
    }
}

static void ui_event_progress_press(lv_event_t * e) {
    is_slider_being_dragged = true;
}

static void ui_event_progress_change(lv_event_t * e) {
    if(ui_Slider_progress && is_slider_being_dragged) {
        int new_time = lv_slider_get_value(ui_Slider_progress);
        char buf[32];
        format_time(buf, new_time);
        if(ui_Label_time_current) {
            lv_label_set_text(ui_Label_time_current, buf);
        }
    }
}

static void ui_event_progress_release(lv_event_t * e) {
    if(ui_Slider_progress) {
        int new_time = lv_slider_get_value(ui_Slider_progress);
        music_player_seek(new_time);
    }
    is_slider_being_dragged = false;
}

static void ui_event_plist_item(lv_event_t * e) {
    int idx = (int)(size_t)lv_event_get_user_data(e);
    music_player_play(idx);
    update_music_ui();
}

void ui_Music_Playing_screen_init(void)
{
    ui_Music_Playing = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Music_Playing, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_Music_Playing, lv_color_hex(0x0D0B1A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Music_Playing, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    // ===== 左侧区域 (450宽) =====
    lv_obj_t* left_panel = lv_obj_create(ui_Music_Playing);
    lv_obj_remove_style_all(left_panel);
    lv_obj_set_size(left_panel, 450, 480);
    lv_obj_set_pos(left_panel, 0, 0);
    lv_obj_clear_flag(left_panel, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    // 顶栏：返回 + 图标 + 标题
    ui_Button_music_back = lv_btn_create(left_panel);
    lv_obj_set_size(ui_Button_music_back, 40, 40);
    lv_obj_set_pos(ui_Button_music_back, 15, 12);
    lv_obj_clear_flag(ui_Button_music_back, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_Button_music_back, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Button_music_back, lv_color_hex(0x1A1855), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button_music_back, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Button_music_back, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Button_music_back, lv_color_hex(0x3344AA), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Button_music_back, 100, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label_music_back = lv_label_create(ui_Button_music_back);
    lv_label_set_text(ui_Label_music_back, "\xE2\x86\x90");
    lv_obj_set_align(ui_Label_music_back, LV_ALIGN_CENTER);
    lv_obj_set_style_text_font(ui_Label_music_back, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(ui_Label_music_back, lv_color_hex(0x8899DD), 0);
    lv_obj_add_event_cb(ui_Button_music_back, ui_event_Music_back, LV_EVENT_CLICKED, NULL);

    lv_obj_t* top_icon = lv_label_create(left_panel);
    lv_label_set_text(top_icon, "M");
    lv_obj_set_pos(top_icon, 65, 18);
    lv_obj_set_style_text_font(top_icon, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(top_icon, lv_color_hex(0x8899DD), 0);

    ui_Label_music_title = lv_label_create(left_panel);
    lv_label_set_text(ui_Label_music_title, "音乐播放器");
    lv_obj_set_pos(ui_Label_music_title, 95, 13);
    lv_obj_set_style_text_font(ui_Label_music_title, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_Label_music_title, lv_color_hex(0xE8ECFF), 0);

    // 大封面（蓝紫渐变方块）
    ui_MP_album_art = lv_obj_create(left_panel);
    lv_obj_remove_style_all(ui_MP_album_art);
    lv_obj_set_size(ui_MP_album_art, 200, 200);
    lv_obj_set_pos(ui_MP_album_art, 125, 70);
    lv_obj_clear_flag(ui_MP_album_art, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_MP_album_art, 24, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_MP_album_art, lv_color_hex(0x3344AA), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_MP_album_art, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_MP_album_art, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_grad_color(ui_MP_album_art, lv_color_hex(0x7744BB), 0);
    lv_obj_set_style_border_width(ui_MP_album_art, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_MP_album_art, lv_color_hex(0x5577EE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_MP_album_art, 120, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui_MP_album_art, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_MP_album_art, 35, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_MP_album_art, lv_color_hex(0x4466DD), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_MP_album_icon = lv_label_create(ui_MP_album_art);
    lv_label_set_text(ui_MP_album_icon, "M");
    lv_obj_set_align(ui_MP_album_icon, LV_ALIGN_CENTER);
    lv_obj_set_style_text_font(ui_MP_album_icon, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(ui_MP_album_icon, lv_color_hex(0xFFFFFF), 0);

    // 歌曲名大标题
    ui_MP_song_title_big = lv_label_create(left_panel);
    lv_label_set_text(ui_MP_song_title_big, "--");
    lv_obj_set_pos(ui_MP_song_title_big, 225, 285);
    lv_obj_set_style_text_font(ui_MP_song_title_big, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_MP_song_title_big, lv_color_hex(0xE8ECFF), 0);

    // 艺术家名（蓝色）
    ui_MP_artist_blue = lv_label_create(left_panel);
    lv_label_set_text(ui_MP_artist_blue, "--");
    lv_obj_set_pos(ui_MP_artist_blue, 230, 310);
    lv_obj_set_style_text_font(ui_MP_artist_blue, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_MP_artist_blue, lv_color_hex(0x4488EE), 0);

    // 专辑名
    ui_MP_album_name = lv_label_create(left_panel);
    lv_label_set_text(ui_MP_album_name, "--");
    lv_obj_set_pos(ui_MP_album_name, 230, 330);
    lv_obj_set_style_text_font(ui_MP_album_name, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_MP_album_name, lv_color_hex(0x6677AA), 0);

    // 兼容旧变量
    ui_Label_song_name = ui_MP_song_title_big;
    ui_Label_artist = ui_MP_artist_blue;

    // 进度条
    ui_Slider_progress = lv_slider_create(left_panel);
    lv_obj_set_width(ui_Slider_progress, 380);
    lv_obj_set_height(ui_Slider_progress, 6);
    lv_obj_set_pos(ui_Slider_progress, 35, 365);
    lv_obj_set_style_radius(ui_Slider_progress, 3, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Slider_progress, lv_color_hex(0x222244), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Slider_progress, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Slider_progress, lv_color_hex(0x4488EE), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_add_event_cb(ui_Slider_progress, ui_event_progress_press, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(ui_Slider_progress, ui_event_progress_change, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(ui_Slider_progress, ui_event_progress_release, LV_EVENT_RELEASED, NULL);

    // 时间标签
    ui_Label_time_current = lv_label_create(left_panel);
    lv_label_set_text(ui_Label_time_current, "0:00");
    lv_obj_set_pos(ui_Label_time_current, 25, 373);
    lv_obj_set_style_text_font(ui_Label_time_current, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(ui_Label_time_current, lv_color_hex(0x6677AA), 0);

    ui_Label_time_total = lv_label_create(left_panel);
    lv_label_set_text(ui_Label_time_total, "0:00");
    lv_obj_set_pos(ui_Label_time_total, 400, 373);
    lv_obj_set_style_text_font(ui_Label_time_total, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(ui_Label_time_total, lv_color_hex(0x6677AA), 0);

    // 控制按钮行: prev | play | next
    static const int ctrl_x[] = {130, 195, 260};
    static const int ctrl_sizes[] = {44, 56, 44};
    lv_obj_t** ctrl_btns[3] = {&ui_Button_prev, &ui_Button_play, &ui_Button_next};

    for(int i=0;i<3;i++){
        *(ctrl_btns[i]) = lv_btn_create(left_panel);
        lv_obj_set_size(*(ctrl_btns[i]), ctrl_sizes[i], ctrl_sizes[i]);
        lv_obj_set_pos(*(ctrl_btns[i]), ctrl_x[i], 405);
        lv_obj_clear_flag(*(ctrl_btns[i]), LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_radius(*(ctrl_btns[i]), LV_RADIUS_CIRCLE, LV_PART_MAIN | LV_STATE_DEFAULT);
        if(i == 1) {
            lv_obj_set_style_bg_color(*(ctrl_btns[i]), lv_color_hex(0x3366EE), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(*(ctrl_btns[i]), 220, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_shadow_width(*(ctrl_btns[i]), 15, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_shadow_opa(*(ctrl_btns[i]), 50, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_shadow_color(*(ctrl_btns[i]), lv_color_hex(0x3366EE), LV_PART_MAIN | LV_STATE_DEFAULT);
        } else {
            lv_obj_set_style_bg_color(*(ctrl_btns[i]), lv_color_hex(0x18163A), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(*(ctrl_btns[i]), 150, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(*(ctrl_btns[i]), 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_color(*(ctrl_btns[i]), lv_color_hex(0x3344AA), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_opa(*(ctrl_btns[i]), 100, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        lv_obj_t* img = lv_img_create(*(ctrl_btns[i]));
        lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);
        if(i == 0) lv_img_set_src(img, &ui_img_prev_png);
        else if(i == 1) lv_img_set_src(img, &ui_img_pause_png);
        else lv_img_set_src(img, &ui_img_next_png);
        int img_size = (i == 1) ? 32 : 24;
        lv_obj_set_size(img, img_size, img_size);
    }
    ui_Label_prev = lv_label_create(ui_Button_prev); lv_label_set_text(ui_Label_prev, "");
    ui_Label_play = lv_label_create(ui_Button_play); lv_label_set_text(ui_Label_play, "");
    ui_MP_play_icon = lv_img_create(ui_Button_play);
    lv_img_set_src(ui_MP_play_icon, &ui_img_pause_png);
    lv_obj_set_size(ui_MP_play_icon, 32, 32);
    lv_obj_align(ui_MP_play_icon, LV_ALIGN_CENTER, 0, 0);
    ui_Label_next = lv_label_create(ui_Button_next); lv_label_set_text(ui_Label_next, "");

    lv_obj_add_event_cb(ui_Button_play, ui_event_play, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(ui_Button_prev, ui_event_prev, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(ui_Button_next, ui_event_next, LV_EVENT_CLICKED, NULL);

    // 音量行
    ui_MP_vol_icon = lv_label_create(left_panel);
    lv_label_set_text(ui_MP_vol_icon, "V");
    lv_obj_set_pos(ui_MP_vol_icon, 30, 458);
    lv_obj_set_style_text_font(ui_MP_vol_icon, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(ui_MP_vol_icon, lv_color_hex(0x6688CC), 0);

    ui_Slider_volume = lv_slider_create(left_panel);
    lv_obj_set_width(ui_Slider_volume, 260);
    lv_obj_set_height(ui_Slider_volume, 6);
    lv_obj_set_pos(ui_Slider_volume, 60, 461);
    lv_obj_set_style_radius(ui_Slider_volume, 3, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Slider_volume, lv_color_hex(0x222244), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Slider_volume, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Slider_volume, lv_color_hex(0x7766EE), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_slider_set_range(ui_Slider_volume, 0, 100);
    lv_slider_set_value(ui_Slider_volume, 70, LV_ANIM_OFF);
    lv_obj_add_event_cb(ui_Slider_volume, ui_event_volume, LV_EVENT_VALUE_CHANGED, NULL);

    ui_MP_vol_pct = lv_label_create(left_panel);
    lv_label_set_text(ui_MP_vol_pct, "70%");
    lv_obj_set_pos(ui_MP_vol_pct, 335, 455);
    lv_obj_set_style_text_font(ui_MP_vol_pct, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(ui_MP_vol_pct, lv_color_hex(0x6677AA), 0);
    ui_Label_volume = ui_MP_vol_pct;

    // ===== 右侧播放列表面板 =====
    ui_MP_panel_right = lv_obj_create(ui_Music_Playing);
    lv_obj_remove_style_all(ui_MP_panel_right);
    lv_obj_set_size(ui_MP_panel_right, 350, 480);
    lv_obj_set_pos(ui_MP_panel_right, 450, 0);
    lv_obj_clear_flag(ui_MP_panel_right, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_MP_panel_right, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_MP_panel_right, lv_color_hex(0x12102E), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_MP_panel_right, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_MP_panel_right, LV_BORDER_SIDE_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_MP_panel_right, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_MP_panel_right, lv_color_hex(0x223355), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_MP_panel_right, 150, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 列表头部
    lv_obj_t* plist_hdr_icon = lv_label_create(ui_MP_panel_right);
    lv_label_set_text(plist_hdr_icon, "=");
    lv_obj_set_pos(plist_hdr_icon, 20, 18);
    lv_obj_set_style_text_font(plist_hdr_icon, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(plist_hdr_icon, lv_color_hex(0x4488EE), 0);

    ui_MP_plist_title = lv_label_create(ui_MP_panel_right);
    lv_label_set_text(ui_MP_plist_title, "播放列表");
    lv_obj_set_pos(ui_MP_plist_title, 50, 14);
    lv_obj_set_style_text_font(ui_MP_plist_title, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_MP_plist_title, lv_color_hex(0xAABBEE), 0);

    ui_MP_plist_count = lv_label_create(ui_MP_panel_right);
    {
        int total = music_player_get_song_count();
        char count_buf[16];
        sprintf(count_buf, "%d 首", total);
        lv_label_set_text(ui_MP_plist_count, count_buf);
    }
    lv_obj_set_pos(ui_MP_plist_count, 130, 17);
    lv_obj_set_style_text_font(ui_MP_plist_count, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_MP_plist_count, lv_color_hex(0x556688), 0);

    // 分隔线
    lv_obj_t* plist_sep = lv_obj_create(ui_MP_panel_right);
    lv_obj_remove_style_all(plist_sep);
    lv_obj_set_size(plist_sep, 320, 1);
    lv_obj_set_pos(plist_sep, 15, 48);
    lv_obj_clear_flag(plist_sep, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(plist_sep, lv_color_hex(0x223355), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(plist_sep, 100, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 动态歌曲列表项
    int plist_total = music_player_get_song_count();
    if(plist_total > 5) plist_total = 5;

    for(int i=0;i<plist_total;i++){
        const char* song_name = music_player_get_song_name(i);
        ui_MP_plist_items[i] = lv_btn_create(ui_MP_panel_right);
        lv_obj_remove_style_all(ui_MP_plist_items[i]);
        lv_obj_set_size(ui_MP_plist_items[i], 320, 58);
        lv_obj_set_pos(ui_MP_plist_items[i], 15, 55 + i * 64);
        lv_obj_clear_flag(ui_MP_plist_items[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_radius(ui_MP_plist_items[i], 10, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(ui_MP_plist_items[i], 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_side(ui_MP_plist_items[i], LV_BORDER_SIDE_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
        if(i == 0) {
            lv_obj_set_style_border_width(ui_MP_plist_items[i], 3, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_color(ui_MP_plist_items[i], lv_color_hex(0x4488EE), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(ui_MP_plist_items[i], 40, LV_PART_MAIN | LV_STATE_DEFAULT);
        } else {
            lv_obj_set_style_border_width(ui_MP_plist_items[i], 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        }

        // 序号徽章
        ui_MP_plist_num[i] = lv_label_create(ui_MP_plist_items[i]);
        char num_buf[4];
        sprintf(num_buf, "%d", i+1);
        lv_label_set_text(ui_MP_plist_num[i], num_buf);
        lv_obj_set_pos(ui_MP_plist_num[i], 12, 8);
        lv_obj_set_size(ui_MP_plist_num[i], 26, 26);
        lv_obj_set_align(ui_MP_plist_num[i], LV_ALIGN_CENTER);
        lv_obj_set_style_radius(ui_MP_plist_num[i], 8, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(ui_MP_plist_num[i], lv_color_hex(0x223355), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(ui_MP_plist_num[i], 200, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(ui_MP_plist_num[i], &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(ui_MP_plist_num[i], lv_color_hex(0x8899CC), 0);

        // 歌曲名
        ui_MP_plist_song[i] = lv_label_create(ui_MP_plist_items[i]);
        lv_label_set_text(ui_MP_plist_song[i], song_name ? song_name : "");
        lv_obj_set_pos(ui_MP_plist_song[i], 48, 8);
        lv_obj_set_style_text_font(ui_MP_plist_song[i], &ui_font_simfang, 0);
        lv_obj_set_style_text_color(ui_MP_plist_song[i], lv_color_hex(0xE8ECFF), 0);

        // 艺术家
        ui_MP_plist_artist[i] = lv_label_create(ui_MP_plist_items[i]);
        lv_label_set_text(ui_MP_plist_artist[i], "\xb8\xe8\xca\xd6");
        lv_obj_set_pos(ui_MP_plist_artist[i], 48, 30);
        lv_obj_set_style_text_font(ui_MP_plist_artist[i], &ui_font_simfang, 0);
        lv_obj_set_style_text_color(ui_MP_plist_artist[i], lv_color_hex(0x556688), 0);

        // 时长
        ui_MP_plist_dur[i] = lv_label_create(ui_MP_plist_items[i]);
        lv_label_set_text(ui_MP_plist_dur[i], "");
        lv_obj_set_pos(ui_MP_plist_dur[i], 280, 18);
        lv_obj_set_style_text_font(ui_MP_plist_dur[i], &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(ui_MP_plist_dur[i], lv_color_hex(0x556688), 0);

        lv_obj_add_event_cb(ui_MP_plist_items[i], ui_event_plist_item, LV_EVENT_CLICKED, (void*)(size_t)i);
    }

    ui_music_update_timer = lv_timer_create(music_update_timer_cb, 500, NULL);
    update_music_ui();
}

void ui_Music_Playing_screen_destroy(void)
{
    if(ui_music_update_timer) {
        lv_timer_del(ui_music_update_timer);
        ui_music_update_timer = NULL;
    }
    if(ui_Music_Playing) lv_obj_del(ui_Music_Playing);

    ui_Music_Playing = NULL;
    ui_Label_music_title = NULL;
    ui_Button_music_back = NULL;
    ui_Label_music_back = NULL;
    ui_Label_song_name = NULL; ui_Label_artist = NULL;
    ui_Slider_progress = NULL;
    ui_Label_time_current = NULL; ui_Label_time_total = NULL;
    ui_Button_play = NULL; ui_Label_play = NULL;
    ui_Button_prev = NULL; ui_Label_prev = NULL;
    ui_Button_next = NULL; ui_Label_next = NULL;
    ui_Label_volume = NULL; ui_Slider_volume = NULL;
    ui_MP_album_art = NULL; ui_MP_album_icon = NULL;
    ui_MP_song_title_big = NULL; ui_MP_artist_blue = NULL;
    ui_MP_album_name = NULL;
    ui_MP_btn_shuffle = NULL; ui_MP_btn_repeat = NULL;
    ui_MP_vol_icon = NULL; ui_MP_vol_pct = NULL; ui_MP_play_icon = NULL;
    ui_MP_panel_right = NULL;
    ui_MP_plist_title = NULL; ui_MP_plist_count = NULL;
    for(int i=0;i<5;i++){ ui_MP_plist_items[i]=NULL; ui_MP_plist_num[i]=NULL;
        ui_MP_plist_song[i]=NULL; ui_MP_plist_artist[i]=NULL; ui_MP_plist_dur[i]=NULL;}
}
