// SPDX-License-Identifier: MIT
#include "osd_lite.hpp"
#include "hal/time.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace Espfc::Connect {

bool OsdLite::_deviceReady = false;

namespace {
enum Warn : uint8_t
{
    WARN_NONE = 0,
    WARN_RXLOSS,
    WARN_FAILSAFE,
    WARN_BAT_LOW,
    WARN_ARM_BLOCK,
};
} // namespace

OsdLite::OsdLite(Model &model)
    : _model(model), _serial(nullptr), _ticks(0), _armedTicks(0), _elapsed(0.0f), _mahVoltRef(0.0f), _flightTime(0.0f),
      _lastFlight(0.0f), _wasArmed(false), _blinkOn(true), _lastCols(0), _lastRows(0), _armedElapsed(0.0f), _mah(0.0f),
      _dist(0.0f), _warnCache(0), _cols(SD_COLS), _rows(SD_ROWS)
{
    std::memset(_chars, ' ', sizeof(_chars));
    std::memset(_sentChars, ' ', sizeof(_sentChars));
    std::memset(_attr, 0, sizeof(_attr));
    std::memset(_sentAttr, 0xFF, sizeof(_sentAttr));
}

int OsdLite::begin(Stream::ReadWritable *serial)
{
    _serial = serial;
    if (!_serial) {
        return 0;
    }

    setupCanvas();

    _drawTimer.setRate(12);
    _hbTimer.setRate(2);

    std::memset(_chars, ' ', sizeof(_chars));
    std::memset(_sentChars, ' ', sizeof(_sentChars));
    std::memset(_attr, 0, sizeof(_attr));
    std::memset(_sentAttr, 0xFF, sizeof(_sentAttr));
    _mah = 0.0f;

    send(DP_CLEAR, nullptr, 0);
    send(DP_HEARTBEAT, nullptr, 0);
    send(DP_DRAW, nullptr, 0);

    return 1;
}

void OsdLite::setupCanvas()
{
    // HD displayport (DJI / Walksnail / HDZero) uses 53x20, SD 30x16
    if (_model.config.osdVideoSystem == 3) {
        _cols = HD_COLS;
        _rows = HD_ROWS;
    } else if (_model.config.osdVideoSystem == 2) {
        // NTSC carries 13 lines, PAL 16 (Betaflight VIDEO_LINES_NTSC / VIDEO_LINES_PAL)
        _cols = SD_COLS;
        _rows = 13;
    } else {
        _cols = SD_COLS;
        _rows = SD_ROWS;
    }

    _model.config.canvasCols = _cols;
    _model.config.canvasRows = _rows;
}

int OsdLite::update()
{
    if (!_serial) {
        return 0;
    }

    // drain whatever the display port sends us (some goggles poll the fc, some send
    // their own displayport requests). nothing here needs a reply, but an unread rx
    // fifo would eventually overflow and the frames would be silently dropped.
    {
        const size_t avail = _serial->available();
        if (avail > 0) {
            uint8_t tmp[32];
            const size_t n = _serial->readMany(tmp, avail > sizeof(tmp) ? sizeof(tmp) : avail);
            const uint32_t now = micros();

            // a burst after a long silence is a device that just (re)connected: its screen
            // is blank and the diff cache means nothing to it, so rebuild everything
            if (!_lastRx || (now - _lastRx) > RX_GAP_US) {
                forceFullRedraw(true);
                _model.logger.info().logln("OSD RECONNECT");
            }
            _lastRx = now;

            if (n && !_rxBytes) {
                _model.logger.info().logln("OSD RX LINK");
            }
            _rxBytes += n;
        }
    }

    if (_hbTimer.check()) {
        // heartbeats only go out, they say nothing about whether anyone listened, so a
        // periodic unconditional refresh is the only way a device that missed the boot
        // frame ever gets the static cells
        const uint32_t now = micros();
        if (!_lastFullDraw || (now - _lastFullDraw) > FULL_REDRAW_US) {
            forceFullRedraw(false);
        }
        _lastHb = now;

        send(DP_HEARTBEAT, nullptr, 0);
        _deviceReady = true;
    }

    if (_drawTimer.check()) {
        updateCounters();

        // HardwareSerial::write() blocks when the TX fifo is full; never let an OSD
        // burst stall the main loop, just try again on the next frame
        if (_serial->availableForWrite() < 48) {
            return 1;
        }

        render();
        const bool flushed = flushDiff();

        // DP_DRAW tells the device to show what it has. Sending it while diffs are
        // still pending makes the screen crawl on large redraws (a CMS page change
        // dirties every cell), so hold it until the frame is complete. The counter is
        // the safety valve for elements that change every frame (timers, blink).
        if (flushed) {
            _pendingFrames = 0;
            send(DP_DRAW, nullptr, 0);
        } else if (_pendingFrames < MAX_PENDING_FRAMES) {
            _pendingFrames++;
        } else {
            _pendingFrames = 0;
            send(DP_DRAW, nullptr, 0);
        }
    }

    return 1;
}

void OsdLite::updateCounters()
{
    _ticks++;

    // the OSD port is serviced by the serial round robin, so the real frame period
    // can be longer than the requested 125 ms; use the measured delta
    float dt = (float)_drawTimer.delta * 1e-6f;
    if (dt < 0.005f || dt > 1.5f) {
        dt = 0.125f;
    }

    _elapsed += dt;

    const bool armed = _model.isModeActive(MODE_ARMED);
    if (armed) {
        _armedElapsed += dt;
        _flightTime += dt;
    } else if (_wasArmed) {
        // disarm edge: freeze this flight, start the next one from zero
        _lastFlight = _flightTime;
        _flightTime = 0.0f;
    }
    if (armed && !_wasArmed) {
        _dist = 0.0f; // new flight starts at zero, BF resets distanceFlown on home set
    }

    _wasArmed = armed;

    if (_model.state.gps.isHomeValid() && armed) {
        const float vn = (float)_model.state.gps.velocity.raw.north;
        const float ve = (float)_model.state.gps.velocity.raw.east;
        _dist += sqrtf(vn * vn + ve * ve) * 0.001f * dt; // mm/s -> m
    }

    if (_model.state.battery.current > 0.05f) {
        _mah += _model.state.battery.current * dt / 3.6f;
    }

    // a fresh pack: disarmed, current near zero and the voltage jumped up. Clear the
    // consumed capacity so mAh counts per battery instead of per power-on
    const float vbat = _model.state.battery.voltage;
    if (!_model.isModeActive(MODE_ARMED) && _model.state.battery.current < 0.05f && vbat > 3.0f) {
        if (_mahVoltRef > 3.0f && vbat > _mahVoltRef + 0.3f) {
            _mah = 0.0f;
        }
        _mahVoltRef = vbat;
    }
}

