// SPDX-License-Identifier: MIT
#pragma once

// Board configuration for native unit-test target.
// Pin map, buses, outputs and board defaults only; MCU capabilities live in
// target/unittest/target.h.

#if !defined(ESPFC_TARGET_MCU_UNITTEST)
#error "Board unit_test requires the UNITTEST MCU target"
#endif

#define ESPFC_INPUT
#define ESPFC_INPUT_PIN 0

#define ESPFC_OUTPUT_COUNT 4 // 4 is minimum
#define ESPFC_OUTPUT_0 1
#define ESPFC_OUTPUT_1 2
#define ESPFC_OUTPUT_2 3
#define ESPFC_OUTPUT_3 4

#define ESPFC_OUTPUT_PROTOCOL Hal::ESC_PROTOCOL_DISABLED
#define ESPFC_FEATURE_MASK (0)

#define ESPFC_SPI_0
#define ESPFC_SPI_0_SCK -1
#define ESPFC_SPI_0_MOSI -1
#define ESPFC_SPI_0_MISO -1

#define ESPFC_SPI_CS_GYRO -1
#define ESPFC_SPI_CS_BARO -1

#define ESPFC_I2C_0
#define ESPFC_I2C_0_SDA -1
#define ESPFC_I2C_0_SCL -1

#define ESPFC_SERIAL_0
#define ESPFC_SERIAL_0_TX -1
#define ESPFC_SERIAL_0_RX -1
#define ESPFC_SERIAL_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_0_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_0_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_DEBUG_PORT 0
#define ESPFC_BUZZER_PIN -1
#define ESPFC_BUTTON_PIN -1
#define ESPFC_LED_PIN -1
