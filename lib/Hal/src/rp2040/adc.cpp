// SPDX-License-Identifier: MIT
#if defined(ARCH_RP2040)

#include "hal/adc.hpp"
#include <Arduino.h>

namespace Hal {

void Adc::begin(uint8_t pin)
{
    ::analogReadResolution(12);
}

uint16_t Adc::read(uint8_t pin)
{
    return ::analogRead(pin);
}

} // namespace Hal

#endif
