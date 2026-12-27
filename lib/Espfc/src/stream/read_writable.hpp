// SPDX-License-Identifier: MIT
#pragma once

#include "hal/serial.hpp"
#include "stream/readable.hpp"
#include "stream/writable.hpp"

namespace Espfc::Stream {

// Bidirectional byte stream.
class ReadWritable : public Readable, public Writable
{
public:
    virtual void begin(const Hal::SerialDeviceConfig &config) = 0;
    virtual void updateBaudRate(int baud) = 0;

protected:
    ~ReadWritable() = default;
};

} // namespace Espfc::Stream
