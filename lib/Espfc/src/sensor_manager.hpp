// SPDX-License-Identifier: MIT
#pragma once

#include "control/altitude.hpp"
#include "control/fusion.hpp"
#include "device/input/input_button.hpp"
#include "model.hpp"
#include "sensor/accel_sensor.hpp"
#include "sensor/baro_sensor.hpp"
#include "sensor/gyro_sensor.hpp"
#include "sensor/mag_sensor.hpp"
#include "sensor/voltage_sensor.hpp"

namespace Espfc {

class SensorManager
{
public:
    SensorManager(Model &model);

    int begin();
    int read();
    int preLoop();
    int postLoop();
    int fusion();
    // main task
    int update();
    // sub task
    int updateDelayed();

    int reload(ModelChangeEvent event);

private:
    Model &_model;
    Sensor::GyroSensor _gyro;
    Sensor::AccelSensor _accel;
    Sensor::MagSensor _mag;
    Sensor::BaroSensor _baro;
    Sensor::VoltageSensor _voltage;
    Control::Fusion _fusion;
    Control::Altitude _altitude;
    bool _fusionUpdate;
    Device::Input::InputButton _button;
};

} // namespace Espfc