bool OsdLite::visible(OsdItem item, bool ignoreProfile) const
{
    const uint16_t p = _model.config.osdPositions[item];
    if (ignoreProfile) {
        return osdPosVisible(p);
    }
    uint8_t profile = _model.config.osdProfile;
    if (profile > 2) {
        profile = 0;
    }
    return osdPosVisibleFor(p, profile);
}

uint8_t OsdLite::posX(OsdItem item) const
{
    return osdPosX(_model.config.osdPositions[item]);
}

uint8_t OsdLite::posY(OsdItem item) const
{
    return osdPosY(_model.config.osdPositions[item]);
}

bool OsdLite::blinkFor(OsdItem item) const
{
    const uint8_t warn = _warnCache;

    switch (item) {
    case OSD_WARNINGS:
        return warn != WARN_NONE;
    case OSD_MAIN_BATT_VOLTAGE:
    case OSD_AVG_CELL_VOLTAGE:
        // Betaflight blinks both voltmeters whenever the pack is not OK
        return _model.state.battery.warn(_model.config.vbat.cellWarning);
    case OSD_GPS_SATS:
        return !_model.state.gps.fix || _model.state.gps.numSats < 4;
    case OSD_MAH_DRAWN:
    case OSD_REMAINING_TIME_ESTIMATE:
        return _model.config.osdCapAlarm > 0 && _mah >= (float)_model.config.osdCapAlarm;
    case OSD_MAIN_BATT_USAGE:
        return (_model.config.osdCapAlarm > 0 && _mah >= (float)_model.config.osdCapAlarm) ||
               (_model.config.osdCapAlarm == 0 && _model.state.battery.warn(_model.config.vbat.cellWarning));
    case OSD_ITEM_TIMER_1:
        return timerBlink(0);
    case OSD_ITEM_TIMER_2:
        return timerBlink(1);
    case OSD_ALTITUDE:
        return _model.config.osdAltAlarm > 0 && _model.isModeActive(MODE_ARMED) &&
               _model.state.altitude.height >= (float)_model.config.osdAltAlarm;
    default:
        return false;
    }
}

// MSP v1 frame: '$' 'M' '<' size cmd payload... xor
void OsdLite::send(uint8_t subcmd, const uint8_t *data, uint8_t len)
{
    if (!_serial) {
        return;
    }

    // 3 header + size + cmd + subcmd + payload + checksum must fit buf[72]
    if (len > 64) {
        len = 64;
    }

    uint8_t buf[72];
    const uint8_t size = (uint8_t)(1 + len);
    uint8_t sum = (uint8_t)(size ^ CMD_DISPLAYPORT ^ subcmd);

    buf[0] = '$';
    buf[1] = 'M';
    buf[2] = '>'; // same as Betaflight msp_serial.c: FC -> device is '>'

    buf[3] = size;
    buf[4] = CMD_DISPLAYPORT;
    buf[5] = subcmd;

    for (uint8_t i = 0; i < len && (uint8_t)(6 + i) < (uint8_t)sizeof(buf); i++) {
        buf[6 + i] = data[i];
        sum ^= data[i];
    }

    buf[6 + len] = sum;
    _serial->write(buf, (size_t)(7 + len));
}

void OsdLite::putRaw(uint8_t y, uint8_t x, const char *text, uint8_t attr)
{
    if (!text || y >= _rows) {
        return;
    }

    // goggles that ignore ATTR_BLINK would never blink: blank the element during the
    // off phase instead (Betaflight does the same when useDeviceBlink is disabled)
    if ((attr & ATTR_BLINK) && !_model.config.osdUseDeviceBlink && !_blinkOn) {
        return;
    }
    while (*text && x < _cols) {
        _chars[y][x] = *text++;
        _attr[y][x] = attr;
        x++;
    }
}

void OsdLite::putAt(OsdItem item, const char *text)
{
    if (!text || !visible(item)) {
        return;
    }
    putRaw(posY(item), posX(item), text, attrOf(item));
}

void OsdLite::putAtUnitStr(OsdItem item, float value, uint8_t decimals, uint8_t width, uint8_t unit, const char *suffix)
{
    if (!visible(item)) {
        return;
    }

    char tmp[20];
    if (decimals) {
        std::snprintf(tmp, sizeof(tmp), "%*.*f", (int)width, (int)decimals, (double)value);
    } else {
        std::snprintf(tmp, sizeof(tmp), "%*ld", (int)width, (long)value);
    }

    // symbol first (Betaflight draws the glyph before the number), then the unit text
    const size_t n = std::strlen(tmp);
    if (n + 1 + std::strlen(suffix) < sizeof(tmp)) {
        tmp[n] = (char)unit;
        tmp[n + 1] = '\0';
        std::strncat(tmp, suffix, sizeof(tmp) - n - 2);
    }

    putAtRight(item, tmp);
}

void OsdLite::putAtRight(OsdItem item, const char *text)
{
    if (!text || !visible(item)) {
        return;
    }
    // Betaflight's osdPrintFloat never pads, so the number starts exactly at the
    // configured column; keep the printf widths for rounding but drop the leading
    // spaces, otherwise every element sits 1..5 cells right of its saved position
    while (*text == ' ') {
        text++;
    }
    putRaw(posY(item), posX(item), text, attrOf(item));
}

