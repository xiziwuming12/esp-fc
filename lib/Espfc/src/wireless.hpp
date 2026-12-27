// SPDX-License-Identifier: MIT
#pragma once

#include "device/serial_device_adapter.hpp"
#include "device/serial_mux.hpp"
#include "hal/wifi.hpp"
#ifdef ESPFC_BT
#include "hal/bt.hpp"
#endif
#include "model.hpp"

#ifdef ESPFC_SERIAL_SOFT_0_WIFI

namespace Espfc {

class Wireless : public Hal::WifiListener
{
    enum Status
    {
        STOPPED,
        STARTED,
    };

public:
    Wireless(Model &model);

    int begin();
    int update();

    void startAp();
    int connect();

    // stream the MSP port talks to: mux of whichever transports are up
    Stream::ReadWritable *stream()
    {
        return &_mux;
    }

    void onStaConnected(const char *ssid, int channel) override;
    void onStaGotIp(const char *ip) override;
    void onStaDisconnected() override;
    void onApStaConnected(const uint8_t *mac) override;

private:
    Model &_model;
    Status _status;
    Device::SerialDeviceAdapter<Hal::WifiClient> _adapter;
#ifdef ESPFC_BT
    Device::SerialDeviceAdapter<Hal::BtClient> _btAdapter;
#endif
    Device::SerialMux _mux;
    bool _btSuppressed = false;
    uint32_t _btResume = 0;
};

} // namespace Espfc

#endif
