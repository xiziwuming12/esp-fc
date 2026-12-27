// SPDX-License-Identifier: MIT
#include "control/gps_rescue.hpp"
#include "hal/time.hpp"
#include <algorithm>
#include <cmath>

namespace Espfc::Control {

namespace {
constexpr uint32_t RESCUE_TIMEOUT = 180000; // 3 minutes, then give the pilot control back
constexpr float ARRIVE_DISTANCE_M = 3.0f;   // close enough: hold instead of pushing
constexpr float MAX_GROUND_SPEED = 0.3f;    // m/s above which the gps course is trusted
} // namespace

int GpsRescue::begin()
{
    _active = false;
    _startTime = 0;
    return 1;
}

float GpsRescue::throttleFromPercent(uint8_t percent) const
{
    // stick travel is -1..1, so 50 percent maps to 0
    return (float)percent * 0.02f - 1.0f;
}

void GpsRescue::overrideInputs(float thrust, float pitch, float yaw)
{
    auto &ch = _model.state.input.ch;

    ch[AXIS_THRUST] = std::clamp(thrust, -1.0f, 1.0f);
    ch[AXIS_PITCH] = std::clamp(pitch, -1.0f, 1.0f);
    ch[AXIS_ROLL] = 0.0f;
    ch[AXIS_YAW] = std::clamp(yaw, -1.0f, 1.0f);
}

int GpsRescue::update()
{
    const auto &gps = _model.state.gps;

    const bool armed = _model.isModeActive(MODE_ARMED);
    const bool failsafe = _model.state.failsafe.phase != FC_FAILSAFE_IDLE;
    const bool ready = _model.config.gps.rescueEnabled && armed && failsafe && gps.isHomeValid();

    if (!ready) {
        if (_active) {
            _active = false;
            _model.logger.info().logln("RESCUE OFF");
        }
        return 0;
    }

    const uint32_t now = millis();
    if (!_active) {
        _active = true;
        _startTime = now;
        _model.logger.info().logln("RESCUE ON");
    }

    if (now - _startTime > RESCUE_TIMEOUT) {
        _active = false;
        _model.logger.info().logln("RESCUE TIMEOUT");
        return 0;
    }

    // heading: the gps course is only meaningful once the craft actually moves,
    // otherwise fall back to the estimated attitude yaw
    const float speed = (float)gps.velocity.raw.groundSpeed * 0.001f; // mm/s -> m/s
    const float heading = (speed > MAX_GROUND_SPEED) ? (float)gps.velocity.raw.heading * 1e-5f * (float)M_PI / 180.0f
                                                     : _model.state.attitude.euler.z;

    float err = gps.directionToHome - heading;
    while (err > (float)M_PI) {
        err -= 2.0f * (float)M_PI;
    }
    while (err < -(float)M_PI) {
        err += 2.0f * (float)M_PI;
    }

    const float yaw = std::clamp(err * 1.5f, -0.7f, 0.7f);

    const float dist = gps.distanceToHome;
    const float maxAngleRad = (float)_model.config.gps.rescueMaxAngle * (float)M_PI / 180.0f;
    const float angleLimit = _model.config.level.angleLimit > 0.f ? _model.config.level.angleLimit : maxAngleRad;
    float pitch = 0.0f;
    if (dist > ARRIVE_DISTANCE_M) {
        // angle mode channels are normalised against the configured angle limit, so a
        // full stick is the limit; scale down to the rescue angle
        const float wanted = std::clamp(dist / 40.0f, 0.4f, 1.0f) * maxAngleRad;
        pitch = std::clamp(wanted / angleLimit, 0.0f, 1.0f);
    }

    // altitude: climb to the configured return altitude above home, then hold it
    const float homeAlt = (float)gps.location.home.height * 0.001f; // mm -> m
    const float curAlt = (float)gps.location.raw.height * 0.001f;   // mm -> m
    const float targetAlt = homeAlt + (float)_model.config.gps.rescueReturnAlt;
    const float altErr = targetAlt - curAlt;

    const float gain = (float)_model.config.gps.rescueThrottleP * 0.02f / 10.0f; // per metre
    float thrust = throttleFromPercent(_model.config.gps.rescueThrottleHover) + altErr * gain;
    thrust = std::clamp(thrust, throttleFromPercent(_model.config.gps.rescueThrottleMin),
                        throttleFromPercent(_model.config.gps.rescueThrottleMax));

    overrideInputs(thrust, pitch, yaw);

    return 1;
}

} // namespace Espfc::Control
