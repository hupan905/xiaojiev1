#include <stdlib.h>
#include "../ui.h"

lv_obj_t * ui_AIusage = NULL;
lv_obj_t * ui_Panel1 = NULL;
lv_obj_t * ui_Textarea_question = NULL;
lv_obj_t * ui_Textarea_answer = NULL;
lv_obj_t * ui_Button_send = NULL;
lv_obj_t * ui_Label_send = NULL;
lv_obj_t * ui_Button_clear = NULL;
lv_obj_t * ui_Label_clear = NULL;
lv_obj_t * ui_Keyboard_ai = NULL;
lv_obj_t * ui_Label_title = NULL;
lv_obj_t * ui_Button_back = NULL;
lv_obj_t * ui_Label_back = NULL;
lv_obj_t * ui_Label_status = NULL;
lv_obj_t * ui_AI_chat_area = NULL;
lv_obj_t * ui_AI_msg_bubble = NULL;
lv_obj_t * ui_AI_msg_text = NULL;
lv_obj_t * ui_AI_avatar = NULL;
lv_obj_t * ui_AI_timestamp = NULL;
lv_obj_t * ui_AI_input_bar = NULL;
lv_obj_t * ui_AI_quick_btns[4] = {NULL,NULL,NULL,NULL};

static void ui_event_AI_kb_toggle(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_FOCUSED) {
        _ui_keyboard_set_target(ui_Keyboard_ai, ui_Textarea_question);
        _ui_flag_modify(ui_Keyboard_ai, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_REMOVE);
    }
    if(code == LV_EVENT_DEFOCUSED) {
        _ui_flag_modify(ui_Keyboard_ai, LV_OBJ_FLAG_HIDDEN, _UI_MODIFY_FLAG_ADD);
    }
}

