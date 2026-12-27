// SPDX-License-Identifier: MIT
#include "hal/bt.hpp"

#if defined(ESPFC_BT) && defined(ESP32)

#include <NimBLEDevice.h>
#include <algorithm>
#include <cstring>

namespace Hal {

namespace {

// Nordic UART Service, the de-facto standard for MSP over BLE (SpeedyBee, BF
// configurator mobile apps and most serial bridges speak it)
const char *NUS_SERVICE = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
const char *NUS_RX_CHAR = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"; // client -> FC (write)
const char *NUS_TX_CHAR = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"; // FC -> client (notify)

// name handed to begin(); the advertising name must match it or scanners see a
// GAP name and an advertisement name that disagree
const char *DEFAULT_NAME = "ESPFC-AIO";
const char *devName = DEFAULT_NAME;

constexpr size_t BUF_SIZE = 4096;
// Upper bound only: the real chunk is min(this, mtu - 3). The GATT default MTU is
// 23 bytes, so notifying more than 20 bytes without negotiating first fails with
// EMSGSIZE and the MSP reply never leaves the chip.
constexpr size_t NOTIFY_CHUNK = 180;

uint8_t rxBuf[BUF_SIZE];
volatile size_t rxHead = 0;
volatile size_t rxTail = 0;

uint8_t txBuf[BUF_SIZE];
volatile size_t txHead = 0;
volatile size_t txTail = 0;

volatile bool linkUp = false;
volatile uint16_t connMtu = 23;
uint16_t connHandle = 0xFFFF;
volatile bool advertising = false;
bool advEnabled = true;     // user switch, bt on / bt off
bool advSuppressed = false; // armed suppression, transient
NimBLECharacteristic *txChar = nullptr;
NimBLEServer *bleServer = nullptr;
bool stackReady = false;

size_t ringCount(volatile size_t &head, volatile size_t &tail)
{
    const size_t h = head;
    const size_t t = tail;
    return (h >= t) ? (h - t) : (BUF_SIZE - t + h);
}

size_t ringPut(uint8_t *buf, volatile size_t &head, volatile size_t &tail, const uint8_t *data, size_t len)
{
    size_t written = 0;
    while (written < len) {
        const size_t next = (head + 1) % BUF_SIZE;
        if (next == tail) {
            break; // full
        }
        buf[head] = data[written++];
        head = next;
    }
    return written;
}

int ringPop(uint8_t *buf, volatile size_t &head, volatile size_t &tail)
{
    if (head == tail) {
        return -1;
    }
    const uint8_t c = buf[tail];
    tail = (tail + 1) % BUF_SIZE;
    return c;
}

void startAdvertising()
{
    if (!bleServer || !stackReady) {
        return;
    }
    if (!advEnabled || advSuppressed) {
        return;
    }
    NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
    adv->addServiceUUID(NUS_SERVICE);
    adv->setName(devName);
    adv->enableScanResponse(true);
    NimBLEDevice::startAdvertising();
    advertising = true;
}

class ServerCallbacks : public NimBLEServerCallbacks
{
public:
    void onConnect(NimBLEServer *server, NimBLEConnInfo &info) override
    {
        linkUp = true;
        connHandle = info.getConnHandle();
        connMtu = server->getPeerMTU(connHandle);
        if (connMtu == 0) {
            connMtu = 23;
        }
        NimBLEDevice::getServer()->updateConnParams(connHandle, 12, 24, 0, 400); // 15..30 ms
    }

