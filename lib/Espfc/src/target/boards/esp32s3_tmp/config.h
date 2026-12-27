// SPDX-License-Identifier: MIT
#pragma once

// Temporary ESP32-S3 dev board: UART0 on GPIO38/21.
// Pin map, buses, outputs and board defaults only; MCU capabilities live in
// target/esp32s3/target.h.

#if !defined(ESPFC_TARGET_MCU_ESP32S3)
#error "Board esp32s3_tmp requires the ESP32S3 MCU target"
#endif

// pins to avoid:
// strapping: 0, 3, 45, 46
// flash/psram: 26-37 (reserved)
// usb/jtag: 19, 20

#define ESPFC_INPUT
#define ESPFC_INPUT_PIN 6 // ppm

#define ESPFC_OUTPUT_COUNT 8
#define ESPFC_OUTPUT_0 39
#define ESPFC_OUTPUT_1 40
#define ESPFC_OUTPUT_2 41
#define ESPFC_OUTPUT_3 42
// slots 4-7 sit next to the four fpv pwm outputs above; they are only reachable
// through ledc (rmt has 4 transmitters), so they are pwm/servo only, no dshot
#define ESPFC_OUTPUT_4 38
#define ESPFC_OUTPUT_5 47
#define ESPFC_OUTPUT_6 21
#define ESPFC_OUTPUT_7 14

#define ESPFC_SERIAL_0
#ifndef ESPFC_SERIAL_0_TX
#define ESPFC_SERIAL_0_TX 38
#endif
#ifndef ESPFC_SERIAL_0_RX
#define ESPFC_SERIAL_0_RX 21
#endif
#define ESPFC_SERIAL_0_FN (SERIAL_FUNCTION_NONE) // free: RX or GPS
#define ESPFC_SERIAL_0_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_0_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_1
#define ESPFC_SERIAL_1_TX 16
#define ESPFC_SERIAL_1_RX 15
#define ESPFC_SERIAL_1_FN (SERIAL_FUNCTION_MSP) // shared: MSP config + MSP DisplayPort OSD on one wire
#define ESPFC_SERIAL_1_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_1_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_2
#define ESPFC_SERIAL_2_TX 18
#define ESPFC_SERIAL_2_RX 17
#define ESPFC_SERIAL_2_FN (SERIAL_FUNCTION_NONE) // free: RX or GPS
#define ESPFC_SERIAL_2_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_2_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_USB
#define ESPFC_SERIAL_USB_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_USB_REENUMERATE

#define ESPFC_SERIAL_SOFT_0
#define ESPFC_SERIAL_SOFT_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_SOFT_0_WIFI

// MSP DisplayPort OSD on UART1 (serial index 1 -> TX 16 / RX 15)
#define ESPFC_OSD 1
#define ESPFC_OSD_PORT 2 // SerialPort index 2 = SERIAL_UART_1 (TX16/RX15); index 1 would be UART0
#define ESPFC_SERIAL_REMAP_PINS
#define ESPFC_SERIAL_DEBUG_PORT SERIAL_USB

#define ESPFC_SPI_0
#define ESPFC_SPI_0_SCK 12
#define ESPFC_SPI_0_MOSI 11
#define ESPFC_SPI_0_MISO 13

#define ESPFC_SPI_CS_GYRO 8
#define ESPFC_SPI_CS_BARO 7

#define ESPFC_I2C_0
#define ESPFC_I2C_0_SCL 10
#define ESPFC_I2C_0_SDA 9
#define ESPFC_I2C_0_SOFT

#define ESPFC_BUZZER_PIN 5
#define ESPFC_BUTTON_PIN -1
#define ESPFC_LED_PIN -1

#define ESPFC_ADC_VBAT
#define ESPFC_ADC_VBAT_PIN 1

#define ESPFC_ADC_IBAT
#define ESPFC_ADC_IBAT_PIN 4

#define ESPFC_ADC_SCALE (3.3f / 4096)

#define ESPFC_FEATURE_MASK (FEATURE_RX_SERIAL)
