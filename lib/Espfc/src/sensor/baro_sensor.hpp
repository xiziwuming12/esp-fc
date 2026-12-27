// SPDX-License-Identifier: MIT
#pragma once

#include "device/baro_device.hpp"
#include "model.hpp"
#include "sensor/base_sensor.hpp"
#include "utils/filter.hpp"

namespace Espfc::Sensor {

class BaroSensor : public BaseSensor
{
public:
    enum BaroState
    {
        BARO_STATE_INIT,
        BARO_STATE_TEMP_GET,
        BARO_STATE_PRESS_GET,
    };

    BaroSensor(Model &model);

    int begin();
    int update();
    int read();
    int reload(ModelChangeEvent event);

private:
    bool readTemperature();
    bool readPressure();
    void updateAltitude();

    Model &_model;
    Device::BaroDevice *_baro;
    BaroState _state;
    Utils::Filter _temperatureFilter;
    Utils::Filter _pressureFilter;
    Utils::Filter _altitudeFilter;
    Utils::Filter _varioFilter;
    uint32_t _wait;
    int32_t _counter;
    float _biasAlpha;
    bool _first{true};
    bool _hasTemperature{false};
    bool _hasPressure{false};
};

} // namespace Espfc::Sensor
