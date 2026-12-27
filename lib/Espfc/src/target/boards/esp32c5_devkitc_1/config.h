// SPDX-License-Identifier: MIT
#pragma once

// Board configuration for ESP32-C5-DevKitC-1.
// Pin map, buses, outputs and board defaults only; MCU capabilities live in
// target/esp32c5/target.h.

#if !defined(ESPFC_TARGET_MCU_ESP32C5)
#error "Board esp32c5_devkitc_1 requires the ESP32C5 MCU target"
#endif

// ESP32-C5 (RISC-V, single core 240 MHz, dual-band wifi6, BLE). Pin choice is
// a first pass for a compile trial, not a validated board layout:
// avoid strapping 2, 3 (MTMS/MTDI), 7, 25, 26, 27, 28
// flash/psram 16-22 (reserved, not on the devkit headers)
// usb/jtag 13, 14
// uart0 default 11, 12 (on-board usb-uart bridge)
// onboard rgb led 27

#define ESPFC_INPUT
#define ESPFC_INPUT_PIN -1 // ppm

#define ESPFC_OUTPUT_COUNT 5
#define ESPFC_OUTPUT_0 8
#define ESPFC_OUTPUT_1 9
#define ESPFC_OUTPUT_2 10
#define ESPFC_OUTPUT_3 23
// fifth slot for one fixed wing airplane, bit-banged like the other riscv parts
#define ESPFC_OUTPUT_4 24

#define ESPFC_SERIAL_0
#define ESPFC_SERIAL_0_TX 11
#define ESPFC_SERIAL_0_RX 12
#define ESPFC_SERIAL_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_0_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_0_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_1
#define ESPFC_SERIAL_1_TX 6
#define ESPFC_SERIAL_1_RX 7
#define ESPFC_SERIAL_1_FN (SERIAL_FUNCTION_MSP) // shared: MSP config + MSP DisplayPort OSD on one wire
#define ESPFC_SERIAL_1_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_1_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_USB
#define ESPFC_SERIAL_USB_FN (SERIAL_FUNCTION_MSP)

#define ESPFC_SERIAL_SOFT_0
#define ESPFC_SERIAL_SOFT_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_SOFT_0_WIFI

#define ESPFC_OSD 1
#define ESPFC_OSD_PORT 2 // SerialPort index 2 = SERIAL_UART_1 (TX6/RX7); index 1 is UART0 (debug)

#define ESPFC_SERIAL_REMAP_PINS
#define ESPFC_SERIAL_DEBUG_PORT SERIAL_UART_0

#define ESPFC_SPI_0
#define ESPFC_SPI_0_SCK -1
#define ESPFC_SPI_0_MOSI -1
#define ESPFC_SPI_0_MISO -1

#define ESPFC_SPI_CS_GYRO -1
#define ESPFC_SPI_CS_BARO -1

#define ESPFC_I2C_0
#define ESPFC_I2C_0_SCL 1
#define ESPFC_I2C_0_SDA 0
#define ESPFC_I2C_0_SOFT

#define ESPFC_BUZZER_PIN -1
#define ESPFC_BUTTON_PIN -1
#define ESPFC_LED_PIN -1

#define ESPFC_ADC_VBAT
#define ESPFC_ADC_VBAT_PIN 4

#define ESPFC_ADC_IBAT
#define ESPFC_ADC_IBAT_PIN 5

#define ESPFC_ADC_SCALE (3.3f / 4096)

#define ESPFC_FEATURE_MASK (FEATURE_RX_SERIAL)
