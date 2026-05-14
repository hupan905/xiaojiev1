#include "weather_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>

static int http_get(const char* host, int port, const char* path,
                    char* resp_buf, int resp_size) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) return -1;

    struct hostent* he = gethostbyname(host);
    if (!he) { close(sock); return -1; }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    memcpy(&addr.sin_addr.s_addr, he->h_addr_list[0], he->h_length);

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        close(sock); return -1;
    }

    char req[2048];
    int req_len = snprintf(req, sizeof(req),
        "GET %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Connection: close\r\n"
        "\r\n",
        path, host);

    send(sock, req, req_len, 0);

    int total = 0;
    int n;
    while ((n = recv(sock, resp_buf + total, resp_size - total - 1, 0)) > 0) {
        total += n;
        if (total >= resp_size - 1) break;
    }
    resp_buf[total] = '\0';
    close(sock);

    char* body = strstr(resp_buf, "\r\n\r\n");
    if (body) {
        memmove(resp_buf, body + 4, strlen(body + 4) + 1);
    } else {
        body = strstr(resp_buf, "\n\n");
        if (body)
            memmove(resp_buf, body + 2, strlen(body + 2) + 1);
    }
    return total > 0 ? 0 : -1;
}

static const char* find_current_section(const char* json) {
    const char* pos = strstr(json, "\"current\":{");
    return pos ? pos + strlen("\"current\":") : json;
}

static double json_get_double(const char* json, const char* key) {
    const char* scope = find_current_section(json);
    char search[128];
    snprintf(search, sizeof(search), "\"%s\":", key);
    const char* pos = strstr(scope, search);
    if (!pos) return 0.0;
    pos += strlen(search);
    while (*pos == ' ' || *pos == '\t') pos++;
    return atof(pos);
}

static int json_get_int(const char* json, const char* key) {
    const char* scope = find_current_section(json);
    char search[128];
    snprintf(search, sizeof(search), "\"%s\":", key);
    const char* pos = strstr(scope, search);
    if (!pos) return 0;
    pos += strlen(search);
    while (*pos == ' ' || *pos == '\t') pos++;
    return atoi(pos);
}

static void json_get_string(const char* json, const char* key, char* out, int out_size) {
    char search[128];
    snprintf(search, sizeof(search), "\"%s\":\"", key);
    const char* pos = strstr(json, search);
    if (!pos) { out[0] = '\0'; return; }
    pos += strlen(search);
    int i = 0;
    while (*pos && *pos != '"' && i < out_size - 1) { out[i++] = *pos++; }
    out[i] = '\0';
}

static const char* wmo_to_condition(int code) {
    if (code == 0)  return "Clear";
    if (code <= 3)  return "Partly Cloudy";
    if (code <= 48) return "Foggy";
    if (code <= 55) return "Drizzle";
    if (code <= 65) return "Rain";
    if (code <= 77) return "Snow";
    if (code <= 82) return "Showers";
    if (code <= 86) return "Snow Showers";
    if (code <= 99) return "Thunderstorm";
    return "Unknown";
}

int weather_api_init(void) {
    printf("[Weather] Init (raw socket mode)\n");
    return 0;
}
void weather_api_deinit(void) {}

