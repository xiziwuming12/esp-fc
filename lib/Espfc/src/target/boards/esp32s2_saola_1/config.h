// SPDX-License-Identifier: MIT
#pragma once

// Board configuration for ESP32-S2 Saola-1.
// Pin map, buses, outputs and board defaults only; MCU capabilities live in
// target/esp32s2/target.h.

#if !defined(ESPFC_TARGET_MCU_ESP32S2)
#error "Board esp32s2_saola_1 requires the ESP32S2 MCU target"
#endif

#define ESPFC_INPUT
#define ESPFC_INPUT_PIN 6 // ppm

#define ESPFC_OUTPUT_COUNT 4
#define ESPFC_OUTPUT_0 39
#define ESPFC_OUTPUT_1 40
#define ESPFC_OUTPUT_2 41
#define ESPFC_OUTPUT_3 42

#define ESPFC_SERIAL_0
#define ESPFC_SERIAL_0_TX 43
#define ESPFC_SERIAL_0_RX 44
#define ESPFC_SERIAL_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_0_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_0_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_1
#define ESPFC_SERIAL_1_TX 17
#define ESPFC_SERIAL_1_RX 16
#define ESPFC_SERIAL_1_FN (SERIAL_FUNCTION_RX_SERIAL)
#define ESPFC_SERIAL_1_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_1_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_USB
#define ESPFC_SERIAL_USB_FN (SERIAL_FUNCTION_MSP)

#define ESPFC_SERIAL_SOFT_0
#define ESPFC_SERIAL_SOFT_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_SOFT_0_WIFI

// MSP DisplayPort OSD on UART0 (GPIO43 TX / GPIO44 RX). The S2 keeps MSP config on
// the native USB CDC, so UART0 is free for the display port. No BLE: the S2 has
// WiFi only, its radio has no Bluetooth block at all.
#define ESPFC_OSD 1
#define ESPFC_OSD_PORT 1 // SerialPort index 1 = SERIAL_UART_0; index 0 is USB VCP

#define ESPFC_SERIAL_REMAP_PINS
#define ESPFC_SERIAL_DEBUG_PORT SERIAL_UART_0

#define ESPFC_SPI_0
#define ESPFC_SPI_0_SCK 12
#define ESPFC_SPI_0_MOSI 11
#define ESPFC_SPI_0_MISO 13

#define ESPFC_SPI_CS_GYRO 10
#define ESPFC_SPI_CS_BARO 7

#define ESPFC_I2C_0
#define ESPFC_I2C_0_SCL 9
#define ESPFC_I2C_0_SDA 8
#define ESPFC_I2C_0_SOFT

#define ESPFC_BUZZER_PIN 5
#define ESPFC_BUTTON_PIN -1
#define ESPFC_LED_PIN 15

#define ESPFC_ADC_VBAT
#define ESPFC_ADC_VBAT_PIN 1

#define ESPFC_ADC_IBAT
#define ESPFC_ADC_IBAT_PIN 4

#define ESPFC_ADC_SCALE (3.3f / 4096)

#define ESPFC_FEATURE_MASK (FEATURE_RX_SERIAL)