void OsdLite::putAtInt(OsdItem item, int32_t value, uint8_t width)
{
    char tmp[16];
    std::snprintf(tmp, sizeof(tmp), "%*ld", (int)width, (long)value);
    putAtRight(item, tmp);
}

void OsdLite::putAtFloat(OsdItem item, float value, uint8_t decimals, uint8_t width)
{
    char tmp[16];
    if (decimals) {
        std::snprintf(tmp, sizeof(tmp), "%*.*f", (int)width, (int)decimals, (double)value);
    } else {
        std::snprintf(tmp, sizeof(tmp), "%*ld", (int)width, (long)value);
    }
    putAtRight(item, tmp);
}

void OsdLite::putAtUnit(OsdItem item, float value, uint8_t decimals, uint8_t width, uint8_t unit)
{
    if (!visible(item)) {
        return;
    }

    char tmp[20];
    if (decimals) {
        std::snprintf(tmp, sizeof(tmp), "%*.*f", (int)width, (int)decimals, (double)value);
    } else {
        std::snprintf(tmp, sizeof(tmp), "%*ld", (int)width, (long)value);
    }

    const size_t n = std::strlen(tmp);
    if (n + 1 < sizeof(tmp)) {
        tmp[n] = (char)unit;
        tmp[n + 1] = '\0';
    }

    putAtRight(item, tmp);
}

void OsdLite::drawArtificialHorizon()
{
    if (!visible(OSD_ARTIFICIAL_HORIZON)) {
        return;
    }

    const uint8_t cx = posX(OSD_ARTIFICIAL_HORIZON);
    const uint8_t cy = posY(OSD_ARTIFICIAL_HORIZON);

    // Betaflight geometry: 9 bar sprites, each one covering an 1/9 row slice.
    // roll/pitch are shown in tenths of a degree, as Betaflight does internally.
    const int roll10 = (int)lrintf(Utils::toDeg(_model.state.attitude.euler.x) * 10.0f);
    const int pitch10 = (int)lrintf(Utils::toDeg(_model.state.attitude.euler.y) * 10.0f);

    int pitchTerm = pitch10 / 8; // 20 deg full scale -> 25/200 factor, kept simple
    pitchTerm -= 41;             // centre bias, matches BF's 4*9+5 sprite offset

    for (int i = 0; i < (int)Sym::AH_SYMBOL_COUNT; i++) {
        const int x = i - 4;
        const int y = ((-roll10 * x) / 64) - pitchTerm;

        if (y < 0 || y > 81) {
            continue;
        }

        const int16_t px = (int16_t)cx + x;
        const int16_t py = (int16_t)cy + (y / (int)Sym::AH_SYMBOL_COUNT);
        if (px < 0 || px >= (int16_t)_cols || py < 0 || py >= (int16_t)_rows) {
            continue;
        }

        _chars[py][px] = (char)(Sym::AH_BAR9_0 + (uint8_t)(y % (int)Sym::AH_SYMBOL_COUNT));
        _attr[py][px] = 0;
    }
}

void OsdLite::drawHorizonSidebars()
{
    if (!visible(OSD_HORIZON_SIDEBARS)) {
        return;
    }

    const uint8_t cx = posX(OSD_HORIZON_SIDEBARS);
    const uint8_t cy = posY(OSD_HORIZON_SIDEBARS);
    // Betaflight AH_SIDEBAR_WIDTH_POS 7 / AH_SIDEBAR_HEIGHT_POS 3
    const uint8_t halfWidth = 7;
    const uint8_t halfHeight = 3;

    for (uint8_t dy = 0; dy <= halfHeight * 2; dy++) {
        const int16_t y = (int16_t)cy - (int16_t)halfHeight + (int16_t)dy;
        if (y < 0 || y >= (int16_t)_rows) {
            continue;
        }

        const int16_t left = (int16_t)cx - (int16_t)halfWidth;
        const int16_t right = (int16_t)cx + (int16_t)halfWidth;
        if (left >= 0 && left < (int16_t)_cols) {
            _chars[y][left] = (char)Sym::AH_DECORATION;
        }
        if (right >= 0 && right < (int16_t)_cols) {
            _chars[y][right] = (char)Sym::AH_DECORATION;
        }
    }

    const int16_t yLevel = (int16_t)cy;
    const int16_t leftLevel = (int16_t)cx - (int16_t)halfWidth + 1;
    const int16_t rightLevel = (int16_t)cx + (int16_t)halfWidth - 1;
    if (yLevel >= 0 && yLevel < (int16_t)_rows) {
        if (leftLevel >= 0 && leftLevel < (int16_t)_cols) {
            _chars[yLevel][leftLevel] = (char)Sym::AH_LEFT;
        }
        if (rightLevel >= 0 && rightLevel < (int16_t)_cols) {
            _chars[yLevel][rightLevel] = (char)Sym::AH_RIGHT;
        }
    }
}

// Betaflight uses the GPS course over ground once the craft actually moves, and
// falls back to the fused yaw otherwise. ESPFC has no magnetometer in state, so
// yaw is the only other source.
float OsdLite::headingDeg() const
{
    const float yaw = Utils::toDeg(_model.state.attitude.euler.z);
    float hdg = yaw;
    while (hdg < 0.0f) {
        hdg += 360.0f;
    }
    while (hdg >= 360.0f) {
        hdg -= 360.0f;
    }

    if (_model.state.gps.fix) {
        const float course = (float)_model.state.gps.velocity.raw.heading * 1e-5f;
        const float gs = (float)_model.state.gps.velocity.raw.groundSpeed * 0.001f; // m/s
        // heading is deg*1e5 and stays 0 when the module has no valid course
        if (gs > 3.0f && course > 0.01f && course < 360.0f) {
            hdg = course;
            while (hdg < 0.0f) {
                hdg += 360.0f;
            }
            while (hdg >= 360.0f) {
                hdg -= 360.0f;
            }
        }
    }

    return hdg;
}

