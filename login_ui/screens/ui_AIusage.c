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

void ui_AIusage_screen_init(void)
{
    ui_AIusage = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_AIusage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_AIusage, lv_color_hex(0x2F8F8F), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_AIusage, 140, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Panel1 = lv_obj_create(ui_AIusage);
    lv_obj_remove_style_all(ui_Panel1);
    lv_obj_set_width(ui_Panel1, 700);
    lv_obj_set_height(ui_Panel1, 400);
    lv_obj_set_align(ui_Panel1, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_Panel1, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_Panel1, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Panel1, lv_color_hex(0x77AEB9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Panel1, 180, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Title
    ui_Label_title = lv_label_create(ui_Panel1);
    lv_obj_set_width(ui_Label_title, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_title, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_title, 0);
    lv_obj_set_y(ui_Label_title, -170);
    lv_obj_set_align(ui_Label_title, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label_title, "人工智能");
    lv_obj_set_style_text_font(ui_Label_title, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(ui_Label_title, lv_color_hex(0xFFFFFF), 0);

    // Status label
    ui_Label_status = lv_label_create(ui_Panel1);
    lv_obj_set_width(ui_Label_status, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_status, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_Label_status, 0);
    lv_obj_set_y(ui_Label_status, -145);
    lv_obj_set_align(ui_Label_status, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label_status, "");
    lv_obj_set_style_text_color(ui_Label_status, lv_color_hex(0xFFD700), 0);
    lv_obj_set_style_text_font(ui_Label_status, &ui_font_simfang, 0);

    // Back button
    ui_Button_back = lv_btn_create(ui_Panel1);
    lv_obj_set_width(ui_Button_back, 80);
    lv_obj_set_height(ui_Button_back, 40);
    lv_obj_set_x(ui_Button_back, -280);
    lv_obj_set_y(ui_Button_back, -170);
    lv_obj_set_align(ui_Button_back, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Button_back, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_clear_flag(ui_Button_back, LV_OBJ_FLAG_SCROLLABLE);

    ui_Label_back = lv_label_create(ui_Button_back);
    lv_obj_set_width(ui_Label_back, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_Label_back, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Label_back, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label_back, "返回");
    lv_obj_set_style_text_font(ui_Label_back, &ui_font_simfang, 0);
    lv_obj_add_event_cb(ui_Button_back, ui_event_AI_back, LV_EVENT_CLICKED, NULL);

    // Question label
    lv_obj_t* label_q = lv_label_create(ui_Panel1);
    lv_obj_set_width(label_q, LV_SIZE_CONTENT);
    lv_obj_set_height(label_q, LV_SIZE_CONTENT);
    lv_obj_set_x(label_q, -250);
    lv_obj_set_y(label_q, -115);
    lv_label_set_text(label_q, "问题:");
    lv_obj_set_style_text_font(label_q, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(label_q, lv_color_hex(0xFFFFFF), 0);

    // Question textarea
    ui_Textarea_question = lv_textarea_create(ui_Panel1);
    lv_obj_set_width(ui_Textarea_question, 480);
    lv_obj_set_height(ui_Textarea_question, 60);
    lv_obj_set_x(ui_Textarea_question, -50);
    lv_obj_set_y(ui_Textarea_question, -95);
    lv_obj_set_align(ui_Textarea_question, LV_ALIGN_CENTER);
    lv_textarea_set_placeholder_text(ui_Textarea_question, "Type your question...");
    lv_textarea_set_one_line(ui_Textarea_question, 0);
    lv_textarea_set_max_length(ui_Textarea_question, 500);
    lv_obj_add_event_cb(ui_Textarea_question, ui_event_AI_textarea, LV_EVENT_ALL, NULL);

    // Send button
    ui_Button_send = lv_btn_create(ui_Panel1);
    lv_obj_set_width(ui_Button_send, 90);
    lv_obj_set_height(ui_Button_send, 45);
    lv_obj_set_x(ui_Button_send, 250);
    lv_obj_set_y(ui_Button_send, -95);
    lv_obj_set_align(ui_Button_send, LV_ALIGN_CENTER);
    lv_obj_set_style_radius(ui_Button_send, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Button_send, lv_color_hex(0x28A745), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button_send, 180, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label_send = lv_label_create(ui_Button_send);
    lv_obj_set_align(ui_Label_send, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label_send, "发送");
    lv_obj_set_style_text_font(ui_Label_send, &ui_font_simfang, 0);
    lv_obj_add_event_cb(ui_Button_send, ui_event_AI_enter, LV_EVENT_CLICKED, NULL);

    // Clear button
    ui_Button_clear = lv_btn_create(ui_Panel1);
    lv_obj_set_width(ui_Button_clear, 90);
    lv_obj_set_height(ui_Button_clear, 45);
    lv_obj_set_x(ui_Button_clear, 250);
    lv_obj_set_y(ui_Button_clear, -40);
    lv_obj_set_align(ui_Button_clear, LV_ALIGN_CENTER);
    lv_obj_set_style_radius(ui_Button_clear, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Button_clear, lv_color_hex(0xDC3545), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Button_clear, 180, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label_clear = lv_label_create(ui_Button_clear);
    lv_obj_set_align(ui_Label_clear, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label_clear, "清除");
    lv_obj_set_style_text_font(ui_Label_clear, &ui_font_simfang, 0);
    lv_obj_add_event_cb(ui_Button_clear, ui_event_AI_clear, LV_EVENT_CLICKED, NULL);

    // Answer label
    lv_obj_t* label_a = lv_label_create(ui_Panel1);
    lv_obj_set_width(label_a, LV_SIZE_CONTENT);
    lv_obj_set_height(label_a, LV_SIZE_CONTENT);
    lv_obj_set_x(label_a, -250);
    lv_obj_set_y(label_a, 0);
    lv_label_set_text(label_a, "回复:");
    lv_obj_set_style_text_font(label_a, &ui_font_simfang, 0);
    lv_obj_set_style_text_color(label_a, lv_color_hex(0xFFFFFF), 0);

    // Answer textarea (larger, read-only style)
    ui_Textarea_answer = lv_textarea_create(ui_Panel1);
    lv_obj_set_width(ui_Textarea_answer, 500);
    lv_obj_set_height(ui_Textarea_answer, 110);
    lv_obj_set_x(ui_Textarea_answer, -30);
    lv_obj_set_y(ui_Textarea_answer, 65);
    lv_obj_set_align(ui_Textarea_answer, LV_ALIGN_CENTER);
    lv_textarea_set_placeholder_text(ui_Textarea_answer, "AI response will appear here...");
    lv_textarea_set_one_line(ui_Textarea_answer, 0);
    lv_obj_set_style_bg_color(ui_Textarea_answer, lv_color_hex(0x1A1A2E), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Textarea_answer, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_Textarea_answer, lv_color_hex(0x00FF88), LV_PART_MAIN | LV_STATE_DEFAULT);

    // Keyboard (initially hidden, shown when question textarea focused)
    ui_Keyboard_ai = lv_keyboard_create(ui_AIusage);
    lv_obj_set_width(ui_Keyboard_ai, 800);
    lv_obj_set_height(ui_Keyboard_ai, 200);
    lv_obj_set_x(ui_Keyboard_ai, 0);
    lv_obj_set_y(ui_Keyboard_ai, 140);
    lv_obj_set_align(ui_Keyboard_ai, LV_ALIGN_CENTER);
    lv_keyboard_set_textarea(ui_Keyboard_ai, ui_Textarea_question);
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
}