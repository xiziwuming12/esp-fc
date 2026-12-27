// SPDX-License-Identifier: MIT
#pragma once

// Board configuration for ESP32-C3-DevKitM-1.
// Pin map, buses, outputs and board defaults only; MCU capabilities live in
// target/esp32c3/target.h.

#if !defined(ESPFC_TARGET_MCU_ESP32C3)
#error "Board esp32c3_devkitm_1 requires the ESP32C3 MCU target"
#endif

// flash pins: 12-17 (reserved)
// usb pins: 18,19
// strapping pins: 2,8,9, must be high on boot
#define ESPFC_INPUT
#define ESPFC_INPUT_PIN -1 // ppm

#define ESPFC_OUTPUT_COUNT 5
#define ESPFC_OUTPUT_0 2
#define ESPFC_OUTPUT_1 3
#define ESPFC_OUTPUT_2 4
#define ESPFC_OUTPUT_3 5
// one spare pin so a fixed wing airplane (throttle + 2 flapperon + rudder +
// elevator = 5) fits; gpio 9 is free too but is a boot strapping pin
#define ESPFC_OUTPUT_4 11

#define ESPFC_SERIAL_0
#define ESPFC_SERIAL_0_TX 21
#define ESPFC_SERIAL_0_RX 20
#define ESPFC_SERIAL_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_0_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_0_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_1
#define ESPFC_SERIAL_1_TX 7
#define ESPFC_SERIAL_1_RX 10
#define ESPFC_SERIAL_1_FN (SERIAL_FUNCTION_MSP) // shared: MSP config + MSP DisplayPort OSD on one wire
#define ESPFC_SERIAL_1_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_1_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_USB
#define ESPFC_SERIAL_USB_FN (SERIAL_FUNCTION_MSP)

#define ESPFC_SERIAL_SOFT_0
#define ESPFC_SERIAL_SOFT_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_SOFT_0_WIFI

#define ESPFC_OSD 1
#define ESPFC_OSD_PORT 2 // SerialPort index 2 = SERIAL_UART_1 (TX7/RX10); index 1 is UART0 (debug)

#define ESPFC_SERIAL_REMAP_PINS
#define ESPFC_SERIAL_DEBUG_PORT SERIAL_UART_0

#define ESPFC_SPI_0
#define ESPFC_SPI_0_SCK -1
#define ESPFC_SPI_0_MOSI -1
#define ESPFC_SPI_0_MISO -1

#define ESPFC_SPI_CS_GYRO -1
#define ESPFC_SPI_CS_BARO -1

#define ESPFC_I2C_0
#define ESPFC_I2C_0_SCL 6
#define ESPFC_I2C_0_SDA 8
#define ESPFC_I2C_0_SOFT

#define ESPFC_BUZZER_PIN -1
#define ESPFC_BUTTON_PIN -1
#define ESPFC_LED_PIN -1

#define ESPFC_ADC_VBAT
#define ESPFC_ADC_VBAT_PIN 0

#define ESPFC_ADC_IBAT
#define ESPFC_ADC_IBAT_PIN 1

#define ESPFC_ADC_SCALE (3.3f / 4096)

#define ESPFC_FEATURE_MASK (FEATURE_RX_SERIAL)
