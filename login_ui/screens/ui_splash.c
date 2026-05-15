#include "../ui.h"

lv_obj_t * ui_Splash = NULL;
lv_obj_t * ui_Splash_bg = NULL;
lv_obj_t * ui_Splash_robot = NULL;
lv_obj_t * ui_Splash_title = NULL;
lv_obj_t * ui_Splash_ver = NULL;

#define PARTICLE_COUNT 16

static lv_timer_t* splash_timer = NULL;
static int splash_step = 0;
static lv_obj_t* particles[PARTICLE_COUNT] = {NULL};

static float p_start_x[PARTICLE_COUNT];
static float p_start_y[PARTICLE_COUNT];
static lv_color_t particle_colors[PARTICLE_COUNT];

static void splash_progress_cb(lv_timer_t * timer)
{
    splash_step++;

    const int CX = 400, CY = 240;

    if(splash_step <= 80) {
        float t = (float)splash_step / 80.0f;
        for(int i=0;i<PARTICLE_COUNT;i++){
            if(!particles[i]) continue;
            float cur_x = p_start_x[i] + (CX - p_start_x[i]) * t;
            float cur_y = p_start_y[i] + (CY - p_start_y[i]) * t;
            lv_obj_set_pos(particles[i], (lv_coord_t)cur_x, (lv_coord_t)cur_y);

            lv_opa_t opa = LV_OPA_COVER;
            if(splash_step < 10) opa = splash_step * 255 / 10;
            else if(splash_step > 70) opa = (80 - splash_step) * 255 / 10;
            lv_obj_set_style_bg_opa(particles[i], opa, 0);
        }
    }

    if(splash_step > 80 && splash_step <= 100) {
        for(int i=0;i<PARTICLE_COUNT;i++){
            if(!particles[i]) continue;
            lv_opa_t opa = (100 - splash_step) * 255 / 20;
            lv_obj_set_style_bg_opa(particles[i], opa, 0);
            lv_coord_t sz = 6 + (100 - splash_step) / 2;
            lv_obj_set_size(particles[i], sz, sz);
        }
    }

    if(splash_step > 90 && splash_step <= 130) {
        if(ui_Splash_robot) {
            float pt = (float)(splash_step - 90) / 40.0f;
            if(pt > 1.0f) pt = 1.0f;

            lv_coord_t size = (lv_coord_t)(10 + 54 * pt);
            lv_obj_set_width(ui_Splash_robot, size);
            lv_obj_set_height(ui_Splash_robot, size);

            lv_opa_t opa = (lv_opa_t)(pt * 255);
            lv_obj_set_style_img_recolor_opa(ui_Splash_robot, opa, 0);
        }
    }

    if(splash_step > 110 && splash_step <= 150) {
        if(ui_Splash_title) {
            float tt = (float)(splash_step - 110) / 40.0f;
            if(tt > 1.0f) tt = 1.0f;
            lv_coord_t title_y = (lv_coord_t)(55 - 10 * tt);
            lv_obj_set_y(ui_Splash_title, title_y);
            lv_obj_set_style_text_opa(ui_Splash_title, (lv_opa_t)(tt * 255), 0);
        }
        if(ui_Splash_ver) {
            float tt = (float)(splash_step - 110) / 40.0f;
            if(tt > 1.0f) tt = 1.0f;
            lv_coord_t ver_y = (lv_coord_t)(57 - 10 * tt);
            lv_obj_set_y(ui_Splash_ver, ver_y);
            lv_obj_set_style_text_opa(ui_Splash_ver, (lv_opa_t)(tt * 255), 0);
        }
    }

    if(splash_step >= 150) {
        lv_timer_del(timer);
        splash_timer = NULL;
        _ui_screen_change(&ui_login, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, &ui_login_screen_init);
    }
}