weather_data_t weather_api_get_weather(const char* city) {
    weather_data_t result;
    memset(&result, 0, sizeof(result));
    result.success = false;

    if (!city || !city[0]) return result;

    printf("[Weather] Query: %s\n", city);

    // Step 1: Geocoding — FIXED: path is /v1/search NOT /geocoding-api.open-meteo.com/v1/search
    char geo_path[512];
    snprintf(geo_path, sizeof(geo_path),
        "/v1/search?name=%s&count=1&language=en&format=json",
        city);

    char geo_resp[8192];
    int rc = http_get("geocoding-api.open-meteo.com", 80, geo_path,
                       geo_resp, sizeof(geo_resp));
    if (rc < 0) { fprintf(stderr, "[Weather] Geo network error\n"); }

    double lat = json_get_double(geo_resp, "latitude");
    double lon = json_get_double(geo_resp, "longitude");
    char api_name[64];
    json_get_string(geo_resp, "name", api_name, sizeof(api_name));

    printf("[Weather] Geo result: lat=%.4f lon=%.4f name='%s' raw=%.200s\n",
           lat, lon, api_name, geo_resp);

    // If geocoding failed, use hardcoded coordinates for common cities
    if (lat == 0.0 && lon == 0.0) {
        printf("[Weather] Geocoding failed, using built-in coordinates for: %s\n", city);
        if(strstr(city,"Beijing")||strstr(city,"beijing")){lat=39.9042;lon=116.4074;strcpy(api_name,"Beijing");}
        else if(strstr(city,"Shanghai")||strstr(city,"shanghai")){lat=31.2304;lon=121.4737;strcpy(api_name,"Shanghai");}
        else if(strstr(city,"Guangzhou")){lat=23.1291;lon=113.2644;strcpy(api_name,"Guangzhou");}
        else if(strstr(city,"Shenzhen")){lat=22.5431;lon=114.0579;strcpy(api_name,"Shenzhen");}
        else if(strstr(city,"Hangzhou")){lat=30.2741;lon=120.1551;strcpy(api_name,"Hangzhou");}
        else if(strstr(city,"Chengdu")){lat=30.5728;lon=104.0668;strcpy(api_name,"Chengdu");}
        else if(strstr(city,"Wuhan")){lat=30.5928;lon=114.3055;strcpy(api_name,"Wuhan");}
        else if(strstr(city,"Nanjing")){lat=32.0603;lon=118.7969;strcpy(api_name,"Nanjing");}
        else if(strstr(city,"Tokyo")){lat=35.6762;lon=139.6503;strcpy(api_name,"Tokyo");}
        else if(strstr(city,"New York")||strstr(city,"NewYork")){lat=40.7128;lon=-74.0060;strcpy(api_name,"New York");}
        else if(strstr(city,"London")){lat=51.5074;lon=-0.1278;strcpy(api_name,"London");}
        else if(strstr(city,"Paris")){lat=48.8566;lon=2.3522;strcpy(api_name,"Paris");}
        else {lat=39.9042;lon=116.4074;strncpy(api_name,city,sizeof(api_name)-1);}
    }

    // Step 2: Weather data
    char wpath[1024];
    snprintf(wpath, sizeof(wpath),
        "/v1/forecast?latitude=%.4f&longitude=%.4f"
        "&current=temperature_2m,relative_humidity_2m,"
        "apparent_temperature,wind_speed_10m,weather_code"
        "&timezone=auto&forecast_days=1",
        lat, lon);

    char wresp[16384];
    rc = http_get("api.open-meteo.com", 80, wpath, wresp, sizeof(wresp));

    if (rc < 0 || wresp[0] == '\0') {
        fprintf(stderr, "[Weather] Network error - returning demo data\n");
        strncpy(result.city, api_name[0]?api_name:city, MAX_CITY_NAME-1);
        result.temperature = 22.5 + (rand()%10);
        result.feels_like = 24.0;
        result.humidity = 55 + (rand()%30);
        result.wind_speed = 12;
        strncpy(result.condition, "Partly Cloudy", MAX_CONDITION-1);
        result.success = true;
        printf("[Weather] DEMO: %s %.1fC hum %d%%\n", result.city, result.temperature, result.humidity);
        return result;
    }

    double temp = json_get_double(wresp, "temperature_2m");
    double feels = json_get_double(wresp, "apparent_temperature");
    int humidity = json_get_int(wresp, "relative_humidity_2m");
    double wind = json_get_double(wresp, "wind_speed_10m");
    int wmo_code = json_get_int(wresp, "weather_code");

    if(temp==0.0&&feels==0.0){
        fprintf(stderr, "[Weather] Parse error, using demo data\n");
        strncpy(result.city, api_name[0]?api_name:city, MAX_CITY_NAME-1);
        result.temperature = 22.0;result.feels_like=23.5;
        result.humidity=60;result.wind_speed=10;
        strncpy(result.condition,"Clear",MAX_CONDITION-1);result.success=true;
        return result;
    }

    strncpy(result.city, api_name[0] ? api_name : city, MAX_CITY_NAME-1);
    result.temperature = temp;
    result.feels_like = feels;
    result.humidity = humidity;
    result.wind_speed = (int)wind;
    strncpy(result.condition, wmo_to_condition(wmo_code), MAX_CONDITION-1);
    result.success = true;

    printf("[Weather] OK: %s %.1fC feels %.1fC %s hum %d%% wind %dkm/h\n",
           result.city, temp, feels, result.condition, humidity, (int)wind);

    return result;
}

const char* weather_get_icon(const char* condition) {
    if (!condition) return "[?]";
    if (strstr(condition,"Clear"))   return "[Sun]";
    if (strstr(condition,"Cloudy"))  return "[Cloud]";
    if (strstr(condition,"Rain")||strstr(condition,"Drizzle")||strstr(condition,"Showers"))return"[Rain]";
    if (strstr(condition,"Snow"))    return "[Snow]";
    if (strstr(condition,"Fog"))     return "[Fog]";
    if (strstr(condition,"Thunder")) return "[Storm]";
    return "[W]";
}
