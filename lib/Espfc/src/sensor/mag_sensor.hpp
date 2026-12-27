// SPDX-License-Identifier: MIT
#pragma once

#include "base_sensor.hpp"
#include "device/mag_device.hpp"
#include "model.hpp"

namespace Espfc::Sensor {

class MagSensor : public BaseSensor
{
public:
    MagSensor(Model &model);

    int begin();
    int reload(ModelChangeEvent event);
    int update();
    int read();
    int filter();

private:
    void calibrate();
    void resetCalibration();
    void updateCalibration();
    void applyCalibration();

    Model &_model;
    Device::MagDevice *_mag;
};

} // namespace Espfc::Sensor
