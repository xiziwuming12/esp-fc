#include "OsdLite.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace Espfc::Connect {

namespace {
enum Warn : uint8_t
{
  WARN_NONE = 0,
  WARN_RXLOSS,
  WARN_FAILSAFE,
  WARN_BAT_LOW,
  WARN_ARM_BLOCK,
};
}

OsdLite::OsdLite(Model& model): _model(model), _serial(nullptr), _ticks(0)
{
  std::memset(_chars, ' ', sizeof(_chars));
  std::memset(_sent, ' ', sizeof(_sent));
}

int OsdLite::begin(Stream::ReadWritable* serial)
{
  _serial = serial;
  if (!_serial) return 0;

  _drawTimer.setRate(8);
  _hbTimer.setRate(2);

  std::memset(_chars, ' ', sizeof(_chars));
  std::memset(_sent, ' ', sizeof(_sent));

  send(DP_CLEAR, nullptr, 0);
  send(DP_HEARTBEAT, nullptr, 0);
  send(DP_DRAW, nullptr, 0);

  return 1;
}

int OsdLite::update()
{
  if (!_serial) return 0;

  if (_hbTimer.check()) send(DP_HEARTBEAT, nullptr, 0);

  if (_drawTimer.check())
  {
    _ticks++;
    render();
    flushDiff();
    send(DP_DRAW, nullptr, 0);
  }

  return 1;
}

uint16_t OsdLite::pos(OsdItem item) const
{
  return _model.config.osdPositions[item];
}

uint8_t OsdLite::warning() const
{
  if (_model.state.input.rxFailSafe) return WARN_FAILSAFE;
  if (_model.state.input.rxLoss) return WARN_RXLOSS;
  if (_model.state.battery.warn(_model.config.vbat.cellWarning)) return WARN_BAT_LOW;
  if (!_model.isModeActive(MODE_ARMED) && _model.state.mode.armingDisabledFlags) return WARN_ARM_BLOCK;
  return WARN_NONE;
}

const char* OsdLite::warningText(uint8_t warn) const
{
  switch (warn)
  {
    case WARN_RXLOSS: return "RX LOSS";
    case WARN_FAILSAFE: return "FAILSAFE";
    case WARN_BAT_LOW: return "BAT LOW";
    case WARN_ARM_BLOCK: return "CANNOT ARM";
    default: return nullptr;
  }
}

// MSP v1 frame: '$' 'M' '<' size cmd payload... xor
void OsdLite::send(uint8_t subcmd, const uint8_t* data, uint8_t len)
{
  if (!_serial) return;

  uint8_t buf[48];
  uint8_t size = (uint8_t)(1 + len);
  uint8_t sum = size ^ CMD_DISPLAYPORT;

  buf[0] = '$';
  buf[1] = 'M';
  buf[2] = '<';
  buf[3] = size;
  buf[4] = CMD_DISPLAYPORT;
  buf[5] = subcmd;
  sum ^= subcmd;

  for (uint8_t i = 0; i < len && (6 + i) < (uint8_t)sizeof(buf); i++)
  {
    buf[6 + i] = data[i];
    sum ^= data[i];
  }

  buf[6 + len] = sum;
  _serial->write(buf, (size_t)(7 + len));
}

void OsdLite::putAt(OsdItem item, const char* text)
{
  if (!text) return;
  const uint16_t p = pos(item);
  if (!osdPosVisible(p)) return;

  uint8_t x = osdPosX(p);
  uint8_t y = osdPosY(p);
  if (y >= ROWS) return;

  while (*text && x < COLS)
  {
    _chars[y][x++] = *text++;
  }
}

void OsdLite::putAtRight(OsdItem item, const char* text)
{
  if (!text) return;
  const uint16_t p = pos(item);
  if (!osdPosVisible(p)) return;

  int16_t x = (int16_t)osdPosX(p) - (int16_t)std::strlen(text) + 1;
  if (x < 0) x = 0;
  uint8_t y = osdPosY(p);
  if (y >= ROWS) return;

  while (*text && x < COLS)
  {
    _chars[y][x++] = *text++;
  }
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
  if (decimals)
  {
    std::snprintf(tmp, sizeof(tmp), "%*.*f", (int)width, (int)decimals, (double)value);
  }
  else
  {
    std::snprintf(tmp, sizeof(tmp), "%*ld", (int)width, (long)value);
  }
  putAtRight(item, tmp);
}