void ui_AIusage_screen_init(void)
{
    ui_AIusage = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_AIusage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_AIusage, lv_color_hex(0x0D0B1A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_AIusage, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    // ===== 背景渐变层 =====
    lv_obj_t* bg_top = lv_obj_create(ui_AIusage);
    lv_obj_remove_style_all(bg_top);
    lv_obj_set_size(bg_top, 800, 240);
    lv_obj_set_pos(bg_top, 0, 0);
    lv_obj_clear_flag(bg_top, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(bg_top, lv_color_hex(0x1A1035), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(bg_top, 160, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t* bg_bot = lv_obj_create(ui_AIusage);
    lv_obj_remove_style_all(bg_bot);
    lv_obj_set_size(bg_bot, 800, 240);
    lv_obj_set_pos(bg_bot, 0, 240);
    lv_obj_clear_flag(bg_bot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(bg_bot, lv_color_hex(0x16103A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(bg_bot, 180, LV_PART_MAIN | LV_STATE_DEFAULT);

    // ===== 顶栏：返回 + 标题 =====
    ui_Button_back = lv_btn_create(ui_AIusage);
    lv_obj_set_size(ui_Button_back, 40, 40);
    lv_obj_set_pos(ui_Button_back, 15, 12);
    lv_obj_clear_flag(ui_Button_back, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_Button_back, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Button_back, lv_color_hex(0x1A1855), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button_back, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Button_back, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Button_back, lv_color_hex(0x3344AA), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Button_back, 100, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label_back = lv_label_create(ui_Button_back);
    lv_label_set_text(ui_Label_back, "<");
    lv_obj_set_align(ui_Label_back, LV_ALIGN_CENTER);
    lv_obj_set_style_text_font(ui_Label_back, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(ui_Label_back, lv_color_hex(0x8899DD), 0);
    lv_obj_add_event_cb(ui_Button_back, ui_event_AI_back, LV_EVENT_CLICKED, NULL);

    ui_Label_title = lv_label_create(ui_AIusage);
    lv_label_set_text(ui_Label_title, "小杰AI");
    lv_obj_set_pos(ui_Label_title, 65, 16);
    lv_obj_set_style_text_font(ui_Label_title, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_Label_title, lv_color_hex(0xE8ECFF), 0);

    // 兼容旧变量：Panel1 指向主屏幕
    ui_Panel1 = ui_AIusage;

    // ===== 聊天区域 =====
    ui_AI_chat_area = lv_obj_create(ui_AIusage);
    lv_obj_remove_style_all(ui_AI_chat_area);
    lv_obj_set_size(ui_AI_chat_area, 760, 280);
    lv_obj_set_pos(ui_AI_chat_area, 20, 60);
    lv_obj_clear_flag(ui_AI_chat_area, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    // AI消息气泡（左侧）
    ui_AI_msg_bubble = lv_obj_create(ui_AI_chat_area);
    lv_obj_remove_style_all(ui_AI_msg_bubble);
    lv_obj_set_size(ui_AI_msg_bubble, 500, 80);
    lv_obj_set_pos(ui_AI_msg_bubble, 20, 15);
    lv_obj_clear_flag(ui_AI_msg_bubble, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_AI_msg_bubble, 18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_AI_msg_bubble, lv_color_hex(0x1A1845), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_AI_msg_bubble, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_AI_msg_bubble, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_AI_msg_bubble, lv_color_hex(0x3344AA), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_AI_msg_bubble, 80, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_hor(ui_AI_msg_bubble, 14, 0);
    lv_obj_set_style_pad_ver(ui_AI_msg_bubble, 10, 0);

    ui_AI_msg_text = lv_label_create(ui_AI_msg_bubble);
    lv_label_set_text(ui_AI_msg_text, "你好 我是小杰v1 你的智能助手\n很高兴为你服务 请问有什么可以帮助你的");
    lv_label_set_long_mode(ui_AI_msg_text, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(ui_AI_msg_text, 472);
    lv_obj_set_pos(ui_AI_msg_text, 0, 0);
    lv_obj_set_style_text_font(ui_AI_msg_text, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_AI_msg_text, lv_color_hex(0xE8ECFF), 0);

    // AI头像（机器人图标）
    ui_AI_avatar = lv_img_create(ui_AI_chat_area);
    lv_obj_set_width(ui_AI_avatar, 48);
    lv_obj_set_height(ui_AI_avatar, 48);
    lv_obj_set_pos(ui_AI_avatar, 20, 100);
    lv_img_set_src(ui_AI_avatar, &ui_img_robot_png);

    // 时间戳（隐藏）
    ui_AI_timestamp = lv_label_create(ui_AI_chat_area);
    lv_label_set_text(ui_AI_timestamp, "19:46");
    lv_obj_set_pos(ui_AI_timestamp, 22, 143);
    lv_obj_set_style_text_font(ui_AI_timestamp, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(ui_AI_timestamp, lv_color_hex(0x444466), 0);
    lv_obj_add_flag(ui_AI_timestamp, LV_OBJ_FLAG_HIDDEN);

    // 状态标签（隐藏但保留兼容性）
    ui_Label_status = lv_label_create(ui_AIusage);
    lv_label_set_text(ui_Label_status, "");
    lv_obj_set_pos(ui_Label_status, 400, 55);
    lv_obj_set_style_text_color(ui_Label_status, lv_color_hex(0xFFD700), 0);
    lv_obj_set_style_text_font(ui_Label_status, &ui_font_simfang, 0);

    // 回答显示区（AI回复聊天框，放在欢迎消息下方）
    ui_Textarea_answer = lv_textarea_create(ui_AI_chat_area);
    lv_obj_set_width(ui_Textarea_answer, 500);
    lv_obj_set_height(ui_Textarea_answer, 130);
    lv_obj_set_pos(ui_Textarea_answer, 20, 165);
    lv_obj_clear_flag(ui_Textarea_answer, LV_OBJ_FLAG_SCROLLABLE);
    lv_textarea_set_one_line(ui_Textarea_answer, 0);
    lv_textarea_set_max_length(ui_Textarea_answer, 2000);
    lv_obj_set_style_radius(ui_Textarea_answer, 18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Textarea_answer, lv_color_hex(0x1A1845), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Textarea_answer, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Textarea_answer, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Textarea_answer, lv_color_hex(0x3344AA), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_Textarea_answer, 80, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_hor(ui_Textarea_answer, 14, 0);
    lv_obj_set_style_pad_ver(ui_Textarea_answer, 10, 0);
    lv_obj_set_style_text_color(ui_Textarea_answer, lv_color_hex(0xE8ECFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Textarea_answer, &ui_font_simfang, 0);

    // ===== 底部快捷建议按钮（4个）=====
    static const char* quick_texts[] = {"今天天气怎么样","你能做什么","帮我推荐一首歌","你是谁"};
    static const int quick_x[] = {25, 200, 390, 570};
    for(int i=0;i<4;i++){
        ui_AI_quick_btns[i] = lv_btn_create(ui_AIusage);
        lv_obj_remove_style_all(ui_AI_quick_btns[i]);
        lv_obj_set_width(ui_AI_quick_btns[i], 160);
        lv_obj_set_height(ui_AI_quick_btns[i], 36);
        lv_obj_set_pos(ui_AI_quick_btns[i], quick_x[i], 356);
        lv_obj_clear_flag(ui_AI_quick_btns[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_radius(ui_AI_quick_btns[i], 18, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(ui_AI_quick_btns[i], lv_color_hex(0x1A1855), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(ui_AI_quick_btns[i], 150, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(ui_AI_quick_btns[i], 1, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_color(ui_AI_quick_btns[i], lv_color_hex(0x3344AA), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_opa(ui_AI_quick_btns[i], 80, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_pad_ver(ui_AI_quick_btns[i], 7, 0);

        lv_obj_t* qlbl = lv_label_create(ui_AI_quick_btns[i]);
        lv_label_set_text(qlbl, quick_texts[i]);
        lv_obj_set_align(qlbl, LV_ALIGN_CENTER);
        lv_obj_set_style_text_font(qlbl, &ui_font_simfang, 0);
        lv_obj_set_style_text_color(qlbl, lv_color_hex(0x8899CC), 0);

        // 点击快捷按钮自动填入问题并触发发送
        lv_obj_add_event_cb(ui_AI_quick_btns[i], (lv_event_cb_t)ui_event_AI_enter, LV_EVENT_CLICKED, NULL);
    }

    // ===== 底部输入栏 =====
    ui_AI_input_bar = lv_obj_create(ui_AIusage);
    lv_obj_remove_style_all(ui_AI_input_bar);
    lv_obj_set_size(ui_AI_input_bar, 740, 48);
    lv_obj_set_pos(ui_AI_input_bar, 30, 402);
    lv_obj_clear_flag(ui_AI_input_bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_AI_input_bar, 24, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_AI_input_bar, lv_color_hex(0x12102E), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_AI_input_bar, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_AI_input_bar, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_AI_input_bar, lv_color_hex(0x223355), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_AI_input_bar, 120, LV_PART_MAIN | LV_STATE_DEFAULT);

    // 输入框（嵌入在输入栏中）
    ui_Textarea_question = lv_textarea_create(ui_AI_input_bar);
    lv_obj_set_width(ui_Textarea_question, 650);
    lv_obj_set_height(ui_Textarea_question, 38);
    lv_obj_set_pos(ui_Textarea_question, 12, 5);
    lv_obj_set_style_radius(ui_Textarea_question, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Textarea_question, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Textarea_question, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_Textarea_question, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_hor(ui_Textarea_question, 10, 0);
    lv_obj_set_style_text_color(ui_Textarea_question, lv_color_hex(0xE8ECFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Textarea_question, &ui_font_simfang, 0);
    lv_textarea_set_placeholder_text(ui_Textarea_question, "输入消息 和小杰聊天");
    lv_textarea_set_one_line(ui_Textarea_question, true);
    lv_textarea_set_max_length(ui_Textarea_question, 500);
    lv_obj_add_event_cb(ui_Textarea_question, ui_event_AI_textarea, LV_EVENT_ALL, NULL);

    // 发送按钮（纸飞机图标）
    ui_Button_send = lv_btn_create(ui_AI_input_bar);
    lv_obj_set_size(ui_Button_send, 38, 38);
    lv_obj_set_pos(ui_Button_send, 692, 5);
    lv_obj_clear_flag(ui_Button_send, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_Button_send, LV_RADIUS_CIRCLE, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Button_send, lv_color_hex(0x3344AA), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button_send, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui_Button_send, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_Button_send, 30, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_Button_send, lv_color_hex(0x4466DD), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label_send = lv_img_create(ui_Button_send);
    lv_img_set_src(ui_Label_send, &ui_img_send_png);
    lv_obj_set_align(ui_Label_send, LV_ALIGN_CENTER);
    lv_obj_add_event_cb(ui_Button_send, ui_event_AI_enter, LV_EVENT_CLICKED, NULL);

    // 清除按钮（保留兼容性，隐藏）
    ui_Button_clear = lv_btn_create(ui_AIusage);
    lv_obj_set_size(ui_Button_clear, 1, 1);
    lv_obj_set_pos(ui_Button_clear, -1000, -1000);
    ui_Label_clear = lv_label_create(ui_Button_clear);
    lv_label_set_text(ui_Label_clear, "");
    lv_obj_add_event_cb(ui_Button_clear, ui_event_AI_clear, LV_EVENT_CLICKED, NULL);

    // 键盘（默认隐藏，点击输入框时弹出）
    ui_Keyboard_ai = lv_keyboard_create(ui_AIusage);
    lv_obj_set_width(ui_Keyboard_ai, 800);
    lv_obj_set_height(ui_Keyboard_ai, 199);
    lv_obj_set_pos(ui_Keyboard_ai, 0, 134);
    lv_obj_set_align(ui_Keyboard_ai, LV_ALIGN_CENTER);
    lv_keyboard_set_textarea(ui_Keyboard_ai, ui_Textarea_question);
    lv_obj_add_flag(ui_Keyboard_ai, LV_OBJ_FLAG_HIDDEN);

    // 输入框聚焦/失焦控制键盘显隐
    lv_obj_add_event_cb(ui_Textarea_question, ui_event_AI_kb_toggle, LV_EVENT_ALL, NULL);
}

void ui_AIusage_screen_destroy(void)
{
    if (ui_AIusage) lv_obj_del(ui_AIusage);

    ui_AIusage = NULL;
    ui_Panel1 = NULL;
    ui_Textarea_question = NULL;
    ui_Textarea_answer = NULL;
    ui_Button_send = NULL;
    ui_Label_send = NULL;
    ui_Button_clear = NULL;
    ui_Label_clear = NULL;
    ui_Keyboard_ai = NULL;
    ui_Label_title = NULL;
    ui_Button_back = NULL;
    ui_Label_back = NULL;
    ui_Label_status = NULL;
    ui_AI_chat_area = NULL;
    ui_AI_msg_bubble = NULL;
    ui_AI_msg_text = NULL;
    ui_AI_avatar = NULL;
    ui_AI_timestamp = NULL;
    ui_AI_input_bar = NULL;
    for(int i=0;i<4;i++) ui_AI_quick_btns[i] = NULL;
}
