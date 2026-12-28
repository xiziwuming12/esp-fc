// SPDX-License-Identifier: MIT
#pragma once

#include "control/rates.hpp"
#include "model.hpp"

namespace Espfc::Control {

class Controller
{
public:
    Controller(Model &model);
    int begin();
    int reload(ModelChangeEvent event);
    int update();

    void outerLoopRobot();
    void innerLoopRobot();
    void outerLoop();
    void innerLoop();

    inline float getTpaFactor() const;
    inline void resetIterm();
    float calculateSetpointRate(int axis, float input) const;
    float calcualteAltHoldSetpoint() const;

private:
    void reloadFilter();
    void reloadPid();
    void updateAntiGravity(float throttle);

    Model &_model;
    Rates _rates;
    Utils::Filter _speedFilter;
    Utils::Filter _agThrottleFilter;

    float _agRate;
    float _agPrevThrottle;
    float _agThrottleD;
    float _agGain;
    float _agPGain;
};

} // namespace Espfc::Control
