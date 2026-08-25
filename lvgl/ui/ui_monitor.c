/**
 * @file    ui_monitor.c
 * @brief   监测系统 - 散养单通道
 *          RFID + 体重 + 体温 + 最近 3 只鸡记录 + 上传
 */

#include "ui_monitor.h"
#include "freetask.h"
#include "4g_dtu.h"
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(lv_font_cn_24);
LV_FONT_DECLARE(lv_font_montserrat_30);
LV_FONT_DECLARE(lv_font_montserrat_24);

/* ======================== 颜色 ======================== */
#define COLOR_BG         lv_color_hex(0xE8D5B7)
#define COLOR_TEXT       lv_color_hex(0x8B4513)
#define COLOR_CARD_BG    lv_color_hex(0xF5E6D3)
#define COLOR_LABEL      lv_color_hex(0xA0724E)
#define COLOR_ACCENT     lv_color_hex(0xCC6600)
#define COLOR_BORDER     lv_color_hex(0xD4A574)
#define COLOR_GREEN      lv_color_hex(0x228B22)
#define COLOR_RED        lv_color_hex(0xCC4444)
#define COLOR_HEADER_BG  lv_color_hex(0xD4A574)
#define COLOR_ROW_EVEN   lv_color_hex(0xF5E6D3)
#define COLOR_ROW_ODD    lv_color_hex(0xFAF5EB)
#define COLOR_HDR_TEXT   lv_color_hex(0xFFFFFF)

/* ======================== 中文字符串 ======================== */
#define STR_TITLE        "\xE6\x95\xA3\xE5\x85\xBB\xE7\x9B\x91\xE6\xB5\x8B\xE7\xB3\xBB\xE7\xBB\x9F"
#define STR_RFID         "\xE8\x84\x9A\xE7\x8E\xAF\xE7\xBC\x96\xE5\x8F\xB7"
#define STR_WEIGHT       "\xE5\xAE\x9E\xE6\x97\xB6\xE4\xBD\x93\xE9\x87\x8D"
#define STR_TEMP         "\xE4\xBD\x93\xE6\xB8\xA9\xE6\x95\xB0\xE6\x8D\xAE"
#define STR_UPLOAD       "\xE4\xB8\x8A\xE4\xBC\xA0"
#define STR_ON           "\xE5\xBC\x80\xE5\x90\xAF"
#define STR_OFF          "\xE5\x85\xB3\xE9\x97\xAD"
#define STR_RECENT       "\xE6\x9C\x80\xE8\xBF\x91\xE9\x80\x9A\xE8\xBF\x87\xE7\x9A\x84\xE9\xB8\xA1\xE5\x8F\xAA"

/* ======================== 全局控件 ======================== */
static lv_obj_t *rfid_val_label     = NULL;
static lv_obj_t *weight_val         = NULL;
static lv_obj_t *temp_val           = NULL;
static char g_rfid_label[8]          = "---";
static int  weight_on = 1;  /* 默认开启 */
static int  temp_on   = 1;  /* 默认开启 */

/* 最近通过的鸡只 */
typedef struct { char rfid[8]; int weight; float temp; } chicken_rec_t;
static chicken_rec_t g_rec[3];
static lv_obj_t *rec_labels[3][3];

/* ======================== 开关回调 ======================== */
typedef struct {
    int       *state;
    lv_obj_t  *val_label;
    const char *off_text;
} toggle_ctx_t;

static void toggle_cb(lv_event_t *e)
{
    toggle_ctx_t *ctx = (toggle_ctx_t *)lv_event_get_user_data(e);
    *(ctx->state) = !*(ctx->state);
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_set_style_bg_color(btn, *(ctx->state) ? COLOR_GREEN : COLOR_RED, 0);
    /* 更新按钮文字 */
    lv_obj_t *bl = lv_obj_get_child(btn, 0);
    lv_label_set_text(bl, *(ctx->state) ? STR_ON : STR_OFF);
    /* 关闭时重置数值 */
    if (!*(ctx->state) && ctx->val_label)
        lv_label_set_text(ctx->val_label, ctx->off_text);
}

static toggle_ctx_t ctx_weight, ctx_temp;

/* ======================== 上传回调 ======================== */
static void tare_btn_cb(lv_event_t *e)
{
    (void)e;
    extern void HX711_Tare(uint8_t);
    HX711_Tare(10);
}

static void upload_cb(lv_event_t *e)
{
    (void)e;
    dtu_send_json();
    sensor_data_t s;
    sensor_get_snapshot(&s);
    char *rfid = ui_monitor_get_rfid_label();
    if (rfid && s.weight > 0)
        ui_monitor_add_chicken_record(rfid, (int)s.weight, g_mlx_body_temp);
}

