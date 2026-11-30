#include "OsdLite.hpp"

#include <cstdio>
#include <cstring>

namespace Espfc::Connect {

OsdLite::OsdLite(Model& model): _model(model), _serial(nullptr)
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
  if (row >= ROWS) return;
  while (*text && col < COLS)
  {
    _chars[row][col++] = *text++;
  }
}

void OsdLite::putRight(uint8_t row, uint8_t rightCol, const char* text)
{
  if (row >= ROWS) return;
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

  if (enabled(EL_NAME))
  {
    put(0, 0, "ESPF");
  }

  if (enabled(EL_ARM))
  {
    putRight(0, COLS - 1, _model.isModeActive(MODE_ARMED) ? "ARMED" : "DISARM");
  }

  if (enabled(EL_VOLTAGE))
  {
    const float vbat = _model.state.battery.voltage;
    if (vbat > 0.5f)
    {
      putFloat(1, 0, vbat, 1, 5);
      put(1, 5, "V");
    }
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
    const int8_t cells = _model.state.battery.cells > 0 ? _model.state.battery.cells : 1;
    putFloat(1, 21, _model.state.battery.cellVoltage, 2, 4);
    put(1, 25, "VC");
  }

  if (enabled(EL_THROTTLE))
  {
    putInt(2, 0, (int32_t)(_model.state.input.ch[AXIS_THRUST] * 100.0f), 3);
    put(2, 3, "%");
  }

  if (_model.state.input.rxLoss)
  {
    putRight(2, COLS - 1, "RXLOSS");
  }

  if (enabled(EL_ATTITUDE))
  {
    put(3, 0, "R");
    putFloat(3, 1, _model.state.attitude.euler.x, 1, 6);
    put(3, 8, "P");
    putFloat(3, 9, _model.state.attitude.euler.y, 1, 6);
    put(3, 16, "Y");
    putFloat(3, 17, _model.state.attitude.euler.z, 0, 5);
  }

  if (enabled(EL_ALT))
  {
    put(4, 0, "ALT");
    putFloat(4, 4, _model.state.altitude.height, 0, 5);
    put(4, 10, "M");
  }

  if (enabled(EL_GPS))
  {
    put(5, 0, "SAT");
    putInt(5, 4, _model.state.gps.numSats, 2);
    if (_model.state.gps.fix)
    {
      put(5, 7, "3D");
      putFloat(5, 10, _model.state.gps.distanceToHome, 0, 6);
      put(5, 17, "M");
    }
  }

  if (enabled(EL_LOOP))
  {
    put(6, 0, "LOOP");
    putInt(6, 5, _model.state.loopRate, 5);
    put(6, 10, "HZ");
  }

  if (enabled(EL_SIGN))
  {
    putRight(ROWS - 1, COLS - 1, "ESPF-S3 V1.2");
  }
}

void OsdLite::flushDiff()
{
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
    payload[3] = 0;

    for (uint8_t i = 0; i < span; i++)
    {
      payload[4 + i] = (uint8_t)_chars[r][first + i];
      _sent[r][first + i] = _chars[r][first + i];
    }

    send(payload[0], payload + 1, (uint8_t)(3 + span));
  }
}

} // namespace Espfc::Connect
