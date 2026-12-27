// SPDX-License-Identifier: MIT
#pragma once

// ESP32 family capability macros shared by the HAL.
// Keeps the chip lists in one place instead of repeating them in every driver.

#if defined(ESP32C3) || defined(ESP32C6) || defined(ESP32C5) || defined(ESP32S31)
#define ESPFC_ESP32_RISCV
#endif

// GPIO W1TS/W1TC register layout and esp_cpu_get_cycle_count().
#if defined(ESP32C6) || defined(ESP32C5) || defined(ESP32S31)
#define ESPFC_ESP32_GPIO_V2
#endif

// ESP-IDF 6.x: gptimer only, legacy timer/mcpwm/i2s drivers removed.
#if defined(ESP32S31)
#define ESPFC_ESP32_IDF6
#endif

#if defined(ESP32) && !defined(ESPFC_ESP32_RISCV)
#define ESPFC_ESP32_RMT
#endif

#if defined(ESPFC_ESP32_RMT) && !defined(ESP32S2) && !defined(ESP32S3)
#define ESPFC_ESP32_CLASSIC
#endif
