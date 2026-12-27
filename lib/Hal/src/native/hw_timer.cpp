// SPDX-License-Identifier: MIT
#if defined(UNIT_TEST)

#include "hal/hw_timer.hpp"

namespace Hal {

// no hardware timer on host
bool HwTimer::begin(uint32_t intervalUs, Callback callback, void *arg)
{
    return false;
}

void HwTimer::end() {}

} // namespace Hal

#endif
