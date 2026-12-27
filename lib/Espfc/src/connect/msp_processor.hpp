// SPDX-License-Identifier: MIT
#pragma once

#include "connect/msp.hpp"
#include "connect/msp_parser.hpp"
#include "model.hpp"
#include "stream/read_writable.hpp"
#include <functional>

namespace Espfc::Connect {

class MspProcessor
{
public:
    MspProcessor(Model &model);
    bool parse(uint8_t c, MspMessage &msg);
    void processCommand(MspMessage &m, MspResponse &r, Stream::ReadWritable &s);
    void processEsc4way();
    void processRestart();
    void serializeFlashData(MspResponse &r, uint32_t address, const uint16_t size, bool useLegacyFormat,
                            bool allowCompression);

    void sendResponse(MspResponse &r, Stream::ReadWritable &s);
    void postCommand();
    void poll();
    bool debugSkip(uint8_t cmd);
    void debugMessage(const MspMessage &m);
    void debugResponse(const MspResponse &r);

private:
    Model &_model;
    MspParser _parser;
    bool _osdDirty = false;
    uint32_t _osdDirtyUs = 0;
    std::function<void(void)> _postCommand;
};

} // namespace Espfc::Connect