void OsdLite::render()
{
  std::memset(_chars, ' ', sizeof(_chars));

  // crosshairs
  {
    const uint16_t p = pos(OSD_CROSSHAIRS);
    if (osdPosVisible(p))
    {
      putAt(OSD_CROSSHAIRS, "+");
    }
  }

  // craft name
  {
    const char* name = _model.config.modelName;
    putAt(OSD_CRAFT_NAME, (name && name[0]) ? name : "ESPF");
  }

  // disarmed banner
  if (!_model.isModeActive(MODE_ARMED))
  {
    putAt(OSD_DISARMED, "DISARMED");
  }

  // battery
  if (_model.state.battery.voltage > 0.5f)
  {
    char tmp[16];
    std::snprintf(tmp, sizeof(tmp), "%.1fV", (double)_model.state.battery.voltage);
    putAt(OSD_MAIN_BATT_VOLTAGE, tmp);
  }

  {
    char tmp[16];
    std::snprintf(tmp, sizeof(tmp), "%.2fV", (double)_model.state.battery.cellVoltage);
    putAt(OSD_AVG_CELL_VOLTAGE, tmp);
  }

  {
    char tmp[16];
    std::snprintf(tmp, sizeof(tmp), "%.1fA", (double)_model.state.battery.current);
    putAt(OSD_CURRENT_DRAW, tmp);
  }

  // throttle position
  putAtInt(OSD_THROTTLE_POS, (int32_t)(_model.state.input.ch[AXIS_THRUST] * 100.0f), 3);

  // timers
  {
    const uint32_t sec = _ticks / 8;
    char tmp[16];
    std::snprintf(tmp, sizeof(tmp), "%02lu:%02lu", (unsigned long)(sec / 60), (unsigned long)(sec % 60));
    putAt(OSD_ITEM_TIMER_1, tmp);
  }

  // attitude angles
  putAtFloat(OSD_ROLL_ANGLE, _model.state.attitude.euler.x, 1, 6);
  putAtFloat(OSD_PITCH_ANGLE, _model.state.attitude.euler.y, 1, 6);

  // altitude / vario
  putAtFloat(OSD_ALTITUDE, _model.state.altitude.height, 0, 5);

  // gps
  putAtInt(OSD_GPS_SATS, _model.state.gps.numSats, 2);

  if (_model.state.gps.fix)
  {
    putAtFloat(OSD_GPS_LAT, (float)_model.state.gps.location.raw.lat / 10000000.0f, 6, 10);
    putAtFloat(OSD_GPS_LON, (float)_model.state.gps.location.raw.lon / 10000000.0f, 6, 11);

    float vx = (float)_model.state.gps.velocity.raw.north;
    float vy = (float)_model.state.gps.velocity.raw.east;
    putAtFloat(OSD_GPS_SPEED, (float)sqrtf(vx * vx + vy * vy) / 1000.0f, 1, 5);
    putAtFloat(OSD_HOME_DIST, _model.state.gps.distanceToHome, 0, 5);
  }

  // warnings banner
  const uint8_t warn = warning();
  const char* wt = warningText(warn);
  if (wt) putAt(OSD_WARNINGS, wt);
}

void OsdLite::flushDiff()
{
  const uint8_t warn = warning();
  const uint16_t warnPos = pos(OSD_WARNINGS);
  const uint8_t warnRow = osdPosVisible(warnPos) ? osdPosY(warnPos) : 0xFF;

  for (uint8_t r = 0; r < ROWS; r++)
  {
    uint8_t first = 0xFF;
    uint8_t last = 0;

    for (uint8_t c = 0; c < COLS; c++)
    {
      if (_chars[r][c] != _sent[r][c])
      {
        if (first == 0xFF) first = c;
        last = c;
      }
    }

    if (first == 0xFF) continue;

    uint8_t span = (uint8_t)(last - first + 1);
    uint8_t payload[4 + COLS];
    payload[0] = DP_WRITE;
    payload[1] = r;
    payload[2] = first;
    payload[3] = (uint8_t)((warn != WARN_NONE && r == warnRow) ? ATTR_BLINK : 0);

    for (uint8_t i = 0; i < span; i++)
    {
      payload[4 + i] = (uint8_t)_chars[r][first + i];
      _sent[r][first + i] = _chars[r][first + i];
    }

    send(payload[0], payload + 1, (uint8_t)(3 + span));
  }
}

} // namespace Espfc::Connect
