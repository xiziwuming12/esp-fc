// SPDX-License-Identifier: MIT
#pragma once

#include "blackbox_serial_buffer.hpp"
#include "model.hpp"
#include "stream/read_writable.hpp"

namespace Espfc::Blackbox {

class Blackbox
{
public:
    Blackbox(Model &model);
    int begin();
    int update();

private:
    void updateData();
    void updateArmed();
    void updateMode();

    Model &_model;
    Stream::ReadWritable *_serial;
    BlackboxSerialBuffer _buffer;
    uint32_t _lastGpsTs = 0;
};

} // namespace Espfc::Blackbox
