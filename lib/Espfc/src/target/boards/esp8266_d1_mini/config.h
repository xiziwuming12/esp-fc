// SPDX-License-Identifier: MIT
#pragma once

// Board configuration for ESP8266 D1 mini.
// Pin map, buses, outputs and board defaults only; MCU capabilities live in
// target/esp8266/target.h.

#if !defined(ESPFC_TARGET_MCU_ESP8266)
#error "Board esp8266_d1_mini requires the ESP8266 MCU target"
#endif

#define ESPFC_INPUT
#define ESPFC_INPUT_PIN 13 // D7 - ppm

#define ESPFC_OUTPUT_COUNT 4 // 4 is minimum
#define ESPFC_OUTPUT_0 0     // D3
#define ESPFC_OUTPUT_1 14    // D5
#define ESPFC_OUTPUT_2 12    // D6
#define ESPFC_OUTPUT_3 15    // D8

#define ESPFC_SERIAL_0
#define ESPFC_SERIAL_0_TX 1
#define ESPFC_SERIAL_0_RX 3
#define ESPFC_SERIAL_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_0_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_0_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_1
#define ESPFC_SERIAL_1_TX 2 // D4
#define ESPFC_SERIAL_1_RX -1
#define ESPFC_SERIAL_1_FN (SERIAL_FUNCTION_NONE)
#define ESPFC_SERIAL_1_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_1_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_SOFT_0
#define ESPFC_SERIAL_SOFT_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_SOFT_0_WIFI

#define ESPFC_SERIAL_DEBUG_PORT SERIAL_UART_0

#define ESPFC_I2C_0
#define ESPFC_I2C_0_SCL 5 // D1
#define ESPFC_I2C_0_SDA 4 // D2
#define ESPFC_I2C_0_SOFT

#define ESPFC_BUZZER_PIN 16 // D0
#define ESPFC_BUTTON_PIN -1
#define ESPFC_LED_PIN -1

#define ESPFC_ADC_VBAT
#define ESPFC_ADC_VBAT_PIN 17 // A0

#define ESPFC_ADC_SCALE (1.0f / 1024)

#define ESPFC_FEATURE_MASK (FEATURE_RX_PPM)
