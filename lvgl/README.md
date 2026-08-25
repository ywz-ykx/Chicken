# LVGL 资源包

## 文件结构

```
LVGL_资源包/
├── src/                    ← LVGL核心库(不要修改)
│   ├── core/               ← 核心模块
│   ├── draw/               ← 绘制模块
│   ├── extra/              ← 扩展模块
│   ├── font/               ← 字体文件
│   ├── hal/                ← 硬件抽象层
│   ├── misc/               ← 杂项工具
│   ├── widgets/            ← 控件库
│   └── lvgl.h              ← 主头文件
├── lv_conf.h               ← 配置文件(需要修改)
├── porting/                ← 移植模板
│   ├── lv_port_disp.c      ← 显示驱动模板
│   ├── lv_port_disp.h
│   ├── lv_port_indev.c     ← 输入驱动模板
│   └── lv_port_indev.h
├── example/                ← 示例代码
│   └── main_example.c      ← 完整使用示例
└── README.md               ← 本文件
```

## 快速移植步骤

### 第1步：复制文件

将以下文件复制到你的项目中：

```
你的项目/
├── Middlewares/LVGL/       ← 复制 src/ 和 lv_conf.h
├── Drivers/                ← 复制 porting/ 文件
└── App/                    ← 复制 example/ 作为参考
```

### 第2步：修改 lv_conf.h

关键配置项：

```c
/* 颜色深度 - 必须和你的LCD匹配 */
#define LV_COLOR_DEPTH 16        /* RGB565用16, RGB888用32 */

/* 屏幕分辨率 */
#define LV_HOR_RES 800           /* 宽度 */
#define LV_VER_RES 480           /* 高度 */

/* 内存大小 - 根据你的RAM调整 */
#define LV_MEM_SIZE (32*1024)    /* 32KB */

/* 刷新周期(毫秒) */
#define LV_DISP_DEF_REFR_PERIOD 10
#define LV_INDEV_DEF_READ_PERIOD 10
```

### 第3步：实现显示驱动

编辑 `lv_port_disp.c`，在 `disp_flush()` 中调用你的LCD驱动：

```c
static void disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    /* 方法1: 逐点绘制(简单) */
    for(int32_t y = area->y1; y <= area->y2; y++) {
        for(int32_t x = area->x1; x <= area->x2; x++) {
            LCD_Fast_DrawPoint(x, y, color_p->full);
            color_p++;
        }
    }

    /* 方法2: 窗口填充(快) */
    /*
    LCD_Set_Window(area->x1, area->y1, area->x2, area->y2);
    int32_t count = (area->x2 - area->x1 + 1) * (area->y2 - area->y1 + 1);
    for(int32_t i = 0; i < count; i++) {
        LCD_WriteRAM(color_p->full);
        color_p++;
    }
    */

    lv_disp_flush_ready(disp_drv);  /* 必须调用! */
}
```

### 第4步：实现输入驱动

编辑 `lv_port_indev.c`，实现触摸读取：

```c
static bool touchpad_is_pressed(void)
{
    /* 调用你的触摸检测函数 */
    return (tp_dev.sta & TP_PRES_DOWN) ? true : false;
}

static void touchpad_get_xy(lv_coord_t *x, lv_coord_t *y)
{
    /* 调用你的坐标读取函数 */
    *x = tp_dev.x[0];
    *y = tp_dev.y[0];
}
```

### 第5步：创建LVGL任务

```c
/* FreeRTOS任务 */
void lvgl_task(void *param)
{
    while(1) {
        lv_timer_handler();           /* LVGL核心刷新 */
        vTaskDelay(pdMS_TO_TICKS(10)); /* 10ms */
    }
}

/* main函数中 */
int main(void)
{
    /* 硬件初始化... */

    lv_init();
    lv_port_disp_init();
    lv_port_indev_init();

    /* 创建界面... */

    xTaskCreate(lvgl_task, "lvgl", 1024, NULL, 9, NULL);
    vTaskStartScheduler();
}
```

## 常用API速查

### 创建控件

```c
lv_obj_t *btn = lv_btn_create(parent);        /* 按钮 */
lv_obj_t *label = lv_label_create(parent);    /* 标签 */
lv_obj_t *ta = lv_textarea_create(parent);    /* 文本框 */
lv_obj_t *cb = lv_checkbox_create(parent);    /* 复选框 */
lv_obj_t *slider = lv_slider_create(parent);  /* 滑块 */
lv_obj_t *bar = lv_bar_create(parent);        /* 进度条 */
lv_obj_t *chart = lv_chart_create(parent);    /* 图表 */
lv_obj_t *table = lv_table_create(parent);    /* 表格 */
lv_obj_t *list = lv_list_create(parent);      /* 列表 */
lv_obj_t *dd = lv_dropdown_create(parent);    /* 下拉菜单 */
lv_obj_t *kb = lv_keyboard_create(parent);    /* 键盘 */
lv_obj_t *img = lv_img_create(parent);        /* 图片 */
```

### 设置属性

```c
/* 大小 */
lv_obj_set_size(obj, width, height);

/* 位置 */
lv_obj_align(obj, LV_ALIGN_CENTER, x, y);
lv_obj_set_pos(obj, x, y);

/* 样式 */
lv_obj_set_style_bg_color(obj, lv_color_hex(0xFF0000), 0);
lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
lv_obj_set_style_radius(obj, 10, 0);
lv_obj_set_style_border_width(obj, 2, 0);

/* 文字 */
lv_obj_set_style_text_color(obj, lv_color_hex(0xFFFFFF), 0);
lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, 0);
```

### 设置文本

```c
lv_label_set_text(label, "Hello");
lv_label_set_text_fmt(label, "Value: %d", 123);
lv_textarea_set_text(ta, "Input here");
```

### 事件处理

```c
/* 添加事件回调 */
lv_obj_add_event_cb(obj, event_cb, LV_EVENT_CLICKED, NULL);

/* 事件回调函数 */
static void event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *obj = lv_event_get_target(e);

    if(code == LV_EVENT_CLICKED) {
        /* 处理点击事件 */
    }
}
```

### 显示/隐藏

```c
lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);     /* 隐藏 */
lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);   /* 显示 */
```

### 屏幕切换

```c
lv_obj_t *new_scr = lv_obj_create(NULL);       /* 创建新屏幕 */
lv_scr_load(new_scr);                          /* 直接切换 */
lv_scr_load_anim(new_scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, false);  /* 动画切换 */
```

## 注意事项

1. **LVGL不是线程安全的** - 所有LVGL操作必须在同一个任务中
2. **内存要足够** - LVGL需要约32-64KB RAM
3. **刷新要及时** - disp_flush()完成后必须调用lv_disp_flush_ready()
4. **字体会占空间** - 中文字体很大，建议用外部Flash存储

## 更多资源

- 官方文档: https://docs.lvgl.io/
- API参考: https://docs.lvgl.io/8.3/index.html
- 示例: https://github.com/lvgl/lvgl/tree/master/examples
