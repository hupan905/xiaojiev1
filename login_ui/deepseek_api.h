// DeepSeek API Integration for LVGL Project
#ifndef DEEPSEEK_API_H
#define DEEPSEEK_API_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl/lvgl.h"

// Configuration - 请在这里设置你的 API Key
#define DEEPSEEK_API_KEY "sk-29763ab82b944751956be72d37fc50af"
#define DEEPSEEK_API_URL "https://api.deepseek.com/v1/chat/completions"
#define DEEPSEEK_MODEL "deepseek-v4-flash"

// 初始化 DeepSeek 模块
void deepseek_init(void);

// 发送消息到 DeepSeek 并获取回复（同步调用，用于演示）
char* deepseek_send_message(const char* user_message);

// 异步发送消息（推荐，避免阻塞 UI）
void deepseek_send_message_async(const char* user_message, void (*callback)(const char* response));

// 清理资源
void deepseek_cleanup(void);

#ifdef __cplusplus
}
#endif

#endif
