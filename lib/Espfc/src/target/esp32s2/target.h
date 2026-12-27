// SPDX-License-Identifier: MIT
#pragma once

// ESP32-S2 (single-core Xtensa LX7) MCU target: chip capabilities only.
// Board pins, buses, outputs and defaults live in target/boards/<board>/config.h.

#define ESPFC_TARGET_MCU_ESP32S2 1

#define ESPFC_GYRO_I2C_RATE_MAX 2000
#define ESPFC_GYRO_SPI_RATE_MAX 2000

#define ESPFC_DSHOT_TELEMETRY
