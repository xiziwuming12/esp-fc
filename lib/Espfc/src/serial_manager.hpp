// SPDX-License-Identifier: MIT
#pragma once

#include "connect/cli.hpp"
#include "connect/msp_processor.hpp"
#include "connect/osd_lite.hpp"
#include "connect/vtx.hpp"
#include "model.hpp"
#include "output/output_ibus.hpp"
#include "sensor/gps_sensor.hpp"
#include "stream/read_writable.hpp"
#include "telemetry_manager.hpp"
#ifdef ESPFC_SERIAL_SOFT_0_WIFI
#include "wireless.hpp"
#endif

namespace Espfc {

class SerialManager
{
public:
    SerialManager(Model &model, TelemetryManager &telemetry);

    int begin();
    int reload(ModelChangeEvent event);
    int update();

private:
    static Stream::ReadWritable *getSerialPortById(SerialPort portId);
    void processMsp(SerialPortState &ss);

    void next()
    {
        _current++;
        if (_current >= SERIAL_UART_COUNT) {
            _current = 0;
        }
    }

    Model &_model;
    size_t _current;
    // port that carries the MSP DisplayPort stream: the one marked OSD (bit 17) on the
    // configurator ports page, otherwise the compile time default for the target
    int8_t _osdPort = -1;

    Connect::MspProcessor _msp;
    Connect::Cli _cli;
    Connect::Vtx _vtx;
    Connect::OsdLite _osd;
    TelemetryManager &_telemetry;
    Output::OutputIBUS _ibus;
    Sensor::GpsSensor _gps;
#ifdef ESPFC_SERIAL_SOFT_0_WIFI
    Wireless _wireless;
#endif
};

} // namespace Espfc
