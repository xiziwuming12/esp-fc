// SPDX-License-Identifier: MIT
#pragma once

#include "hal/serial.hpp"
#include <cstddef>
#include <cstdint>

namespace Hal {

// BLE (Nordic UART Service) byte pipe, method set compatible with
// Device::SerialDeviceAdapter so it can be multiplexed with the WiFi client
// onto the same softserial MSP port.
class BtClient
{
public:
    void begin(const SerialDeviceConfig &conf);
    void updateBaudRate(int baud);
    int available();
    int read();
    size_t readMany(uint8_t *c, size_t l);
    int peek();
    void flush();
    size_t write(uint8_t c);
    size_t write(const uint8_t *c, size_t l);
    int availableForWrite();
    bool isTxFifoEmpty();
    bool isConnected() const;
};

class Bt
{
public:
    // allocate the stack and start advertising; safe to call once from SerialManager::begin()
    static bool begin(const char *name);
    // pump pending notifications out of the ring buffer, call from the serial task
    static void poll();
    static bool isConnected();
    // user switch (`bt on` / `bt off`), persistent for the power cycle
    static void setAdvertising(bool on);
    // transient suppression, used by the armed check to keep the 2.4 GHz band clean
    static void setSuppressed(bool on);
    static bool isAdvertising();
    // negotiated ATT MTU minus the 3 byte notification header, 20 until a peer
    // negotiates something bigger
    static uint16_t payloadSize();
    // called from the NimBLE host task
    static void onConnected(bool connected);
    static size_t pushRx(const uint8_t *data, size_t len);
};

BtClient *getBtClient();

} // namespace Hal
