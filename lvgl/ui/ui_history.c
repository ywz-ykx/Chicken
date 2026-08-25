/**
 * @file    ui_history.c
 * @brief   历史数据页面 - 按鸡只ID分组
 */

#include "ui_history.h"

LV_FONT_DECLARE(lv_font_cn_24);

/* ======================== 颜色 ======================== */
#define COLOR_BG         lv_color_hex(0xE8D5B7)
#define COLOR_TEXT       lv_color_hex(0x8B4513)
#define COLOR_HEADER_BG  lv_color_hex(0xD4A574)
#define COLOR_HEADER_TEXT lv_color_hex(0xFFFFFF)
#define COLOR_ROW_EVEN   lv_color_hex(0xF5E6D3)
#define COLOR_ROW_ODD    lv_color_hex(0xFAF5EB)

/* ======================== 中文字符串 ======================== */
#define STR_TITLE  "\xE5\x8E\x86\xE5\x8F\xB2\xE7\xA7\xB0\xE9\x87\x8D\xE8\xAE\xB0\xE5\xBD\x95"
#define STR_DATE   "\xE6\x97\xA5\xE6\x9C\x9F"
#define STR_ID     "\xE8\x84\x9A\xE7\x8E\xAF\xE7\xBC\x96\xE5\x8F\xB7"
#define STR_WEIGHT "\xE4\xBD\x93\xE9\x87\x8D"
#define STR_GAIN   "\xE5\x8F\x98\xE5\x8C\x96"

/* ======================== Historical weight records ======================== */
static const char *history_dates[] = {
    "06-27","06-26","06-25",
    "06-27","06-26","06-25",
    "06-27","06-26","06-25",
    "06-27","06-26","06-25",
    "06-27","06-26","06-25",
};
static const char *history_ids[] = {
    "A001","A001","A001",
    "B002","B002","B002",
    "C003","C003","C003",
    "D004","D004","D004",
    "E005","E005","E005",
};
static const char *history_weights[] = {
    "2.735kg","2.740kg","2.718kg",
    "2.510kg","2.492kg","2.477kg",
    "2.880kg","2.850kg","2.855kg",
    "2.630kg","2.618kg","2.593kg",
    "2.450kg","2.460kg","2.440kg",
};
static const char *history_gains[] = {
    "+25g","+22g","-12g",
    "+18g","+15g","-10g",
    "+30g","-5g","+22g",
    "+12g","+25g","-8g",
    "+10g","+20g","-20g",
};
#define ROW_COUNT 15
#define ROW_H  28
#define TABLE_Y 55

/* ======================== 创建单行 ======================== */
static void add_row(lv_obj_t *page, int row, const char *d, const char *id,
                     const char *w, const char *g, int is_header)
{
    int y = TABLE_Y + row * ROW_H;
    lv_color_t bg = is_header ? COLOR_HEADER_BG :
                   ((row % 2 == 0) ? COLOR_ROW_EVEN : COLOR_ROW_ODD);

    lv_obj_t *bar = lv_obj_create(page);
    lv_obj_set_size(bar, 740, ROW_H - 1);
    lv_obj_set_pos(bar, 20, y);
    lv_obj_set_style_bg_color(bar, bg, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

    const char *vals[] = {d, id, w, g};
    lv_coord_t col_x[] = {10, 160, 320, 540};
    lv_color_t txt_c = is_header ? COLOR_HEADER_TEXT : COLOR_TEXT;

    for (int i = 0; i < 4; i++) {
        lv_obj_t *lb = lv_label_create(bar);
        lv_label_set_text(lb, vals[i]);
        lv_obj_set_style_text_font(lb, &lv_font_cn_24, 0);
        lv_obj_set_style_text_color(lb, txt_c, 0);
        lv_obj_set_pos(lb, col_x[i] + 8, 2);
    }
}

/* ======================== 创建页面 ======================== */
lv_obj_t *ui_history_create(lv_obj_t *parent)
{
    lv_obj_t *page = lv_obj_create(parent);
    lv_obj_set_size(page, 800, 400);
    lv_obj_set_pos(page, 0, 0);
    lv_obj_set_style_bg_color(page, COLOR_BG, 0);
    lv_obj_set_style_border_width(page, 0, 0);
    lv_obj_set_style_pad_all(page, 0, 0);
    lv_obj_set_style_radius(page, 0, 0);
    lv_obj_clear_flag(page, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_scroll_dir(page, LV_DIR_VER);

    /* 标题 */
    lv_obj_t *title = lv_label_create(page);
    lv_label_set_text(title, STR_TITLE);
    lv_obj_set_style_text_font(title, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_pos(title, 20, 10);

    /* 表头 */
    add_row(page, 0, STR_DATE, STR_ID, STR_WEIGHT, STR_GAIN, 1);

    /* 数据行 */
    for (int i = 0; i < ROW_COUNT; i++) {
        add_row(page, i + 1, history_dates[i], history_ids[i],
                history_weights[i], history_gains[i], 0);
    }

    return page;
}
