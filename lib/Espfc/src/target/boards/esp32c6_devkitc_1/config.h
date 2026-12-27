// SPDX-License-Identifier: MIT
#pragma once

// Board configuration for ESP32-C6-DevKitC-1.
// Pin map, buses, outputs and board defaults only; MCU capabilities live in
// target/esp32c6/target.h.

#if !defined(ESPFC_TARGET_MCU_ESP32C6)
#error "Board esp32c6_devkitc_1 requires the ESP32C6 MCU target"
#endif

// ESP32-C6 (RISC-V, wifi6, no psram on the devkit). Pin choice is a first pass
// for a compile trial, not a validated board layout:
// avoid strapping 4, 5, 8, 9, 15
// flash/psram 24-30 (reserved)
// usb/jtag 12, 13
// uart0 default 16, 17

#define ESPFC_INPUT
#define ESPFC_INPUT_PIN -1 // ppm

#define ESPFC_OUTPUT_COUNT 5
#define ESPFC_OUTPUT_0 0
#define ESPFC_OUTPUT_1 1
#define ESPFC_OUTPUT_2 2
#define ESPFC_OUTPUT_3 3
// fifth slot for one fixed wing airplane, ledc/servo only like the other riscv part
#define ESPFC_OUTPUT_4 11

#define ESPFC_SERIAL_0
#define ESPFC_SERIAL_0_TX 16
#define ESPFC_SERIAL_0_RX 17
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
#define ESPFC_I2C_0_SCL 20
#define ESPFC_I2C_0_SDA 21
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
