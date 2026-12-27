// SPDX-License-Identifier: MIT
#pragma once

#include "device/input/input_crsf.hpp"
#include "device/input/input_ibus.hpp"
#include "device/input/input_msp.hpp"
#include "device/input/input_ppm.hpp"
#include "device/input/input_sbus.hpp"
#include "device/input_device.hpp"
#include "hal/platform.hpp"
#include "model.hpp"
#include "telemetry_manager.hpp"
#if defined(ESPFC_HAL_ESPNOW)
#include "device/input/input_esp_now.hpp"
#endif

namespace Espfc {

enum FailsafeChannelMode
{
    FAILSAFE_MODE_AUTO,
    FAILSAFE_MODE_HOLD,
    FAILSAFE_MODE_SET,
    FAILSAFE_MODE_INVALID
};

enum InputPwmRange
{
    PWM_RANGE_MIN = 1000,
    PWM_RANGE_MID = 1500,
    PWM_RANGE_MAX = 2000
};

class Input
{
public:
    Input(Model &model, TelemetryManager &telemetry);

    int begin();
    int reload(ModelChangeEvent event);
    int update();

    int16_t getFailsafeValue(uint8_t c);
    void setInput(Axis i, float v, bool newFrame, bool noFilter = false);

    InputStatus readInputs();
    void processInputs();

    bool failsafe(InputStatus status);
    void failsafeIdle();
    void failsafeStage1();
    void failsafeStage2();
    void filterInputs(InputStatus status);

    void updateFrameRate();
    Device::InputDevice *getInputDevice();

private:
    Model &_model;
    TelemetryManager &_telemetry;
    Device::InputDevice *_device;
    Utils::Filter _filter[INPUT_CHANNELS];
    Device::Input::InputPPM _ppm;
    Device::Input::InputIBUS _ibus;
    Device::Input::InputSBUS _sbus;
    Device::Input::InputCRSF _crsf;
    Device::Input::InputMsp _mspRc;
#if defined(ESPFC_HAL_ESPNOW)
    Device::Input::InputEspNow _espnow;
#endif

    static constexpr uint32_t TENTH_TO_US = 100000UL;        // 1_000_000 / 10;
    static constexpr uint32_t FRAME_TIME_DEFAULT_US = 23000; // 23 ms
};

} // namespace Espfc