    void onDisconnect(NimBLEServer *server, NimBLEConnInfo &info, int reason) override
    {
        (void)server;
        (void)info;
        (void)reason;
        linkUp = false;
        advertising = false;
        connHandle = 0xFFFF;
        connMtu = 23;
        // keep the pipe available for the next connect without a power cycle
        startAdvertising();
    }
};

class RxCallbacks : public NimBLECharacteristicCallbacks
{
public:
    void onWrite(NimBLECharacteristic *chr, NimBLEConnInfo &info) override
    {
        (void)info;
        const NimBLEAttValue &value = chr->getValue();
        if (value.size()) {
            Bt::pushRx(value.data(), value.size());
        }
    }
};

ServerCallbacks serverCallbacks;
RxCallbacks rxCallbacks;
BtClient btClient;

} // namespace

size_t Bt::pushRx(const uint8_t *data, size_t len)
{
    return ringPut(rxBuf, rxHead, rxTail, data, len);
}

bool Bt::begin(const char *name)
{
    if (stackReady) {
        return true;
    }

    devName = name ? name : DEFAULT_NAME;
    NimBLEDevice::init(devName);
    // ask for a 247 byte MTU so MSP replies larger than 20 bytes fit in one notify
    NimBLEDevice::setMTU(247);
    bleServer = NimBLEDevice::createServer();
    if (!bleServer) {
        return false;
    }
    bleServer->setCallbacks(&serverCallbacks);

    NimBLEService *service = bleServer->createService(NUS_SERVICE);
    if (!service) {
        return false;
    }

    NimBLECharacteristic *rxChar =
        service->createCharacteristic(NUS_RX_CHAR, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
    rxChar->setCallbacks(&rxCallbacks);

    txChar = service->createCharacteristic(NUS_TX_CHAR, NIMBLE_PROPERTY::NOTIFY);

    service->start();
    stackReady = true;
    startAdvertising();
    return true;
}

void Bt::poll()
{
    if (!stackReady || !txChar) {
        return;
    }
    if (!linkUp) {
        return;
    }
    if (rxHead == txTail && txHead == txTail) {
        return;
    }

    const size_t chunkMax = std::min<size_t>(NOTIFY_CHUNK, (connMtu > 3) ? (connMtu - 3) : 20);

    while (txHead != txTail) {
        const size_t head = txHead;
        const size_t tail = txTail;
        size_t len = (head >= tail) ? (head - tail) : (BUF_SIZE - tail);
        if (len > chunkMax) {
            len = chunkMax;
        }

        uint8_t chunk[NOTIFY_CHUNK];
        for (size_t i = 0; i < len; i++) {
            chunk[i] = txBuf[(tail + i) % BUF_SIZE];
        }
        if (!txChar->notify(chunk, len)) {
            break; // no buffers right now, retry on the next poll
        }
        txTail = (tail + len) % BUF_SIZE;
    }
}

bool Bt::isConnected()
{
    return linkUp;
}

void Bt::setAdvertising(bool on)
{
    advEnabled = on;
    if (!bleServer || !stackReady) {
        return;
    }
    if (on && !advSuppressed) {
        startAdvertising();
        return;
    }
    NimBLEDevice::stopAdvertising();
    advertising = false;
    if (linkUp && connHandle != 0xFFFF) {
        // in flight the app must not keep a live tuning link
        NimBLEDevice::getServer()->disconnect(connHandle);
    }
}

void Bt::setSuppressed(bool on)
{
    advSuppressed = on;
    if (on) {
        setAdvertising(advEnabled);
    } else if (advEnabled) {
        startAdvertising();
    }
}

bool Bt::isAdvertising()
{
    return advertising;
}

uint16_t Bt::payloadSize()
{
    return (connMtu > 3) ? (uint16_t)(connMtu - 3) : 20;
}

void Bt::onConnected(bool connected)
{
    linkUp = connected;
}

BtClient *getBtClient()
{
    return &btClient;
}

void BtClient::begin(const SerialDeviceConfig &conf)
{
    (void)conf;
}

void BtClient::updateBaudRate(int baud)
{
    (void)baud;
}

int BtClient::available()
{
    return (int)ringCount(rxHead, rxTail);
}

int BtClient::read()
{
    return ringPop(rxBuf, rxHead, rxTail);
}

size_t BtClient::readMany(uint8_t *c, size_t l)
{
    size_t n = 0;
    while (n < l) {
        const int v = ringPop(rxBuf, rxHead, rxTail);
        if (v < 0) {
            break;
        }
        c[n++] = (uint8_t)v;
    }
    return n;
}

int BtClient::peek()
{
    if (rxHead == rxTail) {
        return -1;
    }
    return rxBuf[rxTail];
}

void BtClient::flush()
{
    // drop anything queued towards the phone, nothing to flush on the input side
    txTail = txHead;
}

size_t BtClient::write(uint8_t c)
{
    return ringPut(txBuf, txHead, txTail, &c, 1);
}

size_t BtClient::write(const uint8_t *c, size_t l)
{
    return ringPut(txBuf, txHead, txTail, c, l);
}

int BtClient::availableForWrite()
{
    return (int)(BUF_SIZE - 1 - ringCount(txHead, txTail));
}

bool BtClient::isTxFifoEmpty()
{
    return txHead == txTail;
}

bool BtClient::isConnected() const
{
    return linkUp;
}

} // namespace Hal

#endif
