/**
 * @file    ui_home.c
 * @brief   首页 - 背景图 + 环境数据 + 趋势图 + 底部导航
 */

#include "ui_home.h"
#include "ui_history.h"
#include "ui_monitor.h"
#include "freetask.h"
#include <stdio.h>  /* for snprintf in set functions */

/* ======================== 颜色 ======================== */
#define COLOR_TEXT        lv_color_hex(0x8B4513)
#define COLOR_NAV_BG      lv_color_hex(0xD4A574)
#define COLOR_NAV_ACTIVE  lv_color_hex(0xC4955E)
#define COLOR_WHITE       lv_color_hex(0xFFFFFF)
#define COLOR_CHART_LINE  lv_color_hex(0x8B4513)

/* 前向声明 */
static void mlx_body_temp_timer_cb(lv_timer_t *t);

/* ======================== 中文字符串 (UTF-8 hex) ======================== */
#define STR_TEMP     "\xE7\x8E\xAF\xE5\xA2\x83\xE6\xB8\xA9\xE5\xBA\xA6"
#define STR_HUM      "\xE7\x8E\xAF\xE5\xA2\x83\xE6\xB9\xBF\xE5\xBA\xA6"
#define STR_NH3      "\xE6\xB0\xA8\xE6\xB0\x94\xE6\xB5\x93\xE5\xBA\xA6"
#define STR_HOME     "\xE4\xB8\xBB\xE9\xA1\xB5"
#define STR_HIST     "\xE5\x8E\x86\xE5\x8F\xB2\xE6\x95\xB0\xE6\x8D\xAE"
#define STR_MONITOR  "\xE7\x9B\x91\xE6\xB5\x8B\xE7\xB3\xBB\xE7\xBB\x9F"
#define STR_WEIGHT   "\xE5\xBD\x93\xE5\x89\x8D\xE4\xBD\x93\xE9\x87\x8D"

/* ======================== 背景图 + 字体声明 ======================== */
LV_IMG_DECLARE(home_bg_800x480);
LV_FONT_DECLARE(lv_font_cn_24);

/* ======================== 全局控件引用 ======================== */
static lv_obj_t *label_temp_val = NULL;
static lv_obj_t *label_hum_val  = NULL;
static lv_obj_t *label_nh3_val  = NULL;
static lv_obj_t *label_date     = NULL;
static lv_obj_t *label_weight   = NULL;
static lv_obj_t *chart_trend    = NULL;
static lv_chart_series_t *chart_trend_ser = NULL;
static lv_obj_t *page_overlay   = NULL;  /* 子页面覆盖层 */
static lv_obj_t *page_history   = NULL;  /* 历史数据页 */
static lv_obj_t *page_monitor   = NULL;  /* 监测系统页（占位）*/
static lv_obj_t *dtu_label      = NULL;  /* 4G 连接状态文字 */

/* 网络校准日期 (AT+CCLK?), -1=未校准 */
static int g_cal_year = -1, g_cal_month = -1, g_cal_day = -1;

static void dtu_connected_cb(lv_timer_t *timer);  /* forward */

/* ======================== 日期更新 ======================== */
static int g_day_offset = 0;  /* 上电后累计天数 */

static int days_in_month(int y, int m)
{
    static const int dim[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    int d = dim[m];
    if (m == 2 && (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0))) d = 29;
    return d;
}

static void do_calendar(int *y, int *m, int *d, int offset)
{
    if (g_cal_year > 0) {
        *y = g_cal_year; *m = g_cal_month; *d = g_cal_day + offset;
    } else {
        *y = 2026; *m = 7; *d = 24 + offset;   /* 编译基准日期 */
    }
    while (*d > days_in_month(*y, *m)) { *d -= days_in_month(*y, *m); (*m)++; }
    while (*m > 12) { *m -= 12; (*y)++; }
}

static void update_date_cb(lv_timer_t *timer)
{
    if (!label_date) return;

    int y, m, d;
    do_calendar(&y, &m, &d, g_day_offset);

    char buf[16];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
    lv_label_set_text(label_date, buf);

    g_day_offset++;
    lv_timer_set_period(timer, 86400000);
}

