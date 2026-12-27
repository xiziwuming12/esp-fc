// SPDX-License-Identifier: MIT
#pragma once

#include "stream/read_writable.hpp"

namespace Espfc::Device {

// Two transport pipes (WiFi TCP + BLE NUS) presented to the MSP processor as one
// softserial stream. Reads are taken from whichever pipe has bytes, writes are
// broadcast to every attached pipe so a request is answered on the same channel
// the client is listening on.
class SerialMux : public Stream::ReadWritable
{
public:
    void attach(Stream::ReadWritable *pipe)
    {
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (_pipes[i] == pipe) {
                return;
            }
            if (_pipes[i] == nullptr) {
                _pipes[i] = pipe;
                return;
            }
        }
    }

    void detach(Stream::ReadWritable *pipe)
    {
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (_pipes[i] == pipe) {
                _pipes[i] = nullptr;
            }
        }
    }

    void begin(const Hal::SerialDeviceConfig &config) override
    {
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (_pipes[i]) {
                _pipes[i]->begin(config);
            }
        }
    }

    void updateBaudRate(int baud) override
    {
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (_pipes[i]) {
                _pipes[i]->updateBaudRate(baud);
            }
        }
    }

    int available() override
    {
        int total = 0;
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (_pipes[i]) {
                total += _pipes[i]->available();
            }
        }
        return total;
    }

    int read() override
    {
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (_pipes[i] && _pipes[i]->available()) {
                const int v = _pipes[i]->read();
                if (v >= 0) {
                    return v;
                }
            }
        }
        return -1;
    }

    size_t readMany(uint8_t *data, size_t len) override
    {
        size_t n = 0;
        for (size_t i = 0; i < MAX_PIPES && n < len; i++) {
            if (_pipes[i]) {
                n += _pipes[i]->readMany(data + n, len - n);
            }
        }
        return n;
    }

    int peek() override
    {
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (_pipes[i] && _pipes[i]->available()) {
                const int v = _pipes[i]->peek();
                if (v >= 0) {
                    return v;
                }
            }
        }
        return -1;
    }

    int availableForWrite() override
    {
        int best = 0;
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (!_pipes[i]) {
                continue;
            }
            const int v = _pipes[i]->availableForWrite();
            if (v > best) {
                best = v;
            }
        }
        return best;
    }

    size_t write(uint8_t c) override
    {
        size_t ok = 0;
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (_pipes[i] && _pipes[i]->write(c)) {
                ok++;
            }
        }
        return ok ? 1 : 0;
    }

    size_t write(const uint8_t *data, size_t len) override
    {
        size_t best = 0;
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (!_pipes[i]) {
                continue;
            }
            const size_t n = _pipes[i]->write(data, len);
            if (n > best) {
                best = n;
            }
        }
        return best;
    }

    void flush() override
    {
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (_pipes[i]) {
                _pipes[i]->flush();
            }
        }
    }

    bool isTxFifoEmpty() override
    {
        for (size_t i = 0; i < MAX_PIPES; i++) {
            if (_pipes[i] && !_pipes[i]->isTxFifoEmpty()) {
                return false;
            }
        }
        return true;
    }

private:
    static constexpr size_t MAX_PIPES = 2;
    Stream::ReadWritable *_pipes[MAX_PIPES] = {nullptr, nullptr};
};

} // namespace Espfc::Device
