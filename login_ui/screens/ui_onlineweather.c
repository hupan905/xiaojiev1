#include "../ui.h"
#include <stdio.h>
#include <stdlib.h>

lv_obj_t * ui_onlineweather = NULL;
lv_obj_t * ui_Label_weather_title = NULL;
lv_obj_t * ui_Button_weather_back = NULL;
lv_obj_t * ui_Label_weather_back = NULL;

lv_obj_t * ui_Dropdown_city = NULL;
lv_obj_t * ui_BtnCity[12] = {};
static const char* city_names[] = {"Beijing","Shanghai","Guangzhou","Shenzhen","Hangzhou","Chengdu","Wuhan","Nanjing","Tokyo","New York","London","Paris"};
lv_obj_t * ui_Button_refresh = NULL;
lv_obj_t * ui_Label_refresh = NULL;
lv_obj_t * ui_Label_city_display = NULL;
lv_obj_t * ui_Label_weather_icon = NULL;
lv_obj_t * ui_Label_temperature = NULL;
lv_obj_t * ui_Label_feels_like = NULL;
lv_obj_t * ui_Label_condition = NULL;
lv_obj_t * ui_Label_humidity = NULL;
lv_obj_t * ui_Label_wind = NULL;
lv_obj_t * ui_Label_loading = NULL;

static weather_data_t current_weather;
static lv_timer_t* weather_timer = NULL;

static void update_weather_ui(void) {
    if (!current_weather.success) {
        if (ui_Label_loading) {
            lv_label_set_text(ui_Label_loading, "加载...");
        }
        return;
    }

    if (ui_Label_loading) {
        lv_label_set_text(ui_Label_loading, "");
    }

    char buf[256];

    if (ui_Label_weather_icon) {
        lv_label_set_text(ui_Label_weather_icon, weather_get_icon(current_weather.condition));
    }

    if (ui_Label_city_display) {
        snprintf(buf, sizeof(buf), "%s", current_weather.city);
        lv_label_set_text(ui_Label_city_display, buf);
    }

    if (ui_Label_temperature) {
        snprintf(buf, sizeof(buf), "%.1f °C", current_weather.temperature);
        lv_label_set_text(ui_Label_temperature, buf);
    }

    if (ui_Label_feels_like) {
        snprintf(buf, sizeof(buf), "体感: %.1f 摄氏度", current_weather.feels_like);
        lv_label_set_text(ui_Label_feels_like, buf);
    }

    if (ui_Label_condition) {
        lv_label_set_text(ui_Label_condition, current_weather.condition);
    }

    if (ui_Label_humidity) {
        snprintf(buf, sizeof(buf), "湿度: %d%%", current_weather.humidity);
        lv_label_set_text(ui_Label_humidity, buf);
    }

    if (ui_Label_wind) {
        snprintf(buf, sizeof(buf), "风速: %d 公里/小时", current_weather.wind_speed);
        lv_label_set_text(ui_Label_wind, buf);
    }
}

static void ui_event_city(lv_event_t * e) {
    const char* city = lv_event_get_user_data(e);
    if (!city) city = "Beijing";

    if (ui_Label_loading) {
        lv_label_set_text(ui_Label_loading, "加载...");
    }

    current_weather = weather_api_get_weather(city);
    update_weather_ui();
}

static void ui_event_refresh(lv_event_t * e) {
    const char* city = (const char*)city_names[0];

    if (ui_Label_loading) {
        lv_label_set_text(ui_Label_loading, "刷新...");
    }

    current_weather = weather_api_get_weather(city);
    update_weather_ui();
}