/* ======================== 辅助: 卡片 ======================== */
static lv_obj_t *make_card(lv_obj_t *parent, lv_coord_t x, lv_coord_t w)
{
    lv_obj_t *c = lv_obj_create(parent);
    lv_obj_set_size(c, w, 140);
    lv_obj_set_pos(c, x, 0);
    lv_obj_set_style_bg_color(c, COLOR_CARD_BG, 0);
    lv_obj_set_style_border_width(c, 2, 0);
    lv_obj_set_style_border_color(c, COLOR_BORDER, 0);
    lv_obj_set_style_radius(c, 14, 0);
    lv_obj_set_style_pad_all(c, 0, 0);
    lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
    return c;
}

/* ======================== 辅助: 开关按钮 ======================== */
static void make_switch(lv_obj_t *parent, toggle_ctx_t *ctx)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 96, 32);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -8);
    lv_obj_set_style_bg_color(btn, COLOR_RED, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_shadow_width(btn, 2, 0);

    lv_obj_t *lb = lv_label_create(btn);
    lv_label_set_text(lb, STR_OFF);
    lv_obj_set_style_text_font(lb, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(lb, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(lb);
    lv_obj_add_event_cb(btn, toggle_cb, LV_EVENT_CLICKED, ctx);
}

/* ======================== 辅助: 表格行 ======================== */
static void make_row(lv_obj_t *parent, int row, int y, int is_hdr,
                      lv_obj_t **labels, const char *txt[], lv_coord_t *cx, int n)
{
    lv_coord_t rh = 30;
    lv_color_t bg = is_hdr ? COLOR_HEADER_BG :
                    ((row % 2 == 0) ? COLOR_ROW_EVEN : COLOR_ROW_ODD);

    lv_obj_t *r = lv_obj_create(parent);
    lv_obj_set_size(r, 740, rh);
    lv_obj_set_pos(r, 10, y);
    lv_obj_set_style_bg_color(r, bg, 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(r, 0, 0);
    lv_obj_set_style_pad_all(r, 0, 0);
    lv_obj_set_style_radius(r, 0, 0);
    lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);

    lv_color_t tc = is_hdr ? COLOR_HDR_TEXT : COLOR_TEXT;
    for (int i = 0; i < n; i++) {
        lv_obj_t *lb = lv_label_create(r);
        lv_label_set_text(lb, txt[i]);
        lv_obj_set_style_text_font(lb, &lv_font_cn_24, 0);
        lv_obj_set_style_text_color(lb, tc, 0);
        lv_obj_set_pos(lb, cx[i] + 10, 3);
        if (labels) labels[i] = lb;
    }
}

/* ======================== 创建页面 ======================== */
lv_obj_t *ui_monitor_create(lv_obj_t *parent)
{
    lv_obj_t *page = lv_obj_create(parent);
    lv_obj_set_size(page, 800, 405);
    lv_obj_set_pos(page, 0, 0);
    lv_obj_set_style_bg_color(page, COLOR_BG, 0);
    lv_obj_set_style_border_width(page, 0, 0);
    lv_obj_set_style_pad_all(page, 0, 0);
    lv_obj_set_style_radius(page, 0, 0);
    lv_obj_clear_flag(page, LV_OBJ_FLAG_CLICKABLE);

    /* ===== 顶部栏 ===== */
    lv_obj_t *title = lv_label_create(page);
    lv_label_set_text(title, STR_TITLE);
    lv_obj_set_style_text_font(title, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_pos(title, 20, 12);

    /* 上传按钮 */
    lv_obj_t *up = lv_btn_create(page);
    lv_obj_set_size(up, 120, 36);
    lv_obj_set_pos(up, 660, 8);
    lv_obj_set_style_bg_color(up, lv_color_hex(0x4CAF50), 0);
    lv_obj_set_style_radius(up, 10, 0);
    lv_obj_set_style_shadow_width(up, 2, 0);
    lv_obj_t *ul = lv_label_create(up);
    lv_label_set_text(ul, STR_UPLOAD);
    lv_obj_set_style_text_font(ul, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(ul, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(ul);
    lv_obj_add_event_cb(up, upload_cb, LV_EVENT_CLICKED, NULL);

    /* ===== 三列卡片 (y=52, h=140, 每列 240px, 间隔 20px) ===== */
    lv_coord_t cw = 240, ch = 140, gap = 20, cy = 52;

    /* 卡片1: RFID (只读) */
    {
        lv_obj_t *c = make_card(page, 20, cw);
        lv_obj_set_pos(c, 20, cy);
        lv_obj_t *lb = lv_label_create(c);
        lv_label_set_text(lb, STR_RFID);
        lv_obj_set_style_text_font(lb, &lv_font_cn_24, 0);
        lv_obj_set_style_text_color(lb, COLOR_LABEL, 0);
        lv_obj_align(lb, LV_ALIGN_TOP_MID, 0, 14);

        rfid_val_label = lv_label_create(c);
        lv_label_set_text(rfid_val_label, "--------");
        lv_obj_set_style_text_font(rfid_val_label, &lv_font_montserrat_30, 0);
        lv_obj_set_style_text_color(rfid_val_label, COLOR_ACCENT, 0);
        lv_obj_align(rfid_val_label, LV_ALIGN_CENTER, 0, 10);
    }

    /* 卡片2: 体重 (开关) */
    {
        lv_obj_t *c = make_card(page, 20 + cw + gap, cw);
        lv_obj_set_pos(c, 20 + cw + gap, cy);
        lv_obj_t *lb = lv_label_create(c);
        lv_label_set_text(lb, STR_WEIGHT);
        lv_obj_set_style_text_font(lb, &lv_font_cn_24, 0);
        lv_obj_set_style_text_color(lb, COLOR_LABEL, 0);
        lv_obj_align(lb, LV_ALIGN_TOP_MID, 0, 14);

        weight_val = lv_label_create(c);
        lv_label_set_text(weight_val, "-- kg");
        lv_obj_set_style_text_font(weight_val, &lv_font_montserrat_30, 0);
        lv_obj_set_style_text_color(weight_val, COLOR_LABEL, 0);
        lv_obj_align(weight_val, LV_ALIGN_CENTER, 0, -10);

        ctx_weight = (toggle_ctx_t){&weight_on, weight_val, "-- kg"};
        /* 开关按钮 (左侧, weight_on=1 默认绿色) */
        {
            lv_obj_t *btn = lv_btn_create(c);
            lv_obj_set_size(btn, 96, 32);
            lv_obj_set_pos(btn, 12, 100);
            lv_obj_set_style_bg_color(btn, COLOR_GREEN, 0);
            lv_obj_set_style_radius(btn, 8, 0);
            lv_obj_set_style_shadow_width(btn, 2, 0);

            lv_obj_t *lb = lv_label_create(btn);
            lv_label_set_text(lb, STR_ON);   /* weight_on=1 默认开启 */
            lv_obj_set_style_text_font(lb, &lv_font_cn_24, 0);
            lv_obj_set_style_text_color(lb, lv_color_hex(0xFFFFFF), 0);
            lv_obj_center(lb);
            lv_obj_set_user_data(btn, &ctx_weight);
            lv_obj_add_event_cb(btn, toggle_cb, LV_EVENT_CLICKED, &ctx_weight);
        }

        /* 校准按钮 (右侧) */
        {
            lv_obj_t *btn = lv_btn_create(c);
            lv_obj_set_size(btn, 96, 32);
            lv_obj_set_pos(btn, 132, 100);
            lv_obj_set_style_bg_color(btn, lv_color_hex(0xC08050), 0);
            lv_obj_set_style_radius(btn, 8, 0);
            lv_obj_set_style_shadow_width(btn, 2, 0);

            lv_obj_t *lb = lv_label_create(btn);
            lv_label_set_text(lb, "\xE6\xA0\xA1\xE5\x87\x86");    /* 校准 */
            lv_obj_set_style_text_font(lb, &lv_font_cn_24, 0);
            lv_obj_set_style_text_color(lb, lv_color_hex(0xFFFFFF), 0);
            lv_obj_center(lb);
            lv_obj_add_event_cb(btn, tare_btn_cb, LV_EVENT_CLICKED, NULL);
        }
    }

    /* 卡片3: 体温 (开关, 默认开启) */
    {
        lv_obj_t *c = make_card(page, 20 + (cw + gap) * 2, cw);
        lv_obj_set_pos(c, 20 + (cw + gap) * 2, cy);
        lv_obj_t *lb = lv_label_create(c);
        lv_label_set_text(lb, STR_TEMP);
        lv_obj_set_style_text_font(lb, &lv_font_cn_24, 0);
        lv_obj_set_style_text_color(lb, COLOR_LABEL, 0);
        lv_obj_align(lb, LV_ALIGN_TOP_MID, 0, 14);

        temp_val = lv_label_create(c);
        lv_label_set_text(temp_val, "--");
        lv_obj_set_style_text_font(temp_val, &lv_font_montserrat_30, 0);
        lv_obj_set_style_text_color(temp_val, COLOR_LABEL, 0);
        lv_obj_align(temp_val, LV_ALIGN_CENTER, 0, -10);

        ctx_temp = (toggle_ctx_t){&temp_on, temp_val, "--"};
        make_switch(c, &ctx_temp);
        {
            lv_obj_t *btn0 = lv_obj_get_child(c, -1);
            lv_obj_set_style_bg_color(btn0, COLOR_GREEN, 0);
            lv_label_set_text(lv_obj_get_child(btn0, 0), STR_ON);
        }
    }

    /* ===== 最近通过的鸡只表格 (y=210~360) ===== */
    lv_obj_t *tbl_title = lv_label_create(page);
    lv_label_set_text(tbl_title, STR_RECENT);
    lv_obj_set_style_text_font(tbl_title, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(tbl_title, COLOR_TEXT, 0);
    lv_obj_set_pos(tbl_title, 20, 210);

    lv_coord_t cx[] = {10, 240, 480};
    const char *hdr[] = {STR_RFID, STR_WEIGHT, STR_TEMP};
    make_row(page, 0, 242, 1, NULL, hdr, cx, 3);

    for (int i = 0; i < 3; i++) {
        const char *e[] = {"--", "-- kg", "--"};
        make_row(page, i + 1, 242 + (i + 1) * 30, 0,
                 rec_labels[i], e, cx, 3);
    }

    return page;
}

/* ======================== RFID 查找表 ======================== */
typedef struct { uint32_t id; const char *label; } rfid_map_t;
static const rfid_map_t rfid_map[] = {
    {0x0400DDA2, "001"}, {0x0400DDA3, "002"}, {0x04002DA3, "002"},
    {0x0400ADC5, "003"}, {0x04001DC5, "004"}, {0x0400BDC3, "005"},
};
#define RFID_MAP_COUNT (sizeof(rfid_map) / sizeof(rfid_map[0]))

void ui_monitor_set_rfid(uint32_t card_id)
{
    if (!rfid_val_label) return;
    for (int i = 0; i < (int)RFID_MAP_COUNT; i++) {
        if (rfid_map[i].id == card_id) {
            lv_label_set_text(rfid_val_label, rfid_map[i].label);
            snprintf(g_rfid_label, sizeof(g_rfid_label), "%s", rfid_map[i].label);
            return;
        }
    }
    snprintf(g_rfid_label, sizeof(g_rfid_label), "%08X", (unsigned int)card_id);
    lv_label_set_text(rfid_val_label, g_rfid_label);
}

char *ui_monitor_get_rfid_label(void) { return g_rfid_label; }

/* ======================== 传感器更新 ======================== */

void ui_monitor_set_weight(int grams)
{
    if (!weight_val || !weight_on) return;

    /* 死区: < 20g 视为零漂, 显示 0g */
    if (grams >= 0 && grams < 20) grams = 0;

    char buf[20];
    if (grams >= 1000) snprintf(buf, sizeof(buf), "%.3f kg", grams / 1000.0f);
    else               snprintf(buf, sizeof(buf), "%d g", grams);
    lv_label_set_text(weight_val, buf);
    lv_obj_set_style_text_color(weight_val, COLOR_ACCENT, 0);
}

void ui_monitor_set_body_temp(float temp)
{
    if (!temp_val || !temp_on) return;
    char buf[16];
    snprintf(buf, sizeof(buf), "%.1f\xC2\xB0" "C", temp);
    lv_label_set_text(temp_val, buf);
    lv_obj_set_style_text_color(temp_val, COLOR_ACCENT, 0);
}

void ui_monitor_set_feed_weight(int grams)
{
    (void)grams;   /* 散养模式不使用饲料监测 */
}

int ui_monitor_get_mode(void) { return 0; }   /* 固定散养模式 */

/* ======================== 最近通过的鸡只 ======================== */

void ui_monitor_add_chicken_record(const char *rfid, int weight, float temp)
{
    for (int i = 2; i > 0; i--)
        g_rec[i] = g_rec[i - 1];

    snprintf(g_rec[0].rfid, sizeof(g_rec[0].rfid), "%s", rfid);
    g_rec[0].weight = weight;
    g_rec[0].temp   = temp;

    for (int i = 0; i < 3; i++) {
        if (g_rec[i].rfid[0] == '\0' || g_rec[i].rfid[0] == '-') {
            lv_label_set_text(rec_labels[i][0], "--");
            lv_label_set_text(rec_labels[i][1], "-- kg");
            lv_label_set_text(rec_labels[i][2], "--");
        } else {
            char wb[16], tb[16];
            lv_label_set_text(rec_labels[i][0], g_rec[i].rfid);
            if (g_rec[i].weight >= 1000)
                snprintf(wb, sizeof(wb), "%.3f kg", g_rec[i].weight / 1000.0f);
            else
                snprintf(wb, sizeof(wb), "%d g", g_rec[i].weight);
            lv_label_set_text(rec_labels[i][1], wb);
            snprintf(tb, sizeof(tb), "%.1f\xC2\xB0" "C", g_rec[i].temp);
            lv_label_set_text(rec_labels[i][2], tb);
        }
    }
}
