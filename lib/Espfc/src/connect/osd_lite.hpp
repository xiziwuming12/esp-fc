// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

#include "connect/osd_defs.hpp"
#include "connect/osd_symbols.hpp"
#include "model.hpp"
#include "stream/read_writable.hpp"
#include "utils/timer.hpp"

namespace Espfc::Connect {

// MSP DisplayPort OSD with Betaflight compatible positions, profiles and symbol codes.
// Supports both SD (30x16) and HD (53x20) canvases.
class OsdLite
{
public:
    // Betaflight accepts canvas announcements up to 63x31 (OSD_CANVAS_COLS_MAX/ROWS_MAX),
    // so the buffers must match or a 4K VTX canvas would be silently truncated
    static constexpr uint8_t MAX_COLS = 63;
    static constexpr uint8_t MAX_ROWS = 31;

    static constexpr uint8_t SD_COLS = 30;
    static constexpr uint8_t SD_ROWS = 16;
    static constexpr uint8_t HD_COLS = 53;
    static constexpr uint8_t HD_ROWS = 20;

    static constexpr uint8_t CMD_DISPLAYPORT = 182;
    static constexpr uint8_t DP_HEARTBEAT = 0;
    static constexpr uint8_t DP_RELEASE = 1;
    static constexpr uint8_t DP_CLEAR = 2;
    static constexpr uint8_t DP_WRITE = 3;
    static constexpr uint8_t DP_DRAW = 4;

    static constexpr uint8_t ATTR_BLINK = 0x40;
    // Betaflight caps one write_string at MSP_OSD_MAX_STRING_LENGTH = 30
    static constexpr uint8_t WRITE_MAX_CHARS = 30;
    // 1024 B of DP_WRITE per frame: at 115200 that is ~89 ms of line time, so a full
    // 53x20 redraw lands in 4-5 frames instead of ~18. The budget still bounds the
    // work done inside one slow-loop pass.
    static constexpr uint16_t FRAME_BYTE_BUDGET = 1024;
    // force a DP_DRAW after this many incomplete frames (~1 s at 12 Hz)
    static constexpr uint8_t MAX_PENDING_FRAMES = 12;
    // rx silence longer than this means the next burst comes from a device that just
    // (re)connected, so the diff cache has to be rebuilt
    static constexpr uint32_t RX_GAP_US = 500000;
    // last resort refresh, for a display port that never sends us a single byte: it
    // would otherwise keep showing only the cells that happen to move
    static constexpr uint32_t FULL_REDRAW_US = 30000000;
    static constexpr uint8_t STICK_COLS = 7;
    static constexpr uint8_t STICK_ROWS = 5;
    static constexpr uint8_t STICK_SPRITE_ROWS = 3;

    // Betaflight reports OSD_DEVICE_DETECTED once the display port is up; a VTX that
    // consumes our frames makes this true, which the configurator uses to enable elements
    static bool deviceReady()
    {
        return _deviceReady;
    }

    explicit OsdLite(Model &model);

    int begin(Stream::ReadWritable *serial);
    int update();

private:
    static bool _deviceReady;

    void send(uint8_t subcmd, const uint8_t *data, uint8_t len);
    void setupCanvas();
    void render();
    // returns true when every dirty cell went out, false when the byte budget or the
    // uart fifo cut the frame short (the remainder is re-sent on the next one)
    bool flushDiff();
    void forceFullRedraw(bool clear);

    bool visible(OsdItem item, bool ignoreProfile = false) const;
    uint8_t posX(OsdItem item) const;
    uint8_t posY(OsdItem item) const;
    bool blinkFor(OsdItem item) const;
    uint8_t attrOf(OsdItem item) const
    {
        return (uint8_t)(blinkFor(item) ? ATTR_BLINK : 0);
    }

    void putRaw(uint8_t y, uint8_t x, const char *text, uint8_t attr);
    void putAt(OsdItem item, const char *text);
    void putAtRight(OsdItem item, const char *text);
    void putAtInt(OsdItem item, int32_t value, uint8_t width);
    void putAtFloat(OsdItem item, float value, uint8_t decimals, uint8_t width);
    // value + Betaflight unit symbol, e.g. "12.34" then SYM_VOLT
    void putAtUnit(OsdItem item, float value, uint8_t decimals, uint8_t width, uint8_t unit);
    void putAtUnitStr(OsdItem item, float value, uint8_t decimals, uint8_t width, uint8_t unit, const char *suffix);

    void drawArtificialHorizon();
    void drawHorizonSidebars();
    void drawCompassBar();
    void drawHomeArrow();
    void drawStickOverlay(OsdItem item);
    uint8_t stickPosition(float value, uint8_t positions) const;

    const char *unitAltSuffix() const;
    const char *unitSpeedSuffix() const;
    const char *unitDistSuffix() const;
    float unitAlt(float meters) const;
    float unitDist(float meters) const;
    float unitSpeed(float kmh) const;
    float unitTemp(float celsius) const;

    float headingDeg() const;
    float timerValue(uint8_t idx) const;
    uint32_t timerSeconds(uint8_t idx) const;
    void formatTimer(uint8_t idx, char *out, size_t n) const;
    uint8_t timerPrefix(uint8_t idx) const;
    bool timerBlink(uint8_t idx) const;

    uint8_t warning() const;
    const char *warningText(uint8_t warn) const;
    const char *armBlockReason() const;
    void updateCounters();

    Model &_model;
    Stream::ReadWritable *_serial;
    Utils::Timer _drawTimer;
    Utils::Timer _hbTimer;
    uint32_t _ticks;
    uint32_t _armedTicks;
    float _elapsed;
    float _mahVoltRef; // last pack voltage, used to detect a battery swap
    float _flightTime; // time of the current flight (resets on disarm)
    float _lastFlight; // duration of the previous flight (BF OSD_TIMER_SRC_LAST_ARMED)
    bool _wasArmed;
    bool _blinkOn;
    uint8_t _lastCols;
    uint8_t _lastRows;
    float _armedElapsed;
    float _mah;
    float _dist;
    uint8_t _warnCache;
    uint8_t _cols;
    uint8_t _rows;
    char _chars[MAX_ROWS][MAX_COLS];
    char _sentChars[MAX_ROWS][MAX_COLS];
    // consecutive frames that ended with diffs still pending, used to force a draw
    // anyway so a constantly animating element cannot starve the device forever
    uint8_t _pendingFrames = 0;
    uint8_t _attr[MAX_ROWS][MAX_COLS];
    uint8_t _sentAttr[MAX_ROWS][MAX_COLS];
    // last heartbeat timestamp, used to drive the periodic full refresh
    uint32_t _lastHb = 0;
    uint32_t _lastFullDraw = 0;
    // last moment the device sent us anything; a burst after a silence is a reconnect
    uint32_t _lastRx = 0;
    // bytes the device pushed at us (some goggles poll or send their own requests)
    uint32_t _rxBytes = 0;
};

} // namespace Espfc::Connect
