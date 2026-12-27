// SPDX-License-Identifier: MIT
#pragma once

#include "connect/msp.hpp"
#include "connect/msp_processor.hpp"
#include "model.hpp"
#include "stream/read_writable.hpp"
#include "telemetry/telemetry_crsf.hpp"
#include "telemetry/telemetry_text.hpp"

namespace Espfc {

enum TelemetryProtocol
{
    TELEMETRY_PROTOCOL_TEXT,
    TELEMETRY_PROTOCOL_CRSF,
};

class TelemetryManager
{
public:
    TelemetryManager(Model &model);
    int process(Stream::ReadWritable &s, TelemetryProtocol protocol) const;
    int processMsp(Stream::ReadWritable &s, TelemetryProtocol protocol, Connect::MspMessage m, uint8_t origin);

private:
    Model &_model;
    Connect::MspProcessor _msp;
    Telemetry::TelemetryText _text;
    Telemetry::TelemetryCRSF _crsf;
};

} // namespace Espfc
