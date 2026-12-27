// SPDX-License-Identifier: MIT
#pragma once

#include "model.hpp"
#include <hal/esc_driver.hpp>

namespace Espfc::Output {

class Mixer
{
public:
    Mixer(Model &model);
    int begin();
    int update();

    void updateMixer(const MixerConfig &mixer, float *outputs);
    float limitThrust(float thrust, ThrottleLimitType type, int8_t limit);
    float limitOutput(float output, const OutputChannelConfig &occ, int limit, bool servo);
    void writeOutput(const MixerConfig &mixer, float *out);
    void readTelemetry();
    float inline erpmToHz(float erpm);
    float inline erpmToRpm(float erpm);
    bool inline _stop(void);
    // a channel is a servo if the config says so, or if the mixer drives it as a
    // control surface on a fixed wing (GUI-selected mixer does not set roles)
    bool inline isServo(size_t channel) const;

private:
    Model &_model;
    Hal::EscDriver *_motor;
    Hal::EscDriver *_servo;

    Hal::EscDriver escMotor;
    Hal::EscDriver escServo;
    bool _fixedWing = false;
    uint32_t _attachMask = 0;  // bit per channel actually wired to a driver
    uint32_t _surfaceMask = 0; // bit per channel driven as a control surface
    uint32_t _lastOutputUs = 0;
    int16_t _servoLast[OUTPUT_CHANNELS];
    uint32_t _statsCounter;
    uint32_t _statsCounterMax;
    float _erpmToHz;
};

} // namespace Espfc::Output
