// SPDX-License-Identifier: MIT
#pragma once

// RP2040 (dual-core Cortex-M0+) MCU target: chip capabilities only.
// Board pins, buses, outputs and defaults live in target/boards/<board>/config.h.

#define ESPFC_TARGET_MCU_RP2040 1

#define ESPFC_GYRO_I2C_RATE_MAX 1000
#define ESPFC_GYRO_SPI_RATE_MAX 1000

// Bidirectional DShot is not implemented for this MCU.
#undef ESPFC_DSHOT_TELEMETRY