void OsdLite::drawCompassBar()
{
    if (!visible(OSD_COMPASS_BAR)) {
        return;
    }

    const uint8_t y = posY(OSD_COMPASS_BAR);
    const uint8_t x0 = posX(OSD_COMPASS_BAR);
    if (y >= _rows) {
        return;
    }

    // Betaflight splits the circle into 16 sectors (22.5 deg) and shows a 9 char
    // window whose left edge is the current sector; letters sit every 4 sectors.
    int dir = (int)lrintf(headingDeg() / 22.5f) & 15;

    char bar[10];
    const char card[4] = {(char)Sym::HEADING_N, (char)Sym::HEADING_E, (char)Sym::HEADING_S, (char)Sym::HEADING_W};

    for (int p = 0; p < 9; p++) {
        const int sec = (dir + p) & 15;
        if ((sec & 3) == 0) {
            bar[p] = card[(sec >> 2) & 3];
        } else {
            bar[p] = (sec & 1) ? (char)Sym::HEADING_LINE : (char)Sym::HEADING_DIVIDED_LINE;
        }
    }
    bar[9] = '\0';

    putRaw(y, x0, bar, 0);
}

void OsdLite::drawHomeArrow()
{
    if (!visible(OSD_HOME_DIR)) {
        return;
    }
    if (!_model.state.gps.isHomeValid()) {
        return;
    }

    // Betaflight draws the bearing relative to the craft: directionToHome - yaw
    float deg = Utils::toDeg(_model.state.gps.directionToHome - _model.state.attitude.euler.z);
    while (deg < 0.0f) {
        deg += 360.0f;
    }
    while (deg >= 360.0f) {
        deg -= 360.0f;
    }

    if (_model.state.gps.distanceToHome <= 0.0f) {
        char home[2] = {(char)Sym::OVER_HOME, '\0'};
        putAt(OSD_HOME_DIR, home);
        return;
    }

    // 16 arrows, 22.5 degrees each; symbol 0 is the arrow pointing down (south).
    // Betaflight: dir = sector, index = (16 - dir + 8) % 16
    const uint8_t sector = (uint8_t)(((int)lrintf(deg / 22.5f)) & 15);
    const uint8_t idx = (uint8_t)((24u - sector) & 15u);

    char tmp[2];
    tmp[0] = (char)(Sym::ARROW_SOUTH + idx);
    tmp[1] = '\0';
    putAt(OSD_HOME_DIR, tmp);
}

void OsdLite::drawStickOverlay(OsdItem item)
{
    if (!visible(item)) {
        return;
    }

    const uint8_t cx = posX(item);
    const uint8_t cy = posY(item);

    // Betaflight background: vertical bar in the middle column, horizontal bar in the middle row
    for (uint8_t r = 0; r < STICK_ROWS; r++) {
        if (r == (STICK_ROWS - 1) / 2) {
            continue;
        }
        const uint16_t y = (uint16_t)cy + r;
        const uint16_t x = (uint16_t)cx + (STICK_COLS - 1) / 2;
        if (y < _rows && x < _cols) {
            _chars[y][x] = (char)Sym::STICK_VERTICAL;
            _attr[y][x] = 0;
        }
    }

    for (uint8_t c = 0; c < STICK_COLS; c++) {
        const uint16_t y = (uint16_t)cy + (STICK_ROWS - 1) / 2;
        const uint16_t x = (uint16_t)cx + c;
        if (y < _rows && x < _cols) {
            _chars[y][x] = (char)Sym::STICK_HORIZONTAL;
            _attr[y][x] = 0;
        }
    }

    // cursor: 3 sub rows per cell, so the vertical axis is 15 steps
    const uint8_t mode =
        (_model.config.osdOverlayMode >= 1 && _model.config.osdOverlayMode <= 4) ? _model.config.osdOverlayMode : 2;
    const bool left = (item == OSD_STICK_OVERLAY_LEFT);
    // mode 1: L=PITCH/YAW R=THR/ROLL, 2: L=THR/YAW R=PITCH/ROLL,
    // mode 3: L=PITCH/ROLL R=THR/YAW, 4: L=THR/ROLL R=PITCH/YAW
    const uint8_t vch = left ? ((mode == 1 || mode == 3) ? AXIS_PITCH : AXIS_THRUST)
                             : ((mode == 1 || mode == 3) ? AXIS_THRUST : AXIS_PITCH);
    // BF radioModes: L(YAW,R) for modes 1-2, L(ROLL,Y) for modes 3-4
    const uint8_t hch = (mode <= 2) ? (left ? AXIS_YAW : AXIS_ROLL) : (left ? AXIS_ROLL : AXIS_YAW);

    const uint8_t cursX = stickPosition(_model.state.input.ch[hch], STICK_COLS);
    const uint8_t spriteRows = STICK_ROWS * STICK_SPRITE_ROWS;
    const uint8_t cursY = (uint8_t)(spriteRows - 1 - stickPosition(_model.state.input.ch[vch], spriteRows));

    const uint16_t px = (uint16_t)cx + cursX;
    const uint16_t py = (uint16_t)cy + cursY / STICK_SPRITE_ROWS;
    if (py < _rows && px < _cols) {
        _chars[py][px] = (char)(Sym::STICK_SPRITE_HIGH + (cursY % STICK_SPRITE_ROWS));
        _attr[py][px] = 0;
    }
}

const char *OsdLite::unitAltSuffix() const
{
    return _model.config.osdUnits ? "m" : "ft";
}
const char *OsdLite::unitSpeedSuffix() const
{
    return _model.config.osdUnits ? "" : "";
}
const char *OsdLite::unitDistSuffix() const
{
    return _model.config.osdUnits ? "m" : "ft";
}

