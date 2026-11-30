#include "OsdLite.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace Espfc::Connect {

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

  if (_hbTimer.check())
  {
    send(DP_HEARTBEAT, nullptr, 0);
  }

  if (_drawTimer.check())
  {
    _ticks++;
    render();
    flushDiff();
    send(DP_DRAW, nullptr, 0);
  }

  return 1;
}

bool OsdLite::enabled(uint16_t bit) const
{
  return (_model.config.osdElements & (int32_t)bit) != 0;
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

void OsdLite::put(uint8_t row, uint8_t col, const char* text)
{
  if (row >= ROWS || !text) return;
  while (*text && col < COLS)
  {
    _chars[row][col++] = *text++;
  }
}

void OsdLite::putRight(uint8_t row, uint8_t rightCol, const char* text)
{
  if (row >= ROWS || !text) return;
  int16_t len = (int16_t)std::strlen(text);
  int16_t col = (int16_t)rightCol - len + 1;
  if (col < 0) col = 0;
  while (*text && col < COLS)
  {
    _chars[row][col++] = *text++;
  }
}

void OsdLite::putInt(uint8_t row, uint8_t col, int32_t value, uint8_t width)
{
  char tmp[16];
  std::snprintf(tmp, sizeof(tmp), "%*ld", (int)width, (long)value);
  put(row, col, tmp);
}

void OsdLite::putFloat(uint8_t row, uint8_t col, float value, uint8_t decimals, uint8_t width)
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
  put(row, col, tmp);
}

void OsdLite::render()
{
  std::memset(_chars, ' ', sizeof(_chars));

  // left column block: battery / throttle / attitude / altitude / gps / loop
  if (enabled(EL_NAME) || enabled(EL_ARM))
  {
    const char* name = _model.config.modelName;
    put(0, 0, name && name[0] ? name : "ESPF");
    if (enabled(EL_ARM))
    {
      putRight(0, COLS - 1, _model.isModeActive(MODE_ARMED) ? "ARMED" : "DISARM");
    }
  }

  if (enabled(EL_VOLTAGE) && _model.state.battery.voltage > 0.5f)
  {
    putFloat(1, 0, _model.state.battery.voltage, 1, 5);
    put(1, 5, "V");
  }

  if (enabled(EL_CURRENT))
  {
    putFloat(1, 7, _model.state.battery.current, 1, 5);
    put(1, 12, "A");
  }

  if (enabled(EL_PERCENT))
  {
    putInt(1, 15, (int32_t)_model.state.battery.percentage, 3);
    put(1, 18, "%");
  }

  if (enabled(EL_CELL))
  {
    putFloat(1, 21, _model.state.battery.cellVoltage, 2, 4);
    put(1, 25, "VC");
  }

  if (enabled(EL_THROTTLE))
  {
    putInt(2, 0, (int32_t)(_model.state.input.ch[AXIS_THRUST] * 100.0f), 3);
    put(2, 3, "%");
  }

  if (enabled(EL_TIMER))
  {
    put(3, 0, "T");
    putInt(3, 2, (int32_t)(_ticks / 8), 5);
  }

  if (enabled(EL_ATTITUDE))
  {
    put(4, 0, "R");
    putFloat(4, 1, _model.state.attitude.euler.x, 1, 6);
    put(4, 8, "P");
    putFloat(4, 9, _model.state.attitude.euler.y, 1, 6);
    put(4, 16, "Y");
    putFloat(4, 17, _model.state.attitude.euler.z, 0, 5);
  }

  if (enabled(EL_ALT))
  {
    put(5, 0, "ALT");
    putFloat(5, 4, _model.state.altitude.height, 0, 5);
    put(5, 10, "M");
  }

  if (enabled(EL_SPEED) && _model.state.gps.fix)
  {
    float vx = (float)_model.state.gps.velocity.raw.north;
    float vy = (float)_model.state.gps.velocity.raw.east;
    float spd = (float)sqrtf(vx * vx + vy * vy) / 100.0f; // mm/s -> cm/s ~ m/s*100
    put(5, 13, "SPD");
    putFloat(5, 17, spd, 0, 4);
  }

  if (enabled(EL_GPS))
  {
    put(6, 0, "SAT");
    putInt(6, 4, _model.state.gps.numSats, 2);
    if (_model.state.gps.fix)
    {
      put(6, 7, "3D");
      putFloat(6, 10, _model.state.gps.distanceToHome, 0, 5);
      put(6, 16, "M");
    }
    else
    {
      put(6, 7, "NO FIX");
    }
  }

  if (enabled(EL_POSITION) && _model.state.gps.fix)
  {
    putFloat(7, 0, (float)_model.state.gps.location.raw.lat / 10000000.0f, 6, 10);
    putFloat(7, 12, (float)_model.state.gps.location.raw.lon / 10000000.0f, 6, 11);
  }

  if (enabled(EL_LOOP))
  {
    put(8, 0, "LOOP");
    putInt(8, 5, _model.state.loopRate, 5);
    put(8, 10, "HZ");
  }

  // warnings: single centred banner, BF style (blink attribute on the write frame)
  const uint8_t warn = warning();
  const char* wt = warningText(warn);
  if (enabled(EL_WARN) && wt)
  {
    uint8_t len = (uint8_t)std::strlen(wt);
    uint8_t col = (uint8_t)((COLS - len) / 2);
    put(ROWS / 2, col, wt);
  }

  if (enabled(EL_SIGN))
  {
    putRight(ROWS - 1, COLS - 1, "ESPF-S3 V1.3");
  }
}

void OsdLite::flushDiff()
{
  const uint8_t warn = enabled(EL_WARN) ? warning() : WARN_NONE;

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
    // blink the warning banner row, normal attribute everywhere else
    payload[3] = (uint8_t)((warn != WARN_NONE && r == (uint8_t)(ROWS / 2)) ? ATTR_BLINK : 0);

    for (uint8_t i = 0; i < span; i++)
    {
      payload[4 + i] = (uint8_t)_chars[r][first + i];
      _sent[r][first + i] = _chars[r][first + i];
    }

    send(payload[0], payload + 1, (uint8_t)(3 + span));
  }
}

} // namespace Espfc::Connect
