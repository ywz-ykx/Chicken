# 鸡只智能称重与养殖监测系统

基于 STM32H743 的嵌入式养殖监测终端，面向散养鸡只个体称重和笼养饲料称重场景。系统通过 FreeRTOS 管理传感器任务，在 LVGL 触摸界面展示数据，并可经 4G DTU 上传至华为云 IoT。

## 主要功能

- 双路 HX711：鸡只体重和饲料重量
- RFID：识别鸡只脚环编号
- SHT30：采集环境温度、湿度
- MQ137：采集氨气浓度
- MLX90640：采集 32 x 24 红外热成像和体表温度
- 4G DTU：向华为云 IoT 上报 JSON 数据
- LVGL：800 x 480 RGB LCD 触摸界面
- FreeRTOS：传感器、显示和通信任务并发运行

## 技术规格

| 项目 | 配置 |
| --- | --- |
| MCU | STM32H743IITx / Cortex-M7 |
| 系统频率 | 480 MHz |
| 开发环境 | Keil MDK-ARM |
| 编译器 | ARM Compiler 5（工程配置 `uAC6=0`） |
| 图形库 | LVGL 8.2.0 |
| 实时系统 | FreeRTOS Kernel 11.1.0 |
| 调试串口 | USART1，115200，8N1 |
| 显示 | RGB LCD，常用配置 800 x 480 |

## 目录结构

| 目录 | 内容 |
| --- | --- |
| `Core/` | FreeRTOS 等核心配置 |
| `Drivers/` | CMSIS、STM32 HAL、板级和传感器驱动 |
| `FreeRTOS/` | 当前工程实际使用的 FreeRTOS 内核与 CM7 移植 |
| `lvgl/` | LVGL、显示/输入适配和项目 UI |
| `Middlewares/` | 内存管理等中间件 |
| `Projects/MDK-ARM/` | Keil 工程文件 `STM32H743.uvprojx` |
| `User/` | 程序入口、中断和系统文件 |
| `docs/` | 硬件接线、校准和第三方组件说明 |

`Output/`、`Projects/MDK-ARM/build/` 以及 IDE 用户缓存不会纳入版本控制。

## 构建方法

1. 安装 Keil MDK-ARM 和对应的 STM32H7 Device Family Pack。
2. 确保已安装 ARM Compiler 5；当前工程未配置为 ARM Compiler 6。
3. 打开 `Projects/MDK-ARM/STM32H743.uvprojx`。
4. 选择 `TOUCH` Target，核对屏幕型号、引脚和传感器接线。
5. 执行 Build，然后通过调试器下载至目标板。

本仓库没有提供自动化构建环境，首次使用时应在原工程使用的 Keil 环境中验证完整编译。

## 使用前配置

- 根据实际称重传感器重新执行去皮和比例系数校准。
- 核对 `Drivers/Hardware/4G_DTU/4g_dtu.c` 中的鸡舍编号、鸡只数量和体温阈值。
- 核对华为云产品模型中的属性名称、类型和单位。
- 根据屏幕型号检查 `Drivers/Hardware/LCD/ltdc.h` 中的面板配置。

详细接线与触摸校准步骤见 [`docs/hardware.md`](docs/hardware.md)。

## 许可证

项目自有代码采用 [MIT License](LICENSE)。STM32 HAL/CMSIS、FreeRTOS、LVGL 等第三方代码分别遵循其自身许可证，详情见 [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md)。
