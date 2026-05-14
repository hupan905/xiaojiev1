#include "../ui.h"
#include <stdio.h>
#include <stdlib.h>

lv_obj_t * ui_onlineweather = NULL;
lv_obj_t * ui_Label_weather_title = NULL;
lv_obj_t * ui_Button_weather_back = NULL;
lv_obj_t * ui_Label_weather_back = NULL;

lv_obj_t * ui_Dropdown_city = NULL;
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
            lv_label_set_text(ui_Label_loading, "Loading...");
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
        snprintf(buf, sizeof(buf), "Feels like: %.1f °C", current_weather.feels_like);
        lv_label_set_text(ui_Label_feels_like, buf);
    }

    if (ui_Label_condition) {
        lv_label_set_text(ui_Label_condition, current_weather.condition);
    }

    if (ui_Label_humidity) {
        snprintf(buf, sizeof(buf), "Humidity: %d%%", current_weather.humidity);
        lv_label_set_text(ui_Label_humidity, buf);
    }

    if (ui_Label_wind) {
        snprintf(buf, sizeof(buf), "Wind: %d km/h", current_weather.wind_speed);
        lv_label_set_text(ui_Label_wind, buf);
    }
}

static void ui_event_city(lv_event_t * e) {
    if (!ui_Dropdown_city) return;

    char buf[64];
    lv_dropdown_get_selected_str(ui_Dropdown_city, buf, sizeof(buf));

    if (ui_Label_loading) {
        lv_label_set_text(ui_Label_loading, "Loading...");
    }

    current_weather = weather_api_get_weather(buf);
    update_weather_ui();
}

static void ui_event_refresh(lv_event_t * e) {
    if (!ui_Dropdown_city) return;

    char buf[64];
    lv_dropdown_get_selected_str(ui_Dropdown_city, buf, sizeof(buf));

    if (ui_Label_loading) {
        lv_label_set_text(ui_Label_loading, "Refreshing...");
    }

    current_weather = weather_api_get_weather(buf);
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
    lv_label_set_text(ui_Label_weather_title, "Weather");
    lv_obj_set_style_text_color(ui_Label_weather_title, lv_color_hex(0xFFFFFF), 0);

    // 返回按钮
    ui_Button_weather_back = lv_btn_create(ui_Panel_weather);
    lv_obj_set_width(ui_Button_weather_back, 100);
    lv_obj_set_height(ui_Button_weather_back, 50);
    lv_obj_set_x(ui_Button_weather_back, -240);
    lv_obj_set_y(ui_Button_weather_back, -160);
    lv_obj_set_align(ui_Button_weather_back, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Button_weather_back, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_clear_flag(ui_Button_weather_back, LV_OBJ_FLAG_SCROLLABLE);

    ui_Label_weather_back = lv_label_create(ui_Button_weather_back);
    lv_obj_set_width(ui_Label_weather_back, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_weather_back, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Label_weather_back, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label_weather_back, "Back");
    lv_obj_add_event_cb(ui_Button_weather_back, ui_event_Weather_back, LV_EVENT_CLICKED, NULL);

    // 城市选择 - 中国主要城市 + 国际城市
    ui_Dropdown_city = lv_dropdown_create(ui_Panel_weather);
    lv_obj_set_width(ui_Dropdown_city, 160);
    lv_obj_set_height(ui_Dropdown_city, 45);
    lv_obj_set_x(ui_Dropdown_city, -120);
    lv_obj_set_y(ui_Dropdown_city, -130);
    lv_obj_set_align(ui_Dropdown_city, LV_ALIGN_CENTER);
    lv_dropdown_set_options(ui_Dropdown_city,
        "Beijing\n"
        "Shanghai\n"
        "Guangzhou\n"
        "Shenzhen\n"
        "Hangzhou\n"
        "Chengdu\n"
        "Wuhan\n"
        "Nanjing\n"
        "Tokyo\n"
        "New York\n"
        "London\n"
        "Paris");
    lv_obj_add_event_cb(ui_Dropdown_city, ui_event_city, LV_EVENT_VALUE_CHANGED, NULL);

    // 刷新按钮
    ui_Button_refresh = lv_btn_create(ui_Panel_weather);
    lv_obj_set_width(ui_Button_refresh, 90);
    lv_obj_set_height(ui_Button_refresh, 45);
    lv_obj_set_x(ui_Button_refresh, 110);
    lv_obj_set_y(ui_Button_refresh, -130);
    lv_obj_set_align(ui_Button_refresh, LV_ALIGN_CENTER);
    ui_Label_refresh = lv_label_create(ui_Button_refresh);
    lv_label_set_text(ui_Label_refresh, "Refresh");
    lv_obj_add_event_cb(ui_Button_refresh, ui_event_refresh, LV_EVENT_CLICKED, NULL);

    // Loading 提示
    ui_Label_loading = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_loading, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_loading, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_loading, 0);
    lv_obj_set_y(ui_Label_loading, -140);
    lv_obj_set_align(ui_Label_loading, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_loading, lv_color_hex(0xFFD700), 0);

    // 天气图标（大号）
    ui_Label_weather_icon = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_weather_icon, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_weather_icon, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_weather_icon, 0);
    lv_obj_set_y(ui_Label_weather_icon, -80);
    lv_obj_set_align(ui_Label_weather_icon, LV_ALIGN_CENTER);

    // 城市名
    ui_Label_city_display = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_city_display, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_city_display, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_city_display, 0);
    lv_obj_set_y(ui_Label_city_display, -40);
    lv_obj_set_align(ui_Label_city_display, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_city_display, lv_color_hex(0xFFFFFF), 0);

    // 温度（大字）
    ui_Label_temperature = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_temperature, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_temperature, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_temperature, 0);
    lv_obj_set_y(ui_Label_temperature, 10);
    lv_obj_set_align(ui_Label_temperature, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_temperature, lv_color_hex(0xFFD700), 0);

    // 体感温度
    ui_Label_feels_like = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_feels_like, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_feels_like, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_feels_like, 0);
    lv_obj_set_y(ui_Label_feels_like, 45);
    lv_obj_set_align(ui_Label_feels_like, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_feels_like, lv_color_hex(0xDDDDDD), 0);

    // 天气状况
    ui_Label_condition = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_condition, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_condition, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_condition, 0);
    lv_obj_set_y(ui_Label_condition, 75);
    lv_obj_set_align(ui_Label_condition, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_condition, lv_color_hex(0xFFFFFF), 0);

    // 湿度
    ui_Label_humidity = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_humidity, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_humidity, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_humidity, 0);
    lv_obj_set_y(ui_Label_humidity, 110);
    lv_obj_set_align(ui_Label_humidity, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_humidity, lv_color_hex(0xDDDDDD), 0);

    // 风速
    ui_Label_wind = lv_label_create(ui_Panel_weather);
    lv_obj_set_width(ui_Label_wind, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_wind, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_wind, 0);
    lv_obj_set_y(ui_Label_wind, 140);
    lv_obj_set_align(ui_Label_wind, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(ui_Label_wind, lv_color_hex(0xDDDDDD), 0);

    // 初始加载天气
    current_weather = weather_api_get_weather("Beijing");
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