float OsdLite::unitAlt(float meters) const
{
    return _model.config.osdUnits ? meters : meters * 3.28084f;
}
float OsdLite::unitDist(float meters) const
{
    return _model.config.osdUnits ? meters : meters * 3.28084f;
}
float OsdLite::unitSpeed(float kmh) const
{
    return _model.config.osdUnits ? kmh : kmh * 0.621371f;
}
float OsdLite::unitTemp(float celsius) const
{
    return _model.config.osdUnits ? celsius : celsius * 1.8f + 32.0f;
}

uint8_t OsdLite::stickPosition(float value, uint8_t positions) const
{
    if (value < -1.0f) {
        value = -1.0f;
    }
    if (value > 1.0f) {
        value = 1.0f;
    }
    const float scaled = (value + 1.0f) * 0.5f * (float)positions;
    return (uint8_t)(scaled >= (float)positions ? positions - 1 : scaled);
}

float OsdLite::timerValue(uint8_t idx) const
{
    if (idx > 1) {
        return 0.0f;
    }

    const uint8_t src = (uint8_t)(_model.config.osdTimers[idx] & 0x0F);

    switch (src) {
    case 1: // TOTAL_ARMED: sums every flight since power on
    case 4: // LAUNCH_TIME: no launch detector, reuse the armed total
        return _armedElapsed;
    case 2: // LAST_ARMED: Betaflight reads the stats saved at the previous disarm
        return _lastFlight;
    case 3: // ON_OR_ARMED
        return _model.isModeActive(MODE_ARMED) ? _armedElapsed : _elapsed;
    case 0: // ON
    default:
        return _elapsed;
    }
}

uint32_t OsdLite::timerSeconds(uint8_t idx) const
{
    return (uint32_t)timerValue(idx);
}

// same shapes as Betaflight osdFormatTimer: 0 -> MM:SS, 1 -> MM:SS.hh, 2 -> MM:SS.t
void OsdLite::formatTimer(uint8_t idx, char *out, size_t n) const
{
    const uint16_t word = _model.config.osdTimers[idx];
    const uint8_t precision = (uint8_t)((word >> 4) & 0x0F);
    const float value = timerValue(idx);
    const uint32_t total = (uint32_t)value;
    const uint32_t minutes = total / 60u;
    const uint32_t seconds = total % 60u;

    if (precision == 1) {
        const uint32_t hundredths = ((uint32_t)(value * 100.0f)) % 100u;
        std::snprintf(out, n, "%c%02lu:%02lu.%02lu", (char)timerPrefix(idx), (unsigned long)minutes,
                      (unsigned long)seconds, (unsigned long)hundredths);
    } else if (precision == 2) {
        const uint32_t tenths = ((uint32_t)(value * 10.0f)) % 10u;
        std::snprintf(out, n, "%c%02lu:%02lu.%01lu", (char)timerPrefix(idx), (unsigned long)minutes,
                      (unsigned long)seconds, (unsigned long)tenths);
    } else {
        std::snprintf(out, n, "%c%02lu:%02lu", (char)timerPrefix(idx), (unsigned long)minutes, (unsigned long)seconds);
    }
}

uint8_t OsdLite::timerPrefix(uint8_t idx) const
{
    if (idx > 1) {
        return Sym::ON_M;
    }

    const uint8_t src = (uint8_t)(_model.config.osdTimers[idx] & 0x0F);
    switch (src) {
    case 1: // TOTAL_ARMED
    case 2: // LAST_ARMED
        return Sym::FLY_M;
    case 3: // ON_OR_ARMED
        return _model.isModeActive(MODE_ARMED) ? Sym::FLY_M : Sym::ON_M;
    case 4: // LAUNCH_TIME
        return (uint8_t)'L';
    default:
        return Sym::ON_M;
    }
}

bool OsdLite::timerBlink(uint8_t idx) const
{
    if (idx > 1) {
        return false;
    }

    const uint16_t word = _model.config.osdTimers[idx];
    const uint8_t alarmMin = (uint8_t)((word >> 8) & 0xFF);
    if (alarmMin == 0) {
        return false;
    }

    return timerSeconds(idx) >= (uint32_t)alarmMin * 60u;
}

uint8_t OsdLite::warning() const
{
    // bit positions are Betaflight osd_warnings_e: 0 arming, 2 battery warning,
    // 8 failsafe, 12 rssi; a warning switched off in the configurator stays silent
    const uint32_t mask = _model.config.osdWarnings;
    // order follows Betaflight osd_warnings.c: arming disabled first, then fail safe,
    // RSSI and finally the pack. While disarmed the reasons matter more than the rest.
    if (!_model.isModeActive(MODE_ARMED) && _model.state.mode.armingDisabledFlags && (mask & (1u << 0))) {
        return WARN_ARM_BLOCK;
    }
    if (_model.state.input.rxFailSafe && (mask & (1u << 8))) {
        return WARN_FAILSAFE;
    }
    if (_model.state.input.rxLoss && (mask & (1u << 12))) {
        return WARN_RXLOSS;
    }
    if (_model.state.battery.warn(_model.config.vbat.cellWarning) && (mask & (1u << 2))) {
        return WARN_BAT_LOW;
    }
    return WARN_NONE;
}

const char *OsdLite::warningText(uint8_t warn) const
{
    // wording follows Betaflight osd_warnings.c so the goggles show the same text
    switch (warn) {
    case WARN_RXLOSS:
        return "RSSI LOW";
    case WARN_FAILSAFE:
        return "FAIL SAFE";
    case WARN_BAT_LOW:
        return "LOW BATTERY";
    case WARN_ARM_BLOCK:
        return armBlockReason();
    default:
        return nullptr;
    }
}

