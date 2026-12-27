// SPDX-License-Identifier: MIT
#pragma once

// Board configuration selector. Select one ESPFC_BOARD_* macro in the build
// environment (platformio.ini sets it for every env).

#if defined(ESPFC_BOARD_LOLIN32)
#include "boards/lolin32/config.h"
#elif defined(ESPFC_BOARD_LOLIN_S3_MINI)
#include "boards/lolin_s3_mini/config.h"
#elif defined(ESPFC_BOARD_ESP32S3_TMP)
#include "boards/esp32s3_tmp/config.h"
#elif defined(ESPFC_BOARD_ESP32S2_SAOLA_1)
#include "boards/esp32s2_saola_1/config.h"
#elif defined(ESPFC_BOARD_ESP32C3_DEVKITM_1)
#include "boards/esp32c3_devkitm_1/config.h"
#elif defined(ESPFC_BOARD_ESP32C6_DEVKITC_1)
#include "boards/esp32c6_devkitc_1/config.h"
#elif defined(ESPFC_BOARD_ESP32C5_DEVKITC_1)
#include "boards/esp32c5_devkitc_1/config.h"
#elif defined(ESPFC_BOARD_ESP32S31_COREBOARD_1)
#include "boards/esp32s31_coreboard_1/config.h"
#elif defined(ESPFC_BOARD_ESP8266_D1_MINI)
#include "boards/esp8266_d1_mini/config.h"
#elif defined(ESPFC_BOARD_RP2040_PICO)
#include "boards/rp2040_pico/config.h"
#elif defined(ESPFC_BOARD_RP2350_PIPICO2)
#include "boards/rp2350_pipico2/config.h"
#elif defined(ESPFC_BOARD_UNIT_TEST)
#include "boards/unit_test/config.h"
#else
#error "No ESPFC_BOARD_* selected. Pass -DESPFC_BOARD_<board>."
#endif
