// SPDX-License-Identifier: MIT
#pragma once

#include "device/gyro_device.hpp"
#include "model.hpp"
#include "sensor/base_sensor.hpp"

namespace Espfc::Sensor {

class AccelSensor : public BaseSensor
{
public:
    AccelSensor(Model &model);

    int begin();
    int reload(ModelChangeEvent event);
    int update();
    int read();
    int filter();

private:
    void calibrate(VectorFloat &accel);

    Model &_model;
    Device::GyroDevice *_gyro;
    Utils::Filter _filter[AXIS_COUNT_RPY];
};

} // namespace Espfc::Sensor
