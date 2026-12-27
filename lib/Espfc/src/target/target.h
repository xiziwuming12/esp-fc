// SPDX-License-Identifier: MIT
#pragma once

// MCU target selection, then board configuration selection.
// Keep the order: more specific ESP32 family macros must win over ESP32.

#if defined(ESP32S31)
#include "target/esp32s31/target.h"
#elif defined(ESP32C5)
#include "target/esp32c5/target.h"
#elif defined(ESP32C6)
#include "target/esp32c6/target.h"
#elif defined(ESP32C3)
#include "target/esp32c3/target.h"
#elif defined(ESP32S2)
#include "target/esp32s2/target.h"
#elif defined(ESP32S3)
#include "target/esp32s3/target.h"
#elif defined(ESP32)
#include "target/esp32/target.h"
#elif defined(ESP8266)
#include "target/esp8266/target.h"
#elif defined(ARCH_RP2350)
#include "target/rp2350/target.h"
#elif defined(ARCH_RP2040)
#include "target/rp2040/target.h"
#elif defined(UNIT_TEST)
#include "target/unittest/target.h"
#else
#error "Unsupported platform!"
#endif

#include "config.h"
