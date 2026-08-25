# 硬件与校准说明

本文记录当前源码中已经配置的接口。修改硬件前请同时检查对应驱动和 Keil 工程配置。

## 主要接口

| 模块 | 接口 | 引脚/参数 |
| --- | --- | --- |
| 调试串口 | USART1 | PA9/PA10，115200，8N1 |
| 鸡只称重 HX711 | GPIO | SCK=PC2，DT=PC3 |
| 饲料称重 HX711 | GPIO | SCK=PC4，DT=PC5 |
| RFID | USART3 RX | PB11，9600，8N1 |
| SHT30 数据模块 | USART6 | RX=PG9，TX=PG11，9600，8N1 |
| 4G DTU | USART2 | RX=PA3，TX=PD5，115200，8N1 |
| MLX90640 | 软件 I2C | SCL=PB8，SDA=PB9 |
| MQ137 | ADC/GPIO | AO=PA5（ADC1_INP5），DO=PA7 |
| KEY0 | GPIO | PA1 |
| WK_UP | GPIO | PA0 |
| LED0 / LED1 | GPIO | PB0 / PB1 |

LCD 使用 STM32 LTDC RGB 接口，具体数据线、同步信号和面板选择见 `Drivers/Hardware/LCD/ltdc.h`。

## HX711 校准

两路 HX711 默认比例系数均为 `207.0f`，仅适用于开发时的传感器组合。更换称重传感器、机械结构或 HX711 模块后必须重新校准。

1. 清空秤台并等待读数稳定。
2. 执行去皮，记录空载偏移。
3. 放置已知质量的标准砝码。
4. 根据“去皮后的原始差值 / 标准质量”计算比例系数。
5. 分别验证鸡只称重通道和饲料称重通道。

当前实现位置：

- `Drivers/Hardware/HX711/hx711.c`
- `Drivers/Hardware/HX711/hx711_feed.c`

## 触摸校准

1. 按住或按下 KEY0 强制进入校准。
2. 使用触控笔依次点击屏幕上的 5 个十字点。
3. 出现 `Touch Screen Adjust OK!` 后完成校准。

## 显示配置

- 项目常用分辨率为 800 x 480。
- 若使用 8 英寸 800 x 1280 RGB 面板，请在 `Drivers/Hardware/LCD/ltdc.h` 中检查 `RGB_80_8001280`。
- 使用 RGB888/ARGB8888 时，部分开发板需要移除屏幕转接板上的 RP1、RP2 电阻以释放额外 GPIO；以实际硬件原理图为准。

## 上云前检查

- 确认 DTU 已配置为透传模式并连接正确的华为云端点。
- 确认云端产品模型与固件 JSON 字段一致。
- 明确 `weight`、`feed_amount` 的单位，目前源码按克处理。
- 按实际部署修改鸡舍编号、鸡只数量和告警阈值。
