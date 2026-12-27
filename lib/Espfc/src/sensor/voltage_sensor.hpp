// SPDX-License-Identifier: MIT
#pragma once

#include "base_sensor.hpp"
#include "model.hpp"
#include "utils/filter.hpp"

namespace Espfc::Sensor {

class VoltageSensor : public BaseSensor
{
public:
    enum State
    {
        VBAT,
        IBAT
    };
    VoltageSensor(Model &model);
    int begin();
    int reload(ModelChangeEvent event);
    int update();
    int readVbat();
    int readIbat();

private:
    Model &_model;
    Utils::Filter _vFilterFast;
    Utils::Filter _vFilter;
    Utils::Filter _iFilterFast;
    Utils::Filter _iFilter;
    State _state;
};

} // namespace Espfc::Sensor
