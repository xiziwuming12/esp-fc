// SPDX-License-Identifier: MIT
#pragma once

#include "blackbox/blackbox.hpp"
#include "connect/buzzer.hpp"
#include "connect/ota_server.hpp"
#include "control/actuator.hpp"
#include "control/controller.hpp"
#include "control/gps_rescue.hpp"
#include "hardware.hpp"
#include "input.hpp"
#include "model.hpp"
#include "output/mixer.hpp"
#include "sensor_manager.hpp"
#include "serial_manager.hpp"
#include "telemetry_manager.hpp"

namespace Espfc {

class Espfc
{
public:
    Espfc();

    int load();
    int begin();
    int update(bool externalTrigger = false);
    int updateOther();

    int getGyroInterval() const
    {
        return _model.state.gyro.timer.interval;
    }

    bool beginGyroTimer(Hal::HwTimer::Callback callback)
    {
        return _model.state.gyro.hwTimer.begin(getGyroInterval(), callback);
    }

private:
    Model _model;
    Hardware _hardware;
    Control::Controller _controller;
    TelemetryManager _telemetry;
    Input _input;
    Control::Actuator _actuator;
    Control::GpsRescue _rescue;
    SensorManager _sensor;
    Output::Mixer _mixer;
    Blackbox::Blackbox _blackbox;
    Connect::Buzzer _buzzer;
    SerialManager _serial;
    uint32_t _loop_next;
};

} // namespace Espfc
