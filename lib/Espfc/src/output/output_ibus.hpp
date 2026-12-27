// SPDX-License-Identifier: MIT
#pragma once

#include "stream/read_writable.hpp"
#include "utils/timer.hpp"

namespace Espfc::Output {

class OutputIBUS
{
public:
    OutputIBUS();

    int begin(Stream::ReadWritable *serial);
    int update();

private:
    Stream::ReadWritable *_serial;
    Utils::Timer _timer;
};

} // namespace Espfc::Output
