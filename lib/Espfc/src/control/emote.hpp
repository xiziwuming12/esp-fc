// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

namespace Espfc::Control {

// Scripted manoeuvres ("emotes"). A profile is a pure function of elapsed time
// that produces a single rate setpoint: the normal rate PID still flies it, so
// nothing here needs gyro feedback and it stays testable on the host.
enum EmoteKind : uint8_t
{
    EMOTE_NONE = 0,
    EMOTE_FLIP_360 = 1,
    EMOTE_ROLL_180 = 2,
};

struct EmoteProfile
{
    static constexpr uint32_t RAMP_MS = 100;    // slew in, no step into the PID
    static constexpr uint32_t DECEL_MS = 120;   // gentle enough not to overshoot
    static constexpr uint32_t BLIP_MS = 30;     // counter pulse to stop the spin
    static constexpr float BLIP_FACTOR = 0.15f; // fraction of peak, opposite sign

    static constexpr uint32_t FLIP_HOLD_MS = 390;
    static constexpr float FLIP_PEAK_DPS = 720.f;
    static constexpr uint32_t ROLL180_HOLD_MS = 140;
    static constexpr float ROLL180_PEAK_DPS = 720.f;

    static uint32_t holdMs(uint8_t kind)
    {
        return kind == EMOTE_ROLL_180 ? ROLL180_HOLD_MS : FLIP_HOLD_MS;
    }

    static float peakDps(uint8_t kind)
    {
        return kind == EMOTE_ROLL_180 ? ROLL180_PEAK_DPS : FLIP_PEAK_DPS;
    }

    static uint32_t durationMs(uint8_t kind)
    {
        return RAMP_MS + holdMs(kind) + DECEL_MS + BLIP_MS;
    }

    // rate in deg/s at t ms after the command, saturated ramp/hold/decel/blip
    static float rateDps(uint8_t kind, uint32_t t)
    {
        const float peak = peakDps(kind);
        const uint32_t hold = holdMs(kind);

        if (t < RAMP_MS) {
            return peak * static_cast<float>(t) / static_cast<float>(RAMP_MS);
        }
        t -= RAMP_MS;

        if (t < hold) {
            return peak;
        }
        t -= hold;

        if (t < DECEL_MS) {
            return peak * (1.f - static_cast<float>(t) / static_cast<float>(DECEL_MS));
        }
        t -= DECEL_MS;

        if (t < BLIP_MS) {
            return -peak * BLIP_FACTOR;
        }
        return 0.f;
    }
};

} // namespace Espfc::Control
