#ifndef WEATHER_API_H
#define WEATHER_API_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CITY_NAME 64
#define MAX_CONDITION 128

typedef struct {
    char city[MAX_CITY_NAME];
    double temperature;       // 摄氏度
    double feels_like;        // 体感温度
    int humidity;             // 湿度 %
    int wind_speed;           // 风速 km/h
    char condition[MAX_CONDITION];  // 天气状况
    bool success;
} weather_data_t;

// 初始化天气API
int weather_api_init(void);

// 清理天气API
void weather_api_deinit(void);

// 获取城市天气
weather_data_t weather_api_get_weather(const char* city);

// 获取天气图标字符串（用于显示）
const char* weather_get_icon(const char* condition);

#ifdef __cplusplus
}
#endif

#endif // WEATHER_API_H