void ui_Splash_screen_init(void)
{
    splash_step = 0;

    ui_Splash = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Splash, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_Splash, lv_color_hex(0x0D0B1A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Splash, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Splash_bg = lv_obj_create(ui_Splash);
    lv_obj_remove_style_all(ui_Splash_bg);
    lv_obj_set_size(ui_Splash_bg, 800, 480);
    lv_obj_set_align(ui_Splash_bg, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_Splash_bg, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* grad_top = lv_obj_create(ui_Splash_bg);
    lv_obj_remove_style_all(grad_top);
    lv_obj_set_size(grad_top, 800, 240);
    lv_obj_set_pos(grad_top, 0, 0);
    lv_obj_clear_flag(grad_top, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(grad_top, lv_color_hex(0x1A1035), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(grad_top, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(grad_top, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_grad_color(grad_top, lv_color_hex(0x0D0B1A), 0);

    lv_obj_t* grad_bot = lv_obj_create(ui_Splash_bg);
    lv_obj_remove_style_all(grad_bot);
    lv_obj_set_size(grad_bot, 800, 240);
    lv_obj_set_pos(grad_bot, 0, 240);
    lv_obj_clear_flag(grad_bot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(grad_bot, lv_color_hex(0x0D0B1A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(grad_bot, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(grad_bot, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_grad_color(grad_bot, lv_color_hex(0x16103A), 0);

    static const lv_coord_t edge_pos[][2] = {
        {780, 240}, {751, 386}, {669, 509}, {545, 591},
        {400, 620}, {255, 591}, {131, 509}, {49, 386},
        {20, 240}, {49, 94}, {131, -29}, {255, -111},
        {400, -140}, {545, -111}, {669, -29}, {751, 94},
    };

    static const uint32_t color_vals[PARTICLE_COUNT] = {
        0x2244AA, 0x3388CC, 0x00DDDD,
        0x4466EE, 0x5599FF, 0x00BBBB,
        0x3355DD, 0x66AAEE, 0x00AAAA,
        0x2233BB, 0x77BBFF, 0x1199AA,
        0x4477EE, 0x88CCFF, 0x228899,
        0x5566FF,
    };
    for(int i=0;i<PARTICLE_COUNT;i++)
        particle_colors[i] = lv_color_hex(color_vals[i]);

    for(int i=0;i<PARTICLE_COUNT;i++){
        particles[i] = lv_obj_create(ui_Splash_bg);
        lv_obj_remove_style_all(particles[i]);
        lv_obj_set_size(particles[i], 6, 6);
        lv_obj_set_pos(particles[i], edge_pos[i][0], edge_pos[i][1]);
        lv_obj_clear_flag(particles[i], LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_radius(particles[i], LV_RADIUS_CIRCLE, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(particles[i], particle_colors[i % 16], LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(particles[i], 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_shadow_width(particles[i], 8, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_shadow_opa(particles[i], 60, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_shadow_color(particles[i], particle_colors[i % 16], LV_PART_MAIN | LV_STATE_DEFAULT);

        p_start_x[i] = (float)edge_pos[i][0];
        p_start_y[i] = (float)edge_pos[i][1];
    }

    ui_Splash_robot = lv_img_create(ui_Splash_bg);
    lv_obj_set_width(ui_Splash_robot, 10);
    lv_obj_set_height(ui_Splash_robot, 10);
    lv_obj_set_align(ui_Splash_robot, LV_ALIGN_CENTER);
    lv_obj_set_style_radius(ui_Splash_robot, 18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Splash_robot, lv_color_hex(0x2A2860), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Splash_robot, 230, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Splash_robot, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Splash_robot, lv_color_hex(0x4488EE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Splash_robot, 150, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui_Splash_robot, 25, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_Splash_robot, 70, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_Splash_robot, lv_color_hex(0x3377DD), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_img_set_src(ui_Splash_robot, &ui_img_robot_png);
    lv_obj_set_style_img_recolor(ui_Splash_robot, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_img_recolor_opa(ui_Splash_robot, 0, 0);

    ui_Splash_title = lv_label_create(ui_Splash_bg);
    lv_obj_set_width(ui_Splash_title, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Splash_title, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Splash_title, -13);
    lv_obj_set_y(ui_Splash_title, 55);
    lv_obj_set_align(ui_Splash_title, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Splash_title, "小杰");
    lv_obj_set_style_text_font(ui_Splash_title, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_Splash_title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_opa(ui_Splash_title, LV_OPA_TRANSP, 0);

    ui_Splash_ver = lv_label_create(ui_Splash_bg);
    lv_obj_set_width(ui_Splash_ver, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Splash_ver, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Splash_ver, 17);
    lv_obj_set_y(ui_Splash_ver, 57);
    lv_obj_set_align(ui_Splash_ver, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Splash_ver, "V1");
    lv_obj_set_style_text_font(ui_Splash_ver, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(ui_Splash_ver, lv_color_hex(0x44AADD), 0);
    lv_obj_set_style_text_opa(ui_Splash_ver, LV_OPA_TRANSP, 0);

    splash_timer = lv_timer_create(splash_progress_cb, 12, NULL);
}

void ui_Splash_screen_destroy(void)
{
    if(splash_timer) { lv_timer_del(splash_timer); splash_timer = NULL; }
    if(ui_Splash) lv_obj_del(ui_Splash);

    ui_Splash = NULL;
    ui_Splash_bg = NULL;
    ui_Splash_robot = NULL;
    ui_Splash_title = NULL;
    ui_Splash_ver = NULL;
    for(int i=0;i<PARTICLE_COUNT;i++) particles[i] = NULL;
}
