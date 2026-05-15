#ifndef UI_SPLASH_H
#define UI_SPLASH_H

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * ui_Splash;
extern lv_obj_t * ui_Splash_bg;
extern lv_obj_t * ui_Splash_halo[3];
extern lv_obj_t * ui_Splash_title;
extern lv_obj_t * ui_Splash_ver;
extern lv_obj_t * ui_Splash_bar_bg;
extern lv_obj_t * ui_Splash_bar;

void ui_Splash_screen_init(void);
void ui_Splash_screen_destroy(void);

#ifdef __cplusplus
}
#endif

#endif