// Betaflight prints the name of the first arming disable flag instead of a generic
// "cannot arm"; the bit order here is the same as ArmingDisabledFlags
const char *OsdLite::armBlockReason() const
{
    static const char *const names[] = {
        "NOGYRO",      "FAILSAFE",    "RXLOSS",     "NOT_DISARMED", "BOXFAILSAFE", "RUNAWAY",     "CRASH",
        "THROTTLE",    "ANGLE",       "BOOTGRACE",  "NOPREARM",     "LOAD",        "CALIB",       "CLI",
        "CMS",         "BST",         "MSP",        "PARALYZE",     "GPS",         "RESCUE_SW",   "DSHOT_TELEM",
        "REBOOT_REQD", "DSHOT_BBANG", "NO_ACC_CAL", "MOTOR_PROTO",  "FLIP_SWITCH", "ALT_HOLD_SW", "POS_HOLD_SW"};

    const uint32_t flags = _model.state.mode.armingDisabledFlags;
    for (uint8_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (flags & (1u << i)) {
            return names[i];
        }
    }
    return "CANNOT ARM";
}

void OsdLite::render()
{
    _warnCache = warning();
    // Betaflight OSD_BLINK_FREQUENCY_HZ = 2 -> 250 ms on / 250 ms off
    _blinkOn = ((millis() % 500u) < 250u);
    // canvas may be changed at runtime through MSP_SET_OSD_CONFIG (video system switch)
    uint8_t cols = (uint8_t)_model.config.canvasCols;
    uint8_t rows = (uint8_t)_model.config.canvasRows;
    if (cols > MAX_COLS) {
        cols = MAX_COLS;
    }
    if (rows > MAX_ROWS) {
        rows = MAX_ROWS;
    }

    // a VTX may re-announce its canvas at any time: wipe the screen and resend
    // everything, otherwise the area outside the new grid keeps stale glyphs
    if (cols != _lastCols || rows != _lastRows) {
        if (_lastCols != 0) {
            send(DP_CLEAR, nullptr, 0);
            std::memset(_sentChars, ' ', sizeof(_sentChars));
            std::memset(_sentAttr, 0xFF, sizeof(_sentAttr));
        }
        _lastCols = cols;
        _lastRows = rows;
    }
    // a bogus 0 from the configurator must not blank the whole screen
    if (cols < 8 || rows < 8) {
        cols = _cols;
        rows = _rows;
    }
    if (cols != _cols || rows != _rows) {
        const bool alreadyCleared = (cols == _lastCols && rows == _lastRows);
        _cols = cols;
        _rows = rows;
        if (!alreadyCleared) {
            send(DP_CLEAR, nullptr, 0);
            std::memset(_sentChars, ' ', sizeof(_sentChars));
            std::memset(_sentAttr, 0xFF, sizeof(_sentAttr));
        }
    }

    for (uint8_t r = 0; r < _rows; r++) {
        std::memset(_chars[r], ' ', _cols);
        std::memset(_attr[r], 0, _cols);
    }

    drawArtificialHorizon();
    drawHorizonSidebars();
    drawCompassBar();
    drawHomeArrow();
    drawStickOverlay(OSD_STICK_OVERLAY_LEFT);
    drawStickOverlay(OSD_STICK_OVERLAY_RIGHT);

    if (visible(OSD_CROSSHAIRS)) {
        // Betaflight draws the crosshair as two stacked half-height sprites: 0x72 on
        // the element row and 0x73 on the row below. Sending only the upper half (what
        // every build before this one did) leaves a half cross on screen.
        const uint8_t cx = posX(OSD_CROSSHAIRS);
        const uint8_t cy = posY(OSD_CROSSHAIRS);
        const uint8_t attr = attrOf(OSD_CROSSHAIRS);
        char up[2] = {(char)Sym::CROSSHAIRS_UPPER, '\0'};
        char lo[2] = {(char)Sym::CROSSHAIRS_LOWER, '\0'};
        putRaw(cy, cx, up, attr);
        putRaw((uint8_t)(cy + 1), cx, lo, attr);
    }

    {
        const char *name = _model.config.modelName;
        putAt(OSD_CRAFT_NAME, (name && name[0]) ? name : "ESPFC AIO");

        // ESPFC only has ANGLE and AIRMODE; BF also has HORIZ, which does not exist here
        const char *flymode =
            _model.isModeActive(MODE_ANGLE) ? "ANGLE" : (_model.isModeActive(MODE_AIRMODE) ? "AIR" : "ACRO");
        putAt(OSD_FLYMODE, flymode);

        char prof[8];
        std::snprintf(prof, sizeof(prof), "P%u", (unsigned)(_model.config.osdProfile + 1));
        putAt(OSD_PROFILE_NAME, prof);
        putAt(OSD_PID_PROFILE_NAME, prof);
        putAt(OSD_RATE_PROFILE_NAME, prof);
        putAt(OSD_PIDRATE_PROFILE, prof);
    }

    if (!_model.isModeActive(MODE_ARMED)) {
        putAt(OSD_DISARMED, "DISARMED");
    }

    if (_model.state.battery.voltage > 0.5f) {
        const uint8_t vDec = _model.state.battery.voltage >= 10.0f ? 1 : 2;
        putAtUnit(OSD_MAIN_BATT_VOLTAGE, _model.state.battery.voltage, vDec, 5, Sym::VOLT);
        putAtUnit(OSD_AVG_CELL_VOLTAGE, _model.state.battery.cellVoltage, 2, 4, Sym::VOLT);

        char tmp[16];
        std::snprintf(tmp, sizeof(tmp), "%3d%%", (int)_model.state.battery.percentage);
        putAt(OSD_MAIN_BATT_USAGE, tmp);
    }

    putAtUnit(OSD_CURRENT_DRAW, _model.state.battery.current, 2, 5, Sym::AMP);
    putAtUnit(OSD_MAH_DRAWN, _mah, 0, 4, Sym::MAH);

    {
        const float thr = (_model.state.input.ch[AXIS_THRUST] + 1.0f) * 50.0f; // -1..1 -> 0..100 %
        putAtInt(OSD_THROTTLE_POS, (int32_t)(thr + 0.5f), 3);
    }

    {
        // CRSF link statistics. RSSI is shown as a percentage: the uplink LQ when the
        // receiver reports one, otherwise the dBm value mapped onto 0..100.
        const auto &in = _model.state.input;
        int pct = 0;
        if (in.linkQuality > 0) {
            pct = in.linkQuality > 100 ? 100 : in.linkQuality;
        } else if (in.rssiDbm != 0) {
            pct = 2 * ((int)in.rssiDbm + 100);
            pct = pct < 0 ? 0 : (pct > 100 ? 100 : pct);
        }

        char tmp[16];
        std::snprintf(tmp, sizeof(tmp), "%3d", pct);
        putAt(OSD_RSSI_VALUE, tmp);

        std::snprintf(tmp, sizeof(tmp), "%3d", in.linkQuality > 100 ? 100 : (int)in.linkQuality);
        putAt(OSD_LINK_QUALITY, tmp);

        if (in.rssiDbm != 0) {
            std::snprintf(tmp, sizeof(tmp), "%ddB", (int)in.rssiDbm);
            putAt(OSD_RSSI_DBM_VALUE, tmp);
        }

        std::snprintf(tmp, sizeof(tmp), "SNR %d", (int)in.snr);
        putAt(OSD_RSNR_VALUE, tmp);
    }

    {
        // power, energy and efficiency, all derived from the battery telemetry we already track
        const float v = _model.state.battery.voltage;
        const float a = _model.state.battery.current;
        char tmp[16];
        if (v > 0.5f) {
            std::snprintf(tmp, sizeof(tmp), "%5.1fW", (double)(v * a));
            putAt(OSD_POWER, tmp);

            const float wh = _mah * v / 1000.0f;
            std::snprintf(tmp, sizeof(tmp), "%5.2fWh", (double)wh);
            putAt(OSD_WATT_HOURS_DRAWN, tmp);
        }
        if (_dist > 50.0f && _mah > 0.5f) {
            std::snprintf(tmp, sizeof(tmp), "%3d", (int)(_mah / (_dist / 1000.0f)));
            putAt(OSD_EFFICIENCY, tmp);
        }
    }

    {
        // VTX band letter + channel, same letters Betaflight uses (A B E F R)
        static const char bands[7] = {'A', 'B', 'E', 'F', 'R', 'A', 'A'};
        const uint8_t band = (_model.config.vtx.band >= 1 && _model.config.vtx.band <= 5) ? _model.config.vtx.band : 1;
        char tmp[12];
        std::snprintf(tmp, sizeof(tmp), "%c%d", bands[band - 1], (int)(_model.config.vtx.channel + 1));
        putAt(OSD_VTX_CHANNEL, tmp);
    }

    {
        char tmp[16];
        std::snprintf(tmp, sizeof(tmp), "%d", (int)_model.state.debug[0]);
        putAt(OSD_DEBUG, tmp);

        std::snprintf(tmp, sizeof(tmp), "%d", (int)_model.state.debug[1]);
        putAt(OSD_DEBUG2, tmp);

        const char *pilot = _model.config.modelName;
        if (pilot && pilot[0]) {
            putAt(OSD_PILOT_NAME, pilot);
        }

        const float g = sqrtf(_model.state.accel.world.x * _model.state.accel.world.x +
                              _model.state.accel.world.y * _model.state.accel.world.y +
                              _model.state.accel.world.z * _model.state.accel.world.z);
        std::snprintf(tmp, sizeof(tmp), "%.1fG", (double)g);
        putAt(OSD_G_FORCE, tmp);
    }

    if (visible(OSD_UP_DOWN_REFERENCE)) {
        char up[2] = {(char)Sym::ARROW_SMALL_UP, 0};
        char dn[2] = {(char)Sym::ARROW_SMALL_DOWN, 0};
        putRaw(posY(OSD_UP_DOWN_REFERENCE), posX(OSD_UP_DOWN_REFERENCE), up, 0);
        putRaw(posY(OSD_UP_DOWN_REFERENCE) + 1, posX(OSD_UP_DOWN_REFERENCE), dn, 0);
    }

    if (visible(OSD_CAMERA_FRAME)) {
        // simple rectangle frame, width/height from MSP_SET_OSD_CONFIG camera frame fields
        uint8_t fw = _model.config.osdCameraFrameWidth;
        uint8_t fh = _model.config.osdCameraFrameHeight;
        if (fw < 10) {
            fw = _cols > 2 ? _cols - 2 : _cols;
        }
        if (fh < 6) {
            fh = _rows > 2 ? _rows - 2 : _rows;
        }
        for (uint8_t x = 0; x < fw && x < _cols; x++) {
            putRaw(0, x, "-", 0);
            if (fh >= 2 && (uint8_t)(fh - 1) < _rows) {
                putRaw(fh - 1, x, "-", 0);
            }
        }
        for (uint8_t y = 0; y < fh && y < _rows; y++) {
            putRaw(y, 0, "|", 0);
            if (fw >= 2 && (uint8_t)(fw - 1) < _cols) {
                putRaw(y, fw - 1, "|", 0);
            }
        }
    }

    {
        char tmp[20];
        formatTimer(0, tmp, sizeof(tmp));
        putAt(OSD_ITEM_TIMER_1, tmp);
        formatTimer(1, tmp, sizeof(tmp));
        putAt(OSD_ITEM_TIMER_2, tmp);
    }

    {
        char tmp[16];
        const float roll = Utils::toDeg(_model.state.attitude.euler.x);
        std::snprintf(tmp, sizeof(tmp), "%c%+.1f", (char)Sym::ROLL, (double)roll);
        putAt(OSD_ROLL_ANGLE, tmp);

        const float pitch = Utils::toDeg(_model.state.attitude.euler.y);
        std::snprintf(tmp, sizeof(tmp), "%c%+.1f", (char)Sym::PITCH, (double)pitch);
        putAt(OSD_PITCH_ANGLE, tmp);
    }
    if (_model.state.baro.present) {
        char tmp[16];
        std::snprintf(tmp, sizeof(tmp), "%c%.1f%s", (char)Sym::ALTITUDE, (double)unitAlt(_model.state.altitude.height),
                      unitAltSuffix());
        putAt(OSD_ALTITUDE, tmp);
    }

    {
        if (_model.state.baro.present) {
            // Betaflight: small up/down arrow plus the absolute value and a unit per second
            const float vs = unitAlt(_model.state.altitude.vario);
            char tmp[16];
            std::snprintf(tmp, sizeof(tmp), "%c%.1f%s/s",
                          (char)(vs < 0.0f ? Sym::ARROW_SMALL_DOWN : Sym::ARROW_SMALL_UP), (double)fabsf(vs),
                          unitAltSuffix());
            putAt(OSD_NUMERICAL_VARIO, tmp);
        }

        // Betaflight prints the heading zero padded ("%c%03d"), not space padded
        {
            char tmp[8];
            std::snprintf(tmp, sizeof(tmp), "%03ld", (long)headingDeg());
            putAt(OSD_NUMERICAL_HEADING, tmp);
        }
    }

    putAtInt(OSD_GPS_SATS, _model.state.gps.numSats, 2);

    if (_model.state.gps.fix) {
        putAtUnit(OSD_GPS_LAT, (float)_model.state.gps.location.raw.lat / 10000000.0f, 7, 10, Sym::LAT);
        putAtUnit(OSD_GPS_LON, (float)_model.state.gps.location.raw.lon / 10000000.0f, 7, 11, Sym::LON);

        const float vx = (float)_model.state.gps.velocity.raw.north;
        const float vy = (float)_model.state.gps.velocity.raw.east;
        // velocity.raw is mm/s (see GpsSpeed comment), OSD shows km/h
        const float kmh = (float)sqrtf(vx * vx + vy * vy) * 0.0036f;
        putAtUnit(OSD_GPS_SPEED, unitSpeed(kmh), 0, 3, Sym::SPEED);
        putAtUnitStr(OSD_HOME_DIST, unitDist(_model.state.gps.distanceToHome), 0, 4, Sym::TOTAL_DISTANCE,
                     unitDistSuffix());
        putAtUnitStr(OSD_FLIGHT_DIST, unitDist(_dist), 0, 4, Sym::TOTAL_DISTANCE, unitDistSuffix());
    }

    if (_model.state.baro.present) {
        // Betaflight reads the MCU's own sensor here; ESPFC has no core temperature
        // channel, so label it with a plain 'B' to make clear this is the baro die
        putAtUnit(OSD_CORE_TEMPERATURE, unitTemp(_model.state.baro.temperature), 1, 4, (uint8_t)'B');
    }

    const uint8_t warn = warning();
    const char *wt = warningText(warn);
    if (wt) {
        putAt(OSD_WARNINGS, wt);
    }
}