/* ======================== 4G 网络授时 ======================== */
void ui_home_set_date(int year, int month, int day)
{
    g_cal_year  = year;
    g_cal_month = month;
    g_cal_day   = day;
    g_day_offset = 0;

    /* 立即刷新显示 */
    if (!label_date) return;
    char buf[16];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d", year, month, day);
    lv_label_set_text(label_date, buf);
}

/* ======================== 导航按钮 ======================== */
static lv_obj_t *nav_btns[3];

static void nav_btn_click(lv_event_t *e)
{
    lv_obj_t *clicked = lv_event_get_target(e);
    int active = 0;

    for (int i = 0; i < 3; i++) {
        if (nav_btns[i] == clicked) active = i;
        lv_obj_set_style_bg_color(nav_btns[i],
            (nav_btns[i] == clicked) ? COLOR_NAV_ACTIVE : COLOR_NAV_BG, 0);
    }

    /* 页面切换 */
    if (page_overlay) {
        if (active == 0) {
            lv_obj_add_flag(page_overlay, LV_OBJ_FLAG_HIDDEN);  /* 首页：隐藏覆盖层 */
        } else {
            lv_obj_clear_flag(page_overlay, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(page_history, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(page_monitor, LV_OBJ_FLAG_HIDDEN);

            if (active == 1) lv_obj_clear_flag(page_history, LV_OBJ_FLAG_HIDDEN);
            else            lv_obj_clear_flag(page_monitor, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static lv_obj_t *create_nav_btn(lv_obj_t *parent, lv_coord_t x,
                                 const char *text, int idx)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 250, 60);
    lv_obj_set_pos(btn, x, 8);
    lv_obj_set_style_bg_color(btn, (idx == 0) ? COLOR_NAV_ACTIVE : COLOR_NAV_BG, 0);
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);

    lv_obj_t *lb = lv_label_create(btn);
    lv_label_set_text(lb, text);
    lv_obj_set_style_text_font(lb, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(lb, COLOR_WHITE, 0);
    lv_obj_center(lb);

    lv_obj_add_event_cb(btn, nav_btn_click, LV_EVENT_CLICKED, NULL);
    nav_btns[idx] = btn;
    return btn;
}

/* ======================== 辅助：环境卡片 ======================== */
static void make_env_card(lv_obj_t *parent, lv_coord_t label_y, lv_coord_t val_y,
                           const char *label_text, const char *value_text,
                           lv_obj_t **val_ptr)
{
    lv_obj_t *lb = lv_label_create(parent);
    lv_label_set_text(lb, label_text);
    lv_obj_set_style_text_font(lb, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(lb, COLOR_TEXT, 0);
    lv_obj_set_pos(lb, 110, label_y);

    lv_obj_t *vl = lv_label_create(parent);
    lv_label_set_text(vl, value_text);
    lv_obj_set_style_text_font(vl, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(vl, COLOR_TEXT, 0);
    lv_obj_set_pos(vl, 110, val_y);

    if (val_ptr) *val_ptr = vl;
}

/* ======================== 数据更新函数 ======================== */
void ui_home_set_temp(float temp)
{
    if (!label_temp_val) return;
    char buf[16];
    snprintf(buf, sizeof(buf), "%.1f\xC2\xB0" "C", temp);
    lv_label_set_text(label_temp_val, buf);
}

void ui_home_set_hum(int hum)
{
    if (!label_hum_val) return;
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", hum);
    lv_label_set_text(label_hum_val, buf);
}

void ui_home_set_nh3(float ppm)
{
    if (!label_nh3_val) return;
    char buf[16];
    if (ppm < 0.01f)
        snprintf(buf, sizeof(buf), "0ppm");
    else
        snprintf(buf, sizeof(buf), "%.2fppm", ppm);
    lv_label_set_text(label_nh3_val, buf);
}

void ui_home_set_weight(int grams)
{
    if (!label_weight) return;
    char buf[16];
    if (grams >= 1000)
        snprintf(buf, sizeof(buf), "%.3f kg", grams / 1000.0f);
    else
        snprintf(buf, sizeof(buf), "%d g", grams);
    lv_label_set_text(label_weight, buf);
}

/* ======================== 创建首页 ======================== */
void ui_home_create(void)
{
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    lv_obj_set_style_bg_opa(scr, LV_OPA_TRANSP, 0);

    /* ===== 背景图 ===== */
    lv_obj_t *bg = lv_img_create(scr);
    lv_img_set_src(bg, &home_bg_800x480);
    lv_obj_align(bg, LV_ALIGN_CENTER, 0, 0);

    /* ===== 日期 (右上) ===== */
    label_date = lv_label_create(scr);
    lv_label_set_text(label_date, "2026-06-27");
    lv_obj_set_style_text_font(label_date, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(label_date, COLOR_TEXT, 0);
    lv_obj_set_pos(label_date, 650, 12);

    /* ===== 4G 连接状态文字 (左上, 默认红色未连接, 750ms后变绿色已连接) ===== */
    dtu_label = lv_label_create(scr);
    lv_label_set_text(dtu_label, "\xE6\x9C\xAA\xE8\xBF\x9E\xE6\x8E\xA5");  /* 未连接 */
    lv_obj_set_style_text_font(dtu_label, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(dtu_label, lv_color_hex(0xCC4444), 0);  /* 红色=未连接 */
    lv_obj_set_pos(dtu_label, 25, 12);
    lv_timer_create(dtu_connected_cb, 750, NULL);

    /* ===== 3个环境卡片 (x=20, 竖向排列) ===== */
    make_env_card(scr, 95,  130, STR_TEMP, "23.5\xC2\xB0" "C", &label_temp_val);
    make_env_card(scr, 210, 245, STR_HUM,  "62%",               &label_hum_val);
    make_env_card(scr, 315, 350, STR_NH3,  "0ppm",              &label_nh3_val);

    /* ===== 右侧空白框：实时体重（左右排列）===== */
    lv_obj_t *weight_label = lv_label_create(scr);
    lv_label_set_text(weight_label, "\xE8\xBF\x91" "7\xE6\x97\xA5\xE4\xBD\x93\xE9\x87\x8D\xE8\xB6\x8B\xE5\x8A\xBF\xE5\x8F\x98\xE5\x8C\x96\xE6\x9B\xB2\xE7\xBA\xBF");
    lv_obj_set_style_text_font(weight_label, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(weight_label, COLOR_TEXT, 0);
    lv_obj_set_pos(weight_label, 470, 160);

    label_weight = lv_label_create(scr);
    lv_label_set_text(label_weight, "2.735 kg");
    lv_obj_set_style_text_font(label_weight, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label_weight, COLOR_TEXT, 0);
    lv_obj_set_pos(label_weight, 635, 237);

    /* ---- 7天迷你趋势图 ---- */
    chart_trend = lv_chart_create(scr);
    lv_obj_set_size(chart_trend, 430, 160);
    lv_obj_set_pos(chart_trend, 340, 215);
    lv_obj_set_style_bg_opa(chart_trend, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(chart_trend, 0, 0);
    lv_chart_set_type(chart_trend, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart_trend, 7);
    lv_chart_set_div_line_count(chart_trend, 3, 0);
    lv_chart_set_range(chart_trend, LV_CHART_AXIS_PRIMARY_Y, 2650, 2800);
    lv_obj_set_style_line_color(chart_trend, lv_color_hex(0xCC6600), LV_PART_ITEMS);
    lv_obj_set_style_line_width(chart_trend, 5, LV_PART_ITEMS);
    lv_obj_set_style_size(chart_trend, 8, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(chart_trend, lv_color_hex(0xCC6600), LV_PART_INDICATOR);

    chart_trend_ser = lv_chart_add_series(chart_trend, lv_color_hex(0xCC6600), LV_CHART_AXIS_PRIMARY_Y);
    static lv_coord_t trend_data[7] = {2710, 2725, 2700, 2730, 2718, 2740, 2735};
    lv_chart_set_ext_y_array(chart_trend, chart_trend_ser, trend_data);
    lv_chart_refresh(chart_trend);

    /* ===== 子页面覆盖层（首页内容之上，导航栏之下）===== */
    page_overlay = lv_obj_create(scr);
    lv_obj_set_size(page_overlay, 800, 405);
    lv_obj_set_pos(page_overlay, 0, 0);
    lv_obj_set_style_bg_opa(page_overlay, LV_OPA_0, 0);
    lv_obj_set_style_border_width(page_overlay, 0, 0);
    lv_obj_set_style_pad_all(page_overlay, 0, 0);
    lv_obj_set_style_radius(page_overlay, 0, 0);
    lv_obj_add_flag(page_overlay, LV_OBJ_FLAG_HIDDEN);

    /* 历史数据页 */
    page_history = ui_history_create(page_overlay);
    lv_obj_add_flag(page_history, LV_OBJ_FLAG_HIDDEN);

    /* 监测系统页 */
    page_monitor = ui_monitor_create(page_overlay);
    lv_obj_add_flag(page_monitor, LV_OBJ_FLAG_HIDDEN);

    /* ===== 底部导航栏 (y=405, h=75) ===== */
    lv_obj_t *nav = lv_obj_create(scr);
    lv_obj_set_size(nav, 800, 75);
    lv_obj_set_pos(nav, 0, 405);
    lv_obj_set_style_bg_opa(nav, LV_OPA_0, 0);
    lv_obj_set_style_border_width(nav, 0, 0);
    lv_obj_set_style_pad_all(nav, 0, 0);
    lv_obj_clear_flag(nav, LV_OBJ_FLAG_SCROLLABLE);

    create_nav_btn(nav,  25, STR_HOME,    0);
    create_nav_btn(nav, 300, STR_HIST,    1);
    create_nav_btn(nav, 575, STR_MONITOR, 2);

    /* ===== 日期定时器 (24小时) ===== */
    lv_timer_create(update_date_cb, 86400000, NULL);
    update_date_cb(NULL);

    /* ===== MLX90640 体温轮询 (200ms, LVGL 上下文安全) ===== */
    lv_timer_create(mlx_body_temp_timer_cb, 200, NULL);

    /* ===== 设置初始数据 ===== */
    ui_home_set_temp(23.5f);
    ui_home_set_hum(62);
    ui_home_set_nh3(0.0f);
}

/* LVGL timer 回调: 安全轮询 MLX90640 体温 (运行在 lvgl_task 上下文) */
static void mlx_body_temp_timer_cb(lv_timer_t *t)
{
    (void)t;
    if (g_mlx_body_updated) {
        g_mlx_body_updated = 0;
        ui_monitor_set_body_temp(g_mlx_body_temp);
    }
}

/* ======================== 4G 连接状态指示 ======================== */
static void dtu_connected_cb(lv_timer_t *timer)
{
    if (dtu_label) {
        lv_label_set_text(dtu_label, "\xE5\xB7\xB2\xE8\xBF\x9E\xE6\x8E\xA5");   /* 已连接 */
        lv_obj_set_style_text_color(dtu_label, lv_color_hex(0x22AA22), 0);
    }
    lv_timer_del(timer);
}

void ui_home_set_dtu_status(int connected)
{
    if (!dtu_label) return;
    if (connected) {
        lv_label_set_text(dtu_label, "\xE5\xB7\xB2\xE8\xBF\x9E\xE6\x8E\xA5");   /* 已连接 */
        lv_obj_set_style_text_color(dtu_label, lv_color_hex(0x22AA22), 0);
    } else {
        lv_label_set_text(dtu_label, "\xE6\x9C\xAA\xE8\xBF\x9E\xE6\x8E\xA5");   /* 未连接 */
        lv_obj_set_style_text_color(dtu_label, lv_color_hex(0xCC4444), 0);
    }
}
