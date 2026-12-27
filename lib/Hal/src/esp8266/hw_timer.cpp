// SPDX-License-Identifier: MIT
#if defined(ESP8266)

#include "hal/hw_timer.hpp"

namespace Hal {

// not implemented, single core target does not use it
bool HwTimer::begin(uint32_t intervalUs, Callback callback, void *arg)
{
    return false;
}

void HwTimer::end() {}

} // namespace Hal

#endif