void OsdLite::forceFullRedraw(bool clear)
{
    std::memset(_sentChars, 0xFF, sizeof(_sentChars));
    std::memset(_sentAttr, 0xFF, sizeof(_sentAttr));
    _pendingFrames = 0;
    _lastFullDraw = micros();
    if (clear) {
        send(DP_CLEAR, nullptr, 0);
    }
}

bool OsdLite::flushDiff()
{
    bool complete = true;
    // only changed cells are transmitted; runs are split on attribute changes.
    // The per-frame cap bounds how long the serial pass can run: 1024 B at 115200 is
    // ~89 ms of line time, and the frame period is 83 ms at 12 Hz, so the uart is
    // kept busy without ever starving the control loop of a whole frame.
    uint16_t budget = FRAME_BYTE_BUDGET;

    for (uint8_t r = 0; r < _rows && budget > 0; r++) {
        uint8_t c = 0;
        while (c < _cols) {
            const bool changed = (_chars[r][c] != _sentChars[r][c]) || (_attr[r][c] != _sentAttr[r][c]);
            if (!changed) {
                c++;
                continue;
            }

            const uint8_t attr = _attr[r][c];
            const uint8_t start = c;
            uint8_t span = 0;

            while (c < _cols && span < WRITE_MAX_CHARS) {
                const bool need = (_chars[r][c] != _sentChars[r][c]) || (_attr[r][c] != _sentAttr[r][c]);
                if (!need || _attr[r][c] != attr) {
                    break;
                }
                span++;
                c++;
            }

            if (span == 0) {
                c = (uint8_t)(start + 1);
                continue;
            }

            uint8_t payload[4 + WRITE_MAX_CHARS];
            payload[0] = DP_WRITE;
            payload[1] = r;
            payload[2] = start;
            payload[3] = attr;

            // reserve the whole frame first: writing() blocks when the fifo is full and
            // marking cells as sent before the bytes actually go out would leave
            // permanent holes on screen (nothing would re-send them)
            const uint16_t frameBytes = (uint16_t)(7 + 3 + span);
            if (_serial->availableForWrite() < (int)frameBytes || budget < frameBytes) {
                complete = false;
                break;
            }
            budget = (uint16_t)(budget - frameBytes);

            for (uint8_t i = 0; i < span; i++) {
                payload[4 + i] = (uint8_t)_chars[r][start + i];
            }

            send(payload[0], payload + 1, (uint8_t)(3 + span));
            _deviceReady = true;

            for (uint8_t i = 0; i < span; i++) {
                _sentChars[r][start + i] = _chars[r][start + i];
                _sentAttr[r][start + i] = attr;
            }
        }
    }

    // budget can run out exactly on a cell boundary, in which case the loop above
    // exits without the budget check firing; verify nothing is left dirty
    if (complete) {
        for (uint8_t r = 0; r < _rows && complete; r++) {
            for (uint8_t c = 0; c < _cols; c++) {
                if (_chars[r][c] != _sentChars[r][c] || _attr[r][c] != _sentAttr[r][c]) {
                    complete = false;
                    break;
                }
            }
        }
    }

    return complete;
}

} // namespace Espfc::Connect
