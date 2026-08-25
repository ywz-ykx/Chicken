/**
 * @file    ui_login.c
 * @brief   登录界面 - 背景图 + 输入框 + 键盘 + 验证
 */

#include "ui_login.h"
#include "ui_home.h"
#include <string.h>

LV_FONT_DECLARE(lv_font_cn_24);

/* ======================== 中文字符串 (UTF-8 hex) ======================== */
#define STR_USER    "\xE7\x94\xA8\xE6\x88\xB7\xE5\x90\x8D"
#define STR_PASS    "\xE5\xAF\x86\xE7\xA0\x81"
#define STR_LOGIN   "\xE7\x99\xBB\xE5\xBD\x95"
#define STR_OK      "\xE7\x99\xBB\xE5\xBD\x95\xE6\x88\x90\xE5\x8A\x9F"
#define STR_ERR     "\xE7\x94\xA8\xE6\x88\xB7\xE5\x90\x8D\xE6\x88\x96\xE5\xAF\x86\xE7\xA0\x81\xE9\x94\x99\xE8\xAF\xAF"
#define STR_ADMIN   "\xE8\xAF\xB7\xE8\x81\x94\xE7\xB3\xBB\xE7\xAE\xA1\xE7\x90\x86\xE5\x91\x98"

/* ======================== 背景图声明 ======================== */
LV_IMG_DECLARE(login_bg_new_800x480);

/* ======================== 控件引用 ======================== */
static lv_obj_t *ta_user;
static lv_obj_t *ta_pass;
static lv_obj_t *kb;

/* ======================== 键盘：点击空白收起 ======================== */
static void bg_click_cb(lv_event_t *e)
{
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
}

static void kb_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    }
}

static void ta_focus_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);
    lv_keyboard_set_textarea(kb, ta);
    lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);
}

/* ======================== msgbox 关闭 ======================== */
static void msgbox_close(lv_obj_t *box)
{
    if (box) lv_obj_del(box);
}

static void msgbox_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_VALUE_CHANGED) {
        /* 用户点了关闭按钮 */
        msgbox_close(lv_event_get_current_target(e));
    }
}

/* ======================== 登录验证 ======================== */
static void login_btn_cb(lv_event_t *e)
{
    const char *user = lv_textarea_get_text(ta_user);
    const char *pass = lv_textarea_get_text(ta_pass);

    if (strcmp(user, "ywz") == 0 && strcmp(pass, "123") == 0) {
        lv_obj_clean(lv_scr_act());
        if (kb) { lv_obj_del(kb); kb = NULL; }
        ui_home_create();
    } else {
        lv_obj_t *box = lv_msgbox_create(NULL, STR_ERR, NULL, NULL, true);
        lv_obj_set_width(box, 360);
        lv_obj_center(box);
        lv_obj_t *title = lv_msgbox_get_title(box);
        lv_obj_set_style_text_font(title, &lv_font_cn_24, 0);
        lv_obj_set_style_text_color(title, lv_color_hex(0xCC0000), 0);
        lv_obj_add_event_cb(box, msgbox_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    }
}

/* ======================== 忘记密码 ======================== */
static void forgot_cb(lv_event_t *e)
{
    lv_obj_t *box = lv_msgbox_create(NULL, STR_ADMIN, NULL, NULL, true);
    lv_obj_set_width(box, 360);
    lv_obj_center(box);
    lv_obj_t *title = lv_msgbox_get_title(box);
    lv_obj_set_style_text_font(title, &lv_font_cn_24, 0);
    lv_obj_add_event_cb(box, msgbox_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
}

/* ======================== 辅助：创建 textarea ======================== */
static lv_obj_t *create_ta(lv_obj_t *parent, const char *placeholder,
                            bool is_pwd, lv_coord_t y)
{
    lv_obj_t *ta = lv_textarea_create(parent);
    lv_obj_set_size(ta, 400, 44);
    lv_obj_set_pos(ta, 200, y);
    lv_textarea_set_one_line(ta, true);
    lv_textarea_set_max_length(ta, 20);
    lv_textarea_set_placeholder_text(ta, placeholder);
    lv_obj_set_style_bg_color(ta, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(ta, LV_OPA_90, 0);
    lv_obj_set_style_border_width(ta, 2, 0);
    lv_obj_set_style_border_color(ta, lv_color_hex(0xB0B0B0), 0);
    lv_obj_set_style_radius(ta, 8, 0);
    lv_obj_set_style_text_font(ta, &lv_font_simsun_16_cjk, 0);
    lv_obj_set_style_text_color(ta, lv_color_hex(0x333333), 0);
    lv_obj_set_style_pad_left(ta, 12, 0);
    if (is_pwd) lv_textarea_set_password_mode(ta, true);
    lv_obj_add_event_cb(ta, ta_focus_cb, LV_EVENT_FOCUSED, NULL);
    return ta;
}

/* ======================== 辅助：创建按钮 ======================== */
static lv_obj_t *create_btn(lv_obj_t *parent, const char *text, lv_coord_t y)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 400, 48);
    lv_obj_set_pos(btn, 200, y);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x2E8B57), 0);
    lv_obj_set_style_radius(btn, 24, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(label);

    return btn;
}

/* ======================== 主界面 ======================== */
void ui_login_create(void)
{
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    lv_obj_set_style_bg_opa(scr, LV_OPA_TRANSP, 0);

    /* ---- 背景图 ---- */
    lv_obj_t *bg = lv_img_create(scr);
    lv_img_set_src(bg, &login_bg_new_800x480);
    lv_obj_align(bg, LV_ALIGN_CENTER, 0, 0);

    /* ---- 空白点击层(收起键盘) ---- */
    lv_obj_t *tap_area = lv_obj_create(scr);
    lv_obj_set_size(tap_area, 800, 480);
    lv_obj_set_pos(tap_area, 0, 0);
    lv_obj_set_style_bg_opa(tap_area, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(tap_area, 0, 0);
    lv_obj_clear_flag(tap_area, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(tap_area, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(tap_area, bg_click_cb, LV_EVENT_CLICKED, NULL);

    /* ---- 用户名输入框 (下移) ---- */
    ta_user = create_ta(scr, STR_USER, false, 210);

    /* ---- 密码输入框 (下移) ---- */
    ta_pass = create_ta(scr, STR_PASS, true, 275);

    /* ---- 登录按钮 (下移) ---- */
    lv_obj_t *btn = create_btn(scr, STR_LOGIN, 345);
    lv_obj_add_event_cb(btn, login_btn_cb, LV_EVENT_CLICKED, NULL);

    /* ---- 忘记密码 (下移) ---- */
    lv_obj_t *forgot = lv_label_create(scr);
    lv_label_set_text(forgot, "\xE5\xBF\x98\xE8\xAE\xB0\xE5\xAF\x86\xE7\xA0\x81");
    lv_obj_set_style_text_font(forgot, &lv_font_cn_24, 0);
    lv_obj_set_style_text_color(forgot, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_pos(forgot, 520, 322);
    lv_obj_add_flag(forgot, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(forgot, forgot_cb, LV_EVENT_CLICKED, NULL);

    /* ---- 软键盘(放顶层,默认隐藏) ---- */
    kb = lv_keyboard_create(lv_layer_top());
    lv_obj_set_size(kb, 800, 240);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(kb, kb_event_cb, LV_EVENT_ALL, NULL);
    lv_keyboard_set_textarea(kb, ta_user);
}