void ui_onlineweather_screen_init(void)
{
    ui_onlineweather = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_onlineweather, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_onlineweather, lv_color_hex(0x2F8F8F), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_onlineweather, 140, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t * ui_Panel_weather = lv_obj_create(ui_onlineweather);
    lv_obj_remove_style_all(ui_Panel_weather);
    lv_obj_set_width(ui_Panel_weather, 650);
    lv_obj_set_height(ui_Panel_weather, 420);
    lv_obj_set_align(ui_Panel_weather, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_Panel_weather, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_Panel_weather, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Panel_weather, lv_color_hex(0x77AEB9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Panel_weather, 180, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 标题
    ui_Label_weather_title = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_weather_title, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_weather_title, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_weather_title, 0);
    lv_obj_set_y(ui_Label_weather_title, -175);
    lv_obj_set_align(ui_Label_weather_title, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label_weather_title, "天气状况");
    lv_obj_set_style_text_font(ui_Label_weather_title, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_Label_weather_title, lv_color_hex(0xFFFFFF), 0);

    // 返回按钮 - 毛玻璃效果 (左上角区域)
    ui_Button_weather_back = lv_btn_create(ui_Panel_weather);
    lv_obj_set_width(ui_Button_weather_back, 90);
    lv_obj_set_height(ui_Button_weather_back, 42);
    lv_obj_set_x(ui_Button_weather_back, -260);
    lv_obj_set_y(ui_Button_weather_back, -168);
    lv_obj_set_align(ui_Button_weather_back, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Button_weather_back, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_clear_flag(ui_Button_weather_back, LV_OBJ_FLAG_SCROLLABLE);
    // 毛玻璃样式
    lv_obj_set_style_radius(ui_Button_weather_back, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Button_weather_back, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button_weather_back, 100, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Button_weather_back, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Button_weather_back, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Button_weather_back, 120, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui_Button_weather_back, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_Button_weather_back, 30, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label_weather_back = lv_label_create(ui_Button_weather_back);
    lv_obj_set_width(ui_Label_weather_back, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_weather_back, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Label_weather_back, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label_weather_back, "返回");
    lv_obj_set_style_text_font(ui_Label_weather_back, &ui_font_simfang, 0);
    lv_obj_add_event_cb(ui_Button_weather_back, ui_event_Weather_back, LV_EVENT_CLICKED, NULL);

    // 城市选择 - 中文按钮网格 (4列x3行) 毛玻璃效果
    static const char* city_labels[] = {"北京","上海","广州","深圳","杭州","成都","武汉","南京","东京","纽约","伦敦","巴黎"};
    static const int city_x[] = {-225,-75,75,225};
    static const int city_y[] = {-110,-62,-14};

    for(int i=0;i<12;i++){
        ui_BtnCity[i] = lv_btn_create(ui_Panel_weather);
        lv_obj_set_width(ui_BtnCity[i], 140);
        lv_obj_set_height(ui_BtnCity[i], 38);
        lv_obj_set_x(ui_BtnCity[i], city_x[i%4]);
        lv_obj_set_y(ui_BtnCity[i], city_y[i/4]);
        lv_obj_set_align(ui_BtnCity[i], LV_ALIGN_CENTER);
        lv_obj_add_flag(ui_BtnCity[i], LV_OBJ_FLAG_SCROLL_ON_FOCUS);
        lv_obj_clear_flag(ui_BtnCity[i], LV_OBJ_FLAG_SCROLLABLE);
        // 毛玻璃样式
        lv_obj_set_style_radius(ui_BtnCity[i], 15, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(ui_BtnCity[i], lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(ui_BtnCity[i], 90, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_color(ui_BtnCity[i], lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(ui_BtnCity[i], 1, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_opa(ui_BtnCity[i], 100, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_shadow_width(ui_BtnCity[i], 8, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_shadow_opa(ui_BtnCity[i], 25, LV_PART_MAIN | LV_STATE_DEFAULT);

        lv_obj_t* lbl = lv_label_create(ui_BtnCity[i]);
        lv_obj_set_style_text_font(lbl, &ui_font_simfang, 0);
        lv_obj_set_style_text_color(lbl, lv_color_hex(0xFFFFFF), 0);
        lv_label_set_text(lbl, city_labels[i]);
        lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 0);

        lv_obj_add_event_cb(ui_BtnCity[i], ui_event_city, LV_EVENT_CLICKED, (void*)city_names[i]);
    }

    // 刷新按钮 - 毛玻璃效果 (右上角区域，与返回对称)
    ui_Button_refresh = lv_btn_create(ui_Panel_weather);
    lv_obj_set_width(ui_Button_refresh, 90);
    lv_obj_set_height(ui_Button_refresh, 42);
    lv_obj_set_x(ui_Button_refresh, 260);
    lv_obj_set_y(ui_Button_refresh, -168);
    lv_obj_set_align(ui_Button_refresh, LV_ALIGN_CENTER);
    // 毛玻璃样式
    lv_obj_set_style_radius(ui_Button_refresh, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Button_refresh, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button_refresh, 100, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Button_refresh, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Button_refresh, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Button_refresh, 120, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui_Button_refresh, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_Button_refresh, 30, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_Label_refresh = lv_label_create(ui_Button_refresh);
    lv_label_set_text(ui_Label_refresh, "刷新");
    lv_obj_set_style_text_font(ui_Label_refresh, &ui_font_simfang, 0);
    lv_obj_add_event_cb(ui_Button_refresh, ui_event_refresh, LV_EVENT_CLICKED, NULL);

    // Loading 提示
    ui_Label_loading = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_loading, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_loading, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_loading, 0);
    lv_obj_set_y(ui_Label_loading, 80);
    lv_obj_set_align(ui_Label_loading, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_loading, lv_color_hex(0xFFD700), 0);
    lv_obj_set_style_text_font(ui_Label_loading, &ui_font_simfang, 0);

    // ===== 天气信息区域 (城市按钮下方，充分利用下半屏空间) =====
    // 第一行：图标 + 城市名 + 大温度
    ui_Label_weather_icon = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_weather_icon, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_weather_icon, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_weather_icon, -260);
    lv_obj_set_y(ui_Label_weather_icon, 20);
    lv_obj_set_align(ui_Label_weather_icon, LV_ALIGN_CENTER);
    lv_obj_set_style_text_font(ui_Label_weather_icon, &ui_font_simfang, 0);

    ui_Label_city_display = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_city_display, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_city_display, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_city_display, -170);
    lv_obj_set_y(ui_Label_city_display, 15);
    lv_obj_set_align(ui_Label_city_display, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_city_display, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(ui_Label_city_display, &ui_font_simfang, 0);

    ui_Label_temperature = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_temperature, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_temperature, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_temperature, -170);
    lv_obj_set_y(ui_Label_temperature, 45);
    lv_obj_set_align(ui_Label_temperature, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_temperature, lv_color_hex(0xFFD700), 0);
    lv_obj_set_style_text_font(ui_Label_temperature, &ui_font_simfang, 0);

    // 第二行：体感温度 | 天气状况
    ui_Label_feels_like = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_feels_like, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_feels_like, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_feels_like, -180);
    lv_obj_set_y(ui_Label_feels_like, 95);
    lv_obj_set_align(ui_Label_feels_like, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_feels_like, lv_color_hex(0xDDDDDD), 0);
    lv_obj_set_style_text_font(ui_Label_feels_like, &ui_font_simfang, 0);

    ui_Label_condition = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_condition, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_condition, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_condition, 30);
    lv_obj_set_y(ui_Label_condition, 95);
    lv_obj_set_align(ui_Label_condition, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_condition, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(ui_Label_condition, &ui_font_simfang, 0);

    // 第三行：湿度 | 风速
    ui_Label_humidity = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_humidity, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_humidity, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_humidity, -260);
    lv_obj_set_y(ui_Label_humidity, 150);
    lv_obj_set_align(ui_Label_humidity, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_humidity, lv_color_hex(0xDDDDDD), 0);
    lv_obj_set_style_text_font(ui_Label_humidity, &ui_font_simfang, 0);

    ui_Label_wind = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_wind, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_wind, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_wind, 30);
    lv_obj_set_y(ui_Label_wind, 150);
    lv_obj_set_align(ui_Label_wind, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_wind, lv_color_hex(0xDDDDDD), 0);
    lv_obj_set_style_text_font(ui_Label_wind, &ui_font_simfang, 0);

    // 初始加载天气
    current_weather = weather_api_get_weather("北京");
    update_weather_ui();
}

void ui_onlineweather_screen_destroy(void)
{
    if (ui_onlineweather) lv_obj_del(ui_onlineweather);

    ui_onlineweather = NULL;
    ui_Label_weather_title = NULL;
    ui_Button_weather_back = NULL;
    ui_Label_weather_back = NULL;
    ui_Dropdown_city = NULL;
    ui_Button_refresh = NULL;
    ui_Label_refresh = NULL;
    ui_Label_city_display = NULL;
    ui_Label_weather_icon = NULL;
    ui_Label_temperature = NULL;
    ui_Label_feels_like = NULL;
    ui_Label_condition = NULL;
    ui_Label_humidity = NULL;
    ui_Label_wind = NULL;
    ui_Label_loading = NULL;
}