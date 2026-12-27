// SPDX-License-Identifier: MIT
#pragma once

#include "model.hpp"

namespace Espfc::Control {

// Autonomous return-to-home, Betaflight style knobs, conservative defaults.
// It does not run unless config.gps.rescueEnabled is set, the craft is armed, a
// home position exists and the rx link is already in failsafe, so a healthy link
// always keeps the pilot in command.
class GpsRescue
{
public:
    GpsRescue(Model &model): _model(model) {}

    int begin();
    int update();

    bool isActive() const
    {
        return _active;
    }

private:
    float throttleFromPercent(uint8_t percent) const;
    void overrideInputs(float thrust, float pitch, float yaw);

    Model &_model;
    bool _active = false;
    uint32_t _startTime = 0;
};

} // namespace Espfc::Control
