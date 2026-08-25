/**
 ***************************************************************************************************
 * Project: Smart Chicken Farm Monitoring System
 *
 * Hardware Platform: STM32H743 + 8-inch RGB LCD (800x480)
 *
 * Features:
 *   Environmental monitoring: SHT30 (temperature/humidity), MQ137 (ammonia)
 *   Weight monitoring: Dual HX711 channels (chicken weight + feed weight)
 *   RFID identification: Individual chicken tracking via RFID tags
 *   Thermal imaging: MLX90640 infrared thermal camera (32x24 pixel array)
 *   Connectivity: 4G DTU for Huawei Cloud IoT data upload
 *   UI: LVGL-based graphical interface with touch screen
 *   RTOS: FreeRTOS with mutex-protected shared sensor data
 ***************************************************************************************************
 * Hardware pin mapping:
 *   1. LED indicators: LED0 - PB0, LED1 - PB1
 *   2. Keys: KEY0 - PA1, WK_UP - PA0
 *   3. USART1: PA9/PA10 (debug console, 115200 bps)
 *   4. LCD: 4.3/5/5.5/7/8/10.1 inch RGB LCD (auto-detect via panel ID)
 *   5. Touch: Capacitive (GT9xxx/FT5206) or Resistive
 ***************************************************************************************************
 * Touch calibration:
 *   1. Press KEY0 to force calibration
 *   2. Tap the 5 crosshair points on screen with stylus
 *   3. Calibration complete when "Touch Screen Adjust OK!" appears
 ***************************************************************************************************
 * Notes:
 *   1. Serial terminal: 115200 bps, 8N1
 *   2. Commands are terminated with carriage return
 *   3. For 8-inch 800x1280 RGB panel, set RGB_80_8001280 to 1 in ltdc.h
 *   4. RGB888/ARGB8888: Remove RP1 and RP2 resistors on panel for extra GPIO
 ***************************************************************************************************
 */
