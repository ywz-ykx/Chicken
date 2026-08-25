# Smart Chicken Farm Monitoring System

STM32H743-based embedded system for smart poultry-farm monitoring, with a focus on individual chicken and feed weighing.

## Features

- Dual HX711 channels for chicken weight and feed weight
- RFID identification for individual chicken tracking
- SHT30 temperature and humidity monitoring
- MQ137 ammonia concentration monitoring
- MLX90640 thermal imaging (32x24)
- 4G DTU data upload to Huawei Cloud IoT
- LVGL touchscreen UI on an RGB LCD
- FreeRTOS tasks with mutex-protected shared sensor data

## Hardware

- MCU: STM32H743
- Display: RGB LCD, commonly configured for 800x480
- Touch: GT9xxx/FT5206 capacitive or resistive controller
- Serial console: USART1, 115200 8N1

See [`readme.txt`](readme.txt) for the original project notes and touch-calibration procedure.

## Repository Layout

| Directory | Purpose |
| --- | --- |
| `Core/` | Application and FreeRTOS configuration headers |
| `Drivers/` | STM32 HAL, CMSIS, and board/sensor drivers |
| `FreeRTOS/` | FreeRTOS kernel and port |
| `lvgl/` | LVGL graphics library, UI, and display/input ports |
| `Middlewares/` | Supporting middleware |
| `Projects/MDK-ARM/` | Keil MDK project (`STM32H743.uvprojx`) |
| `User/` | Application entry point and interrupt/system files |

Generated files under `Output/` and `Projects/MDK-ARM/build/` are intentionally excluded from version control.

## Build

1. Install Keil MDK-ARM with an ARM Compiler compatible with the project.
2. Open `Projects/MDK-ARM/STM32H743.uvprojx`.
3. Check the target device, include paths, and sensor/LCD wiring for your board.
4. Build and download the target from Keil.

The project targets an STM32H743 running at 480 MHz. Hardware pin assignments and display calibration details are documented in `readme.txt` and the driver headers.

## Notes

- Sensor calibration constants and cloud-device parameters are board/deployment specific; review them before flashing.
- This repository contains source and project files only. Firmware binaries should be distributed through releases or build artifacts.

## License

No license has been selected yet. Until one is added, all rights are reserved by the copyright holder.
