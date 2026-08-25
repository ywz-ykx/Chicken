/**
 * @file    main_example.c
 * @brief   LVGL usage example - demonstrates how to use LVGL in a new project
 */

#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"

/* Required when using FreeRTOS */
#include "FreeRTOS.h"
#include "task.h"

/*********************
 *      DEFINES
 *********************/
#define LVGL_TASK_STACK_SIZE  1024
#define LVGL_TASK_PRIORITY    9

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void lvgl_task(void *param);
static void create_ui(void);

/* Event callback example */
static void btn_event_cb(lv_event_t *e);

/**********************
 *   GLOBAL VARIABLES
 **********************/
static lv_obj_t *label_counter;
static int counter = 0;

/**********************
 *   MAIN FUNCTION
 **********************/

int main(void)
{
    /* Step 1: Hardware initialization */
    HAL_Init();
    SystemClock_Config();  /* Configure system clock */
    delay_init();          /* Delay function init */

    /* Step 2: LCD and touch initialization (in respective porting files) */

    /* Step 3: LVGL initialization */
    lv_init();
    lv_port_disp_init();   /* Register display driver */
    lv_port_indev_init();  /* Register input driver */

    /* Step 4: Create UI */
    create_ui();

    /* Step 5: Start FreeRTOS task */
    xTaskCreate(lvgl_task, "lvgl", LVGL_TASK_STACK_SIZE, NULL,
                LVGL_TASK_PRIORITY, NULL);
    vTaskStartScheduler();

    /* Should never reach here */
    while(1) {}
}

/**********************
 *   LVGL TASK
 **********************/

/**
 * LVGL task - must periodically call lv_timer_handler()
 */
static void lvgl_task(void *param)
{
    (void)param;

    while(1) {
        lv_timer_handler();  /* LVGL core: refresh and input processing */
        vTaskDelay(pdMS_TO_TICKS(10));  /* 10ms delay */
    }
}

/**********************
 *   UI CREATION
 **********************/

/**
 * Create UI - build your GUI here
 */
static void create_ui(void)
{
    /* Get active screen */
    lv_obj_t *scr = lv_scr_act();

    /* Set screen background color */
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x2C3E50), 0);

    /* ===== Title label ===== */
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "LVGL Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    /* ===== Button ===== */
    lv_obj_t *btn = lv_btn_create(scr);
    lv_obj_set_size(btn, 120, 50);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, -30);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x27AE60), 0);
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_CLICKED, NULL);

    /* Label on button */
    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "Click Me");
    lv_obj_set_style_text_font(btn_label, &lv_font_montserrat_16, 0);

    /* ===== Counter label ===== */
    label_counter = lv_label_create(scr);
    lv_label_set_text(label_counter, "Count: 0");
    lv_obj_set_style_text_font(label_counter, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(label_counter, lv_color_hex(0xECF0F1), 0);
    lv_obj_align(label_counter, LV_ALIGN_CENTER, 0, 30);

    /* ===== Slider ===== */
    lv_obj_t *slider = lv_slider_create(scr);
    lv_obj_set_width(slider, 200);
    lv_obj_align(slider, LV_ALIGN_CENTER, 0, 80);
    lv_slider_set_range(slider, 0, 100);
    lv_slider_set_value(slider, 50, LV_ANIM_OFF);

    /* ===== Progress bar ===== */
    lv_obj_t *bar = lv_bar_create(scr);
    lv_obj_set_size(bar, 200, 20);
    lv_obj_align(bar, LV_ALIGN_CENTER, 0, 120);
    lv_bar_set_value(bar, 70, LV_ANIM_ON);
    lv_bar_set_range(bar, 0, 100);
}

/**********************
 *   EVENT CALLBACKS
 **********************/

/**
 * Button click event callback
 */
static void btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_CLICKED) {
        counter++;

        /* Update label text */
        char buf[32];
        lv_snprintf(buf, sizeof(buf), "Count: %d", counter);
        lv_label_set_text(label_counter, buf);
    }
}

/**********************
 *   FREERTOS HOOKS
 **********************/

/* Required FreeRTOS hook functions */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    while(1);  /* Stack overflow, halt */
}

void vApplicationMallocFailedHook(void)
{
    while(1);  /* Memory allocation failed, halt */
}
