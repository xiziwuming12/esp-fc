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

OsdLite::OsdLite(Model& model): _model(model), _serial(nullptr), _ticks(0), _armedTicks(0), _mah(0.0f)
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
    updateCounters();
    render();
    flushDiff();
    send(DP_DRAW, nullptr, 0);
  }

  return 1;
}

void OsdLite::updateCounters()
{
  _ticks++;

  if (_model.isModeActive(MODE_ARMED)) _armedTicks++;

  if (_model.state.battery.current > 0.05f)
  {
    _mah += _model.state.battery.current * (1.0f / 8.0f) / 3.6f;
  }
}

bool OsdLite::visible(OsdItem item) const
{
  const uint16_t p = _model.config.osdPositions[item];
  uint8_t profile = _model.config.osdProfile;
  if (profile > 2) profile = 0;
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

  for (uint8_t i = 0; i < len && (uint8_t)(6 + i) < (uint8_t)sizeof(buf); i++)
  {
    buf[6 + i] = data[i];
    sum ^= data[i];
  }

  buf[6 + len] = sum;
  _serial->write(buf, (size_t)(7 + len));
}

void OsdLite::putRaw(uint8_t y, uint8_t x, const char* text)
{
  if (!text || y >= ROWS) return;
  while (*text && x < COLS)
  {
    _chars[y][x++] = *text++;
  }
}

void OsdLite::putAt(OsdItem item, const char* text)
{
  if (!text || !visible(item)) return;
  putRaw(posY(item), posX(item), text);
}

void OsdLite::putAtRight(OsdItem item, const char* text)
{
  if (!text || !visible(item)) return;
  int16_t x = (int16_t)posX(item) - (int16_t)std::strlen(text) + 1;
  if (x < 0) x = 0;
  putRaw(posY(item), (uint8_t)x, text);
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

void OsdLite::drawArtificialHorizon()
{
  if (!visible(OSD_ARTIFICIAL_HORIZON)) return;

  const uint8_t cx = posX(OSD_ARTIFICIAL_HORIZON);
  const uint8_t cy = posY(OSD_ARTIFICIAL_HORIZON);

  float roll = _model.state.attitude.euler.x; // already radians
  if (roll > 0.6f) roll = 0.6f;
  if (roll < -0.6f) roll = -0.6f;

  const int8_t half = 5;
  for (int8_t dx = -half; dx <= half; dx++)
  {
    int16_t x = (int16_t)cx + dx;
    if (x < 0 || x >= (int16_t)COLS) continue;

    const float dy = (float)dx * std::tan(roll);
    int16_t y = (int16_t)cy + (int16_t)lrintf(dy);
    if (y < 0 || y >= (int16_t)ROWS) continue;

    char c = '-';
    if (dx >= 3 || dx <= -3)
    {
      if (roll > 0.08f) c = '/';
      else if (roll < -0.08f) c = '\\';
    }
    _chars[y][x] = c;
  }
}

void OsdLite::drawHorizonSidebars()
{
  if (!visible(OSD_HORIZON_SIDEBARS)) return;

  const uint8_t x = posX(OSD_HORIZON_SIDEBARS);
  const uint8_t y = posY(OSD_HORIZON_SIDEBARS);

  for (uint8_t i = 0; i < 6; i++)
  {
    if ((uint8_t)(y + i) < ROWS && x < COLS) _chars[y + i][x] = '|';
    if (x + 19 < COLS && (uint8_t)(y + i) < ROWS) _chars[y + i][x + 19] = '|';
  }
}

void OsdLite::drawCompassBar()
{
  if (!visible(OSD_COMPASS_BAR)) return;

  const uint8_t y = posY(OSD_COMPASS_BAR);
  const uint8_t x0 = posX(OSD_COMPASS_BAR);
  if (y >= ROWS) return;

  float hdg = Utils::toDeg(_model.state.attitude.euler.z);
  if (hdg < 0) hdg += 360.0f;

  const uint8_t width = 9;
  char bar[10];
  std::memset(bar, '-', width);
  bar[width] = '\0';

  const char labels[4] = { 'N', 'E', 'S', 'W' };
  for (uint8_t i = 0; i < 4; i++)
  {
    float delta = ((float)(i * 90) - hdg);
    while (delta > 180.0f) delta -= 360.0f;
    while (delta < -180.0f) delta += 360.0f;

    int16_t slot = (int16_t)lrintf((delta / 45.0f) + (float)(width / 2));
    if (slot < 0 || slot >= (int16_t)width) continue;
    bar[slot] = labels[i];
  }

  putRaw(y, x0, bar);
}

void OsdLite::drawHomeArrow()
{
  if (!visible(OSD_HOME_DIR)) return;
  // ESPFC keeps no home bearing, so a north-up marker is shown while home is set
  putAt(OSD_HOME_DIR, "^");
}

void OsdLite::drawStickOverlay(OsdItem item, float roll, float pitch)
{
  if (!visible(item)) return;

  const uint8_t cx = posX(item);
  const uint8_t cy = posY(item);

  for (uint8_t r = 0; r < 5; r++)
  {
    for (uint8_t c = 0; c < 5; c++)
    {
      if ((uint8_t)(cy + r) >= ROWS || (uint8_t)(cx + c) >= COLS) continue;
      _chars[cy + r][cx + c] = (r == 2 && c == 2) ? '+' : ' ';
    }
  }

  int8_t sx = (int8_t)lrintf((roll < -1.0f ? -1.0f : (roll > 1.0f ? 1.0f : roll)) * 2.0f);
  int8_t sy = (int8_t)lrintf((pitch < -1.0f ? -1.0f : (pitch > 1.0f ? 1.0f : pitch)) * 2.0f);

  const uint8_t px = (uint8_t)(2 + sx);
  const uint8_t py = (uint8_t)(2 + sy);
  if ((uint8_t)(cy + py) < ROWS && (uint8_t)(cx + px) < COLS) _chars[cy + py][cx + px] = 'o';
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

void OsdLite::render()
{
  std::memset(_chars, ' ', sizeof(_chars));

  drawArtificialHorizon();
  drawHorizonSidebars();
  drawCompassBar();
  drawHomeArrow();
  drawStickOverlay(OSD_STICK_OVERLAY_LEFT, _model.state.input.ch[AXIS_ROLL], _model.state.input.ch[AXIS_PITCH]);
  drawStickOverlay(OSD_STICK_OVERLAY_RIGHT, _model.state.input.ch[AXIS_YAW], _model.state.input.ch[AXIS_THRUST]);

  if (visible(OSD_CROSSHAIRS)) putAt(OSD_CROSSHAIRS, "+");

  {
    const char* name = _model.config.modelName;
    putAt(OSD_CRAFT_NAME, (name && name[0]) ? name : "ESPF");

    putAt(OSD_FLYMODE, _model.isModeActive(MODE_ANGLE) ? "ANGLE" : "ACRO");

    char prof[8];
    std::snprintf(prof, sizeof(prof), "P%u", (unsigned)(_model.config.osdProfile + 1));
    putAt(OSD_PROFILE_NAME, prof);
    putAt(OSD_PID_PROFILE_NAME, prof);
    putAt(OSD_RATE_PROFILE_NAME, prof);
    putAt(OSD_PIDRATE_PROFILE, prof);
  }

  if (!_model.isModeActive(MODE_ARMED)) putAt(OSD_DISARMED, "DISARMED");

  if (_model.state.battery.voltage > 0.5f)
  {
    char tmp[16];
    std::snprintf(tmp, sizeof(tmp), "%.2fV", (double)_model.state.battery.voltage);
    putAt(OSD_MAIN_BATT_VOLTAGE, tmp);

    std::snprintf(tmp, sizeof(tmp), "%.2fV", (double)_model.state.battery.cellVoltage);
    putAt(OSD_AVG_CELL_VOLTAGE, tmp);

    std::snprintf(tmp, sizeof(tmp), "%d%%", (int)(_model.state.battery.percentage * 100.0f));
    putAt(OSD_MAIN_BATT_USAGE, tmp);
  }

  {
    char tmp[16];
    std::snprintf(tmp, sizeof(tmp), "%.2fA", (double)_model.state.battery.current);
    putAt(OSD_CURRENT_DRAW, tmp);

    std::snprintf(tmp, sizeof(tmp), "%d", (int)_mah);
    putAt(OSD_MAH_DRAWN, tmp);
  }

  putAtInt(OSD_THROTTLE_POS, (int32_t)(_model.state.input.ch[AXIS_THRUST] * 100.0f), 3);

  {
    char tmp[16];
    const uint32_t sec1 = _armedTicks / 8;
    std::snprintf(tmp, sizeof(tmp), "%02lu:%02lu", (unsigned long)(sec1 / 60), (unsigned long)(sec1 % 60));
    putAt(OSD_ITEM_TIMER_1, tmp);

    const uint32_t sec2 = _ticks / 8;
    std::snprintf(tmp, sizeof(tmp), "%02lu:%02lu", (unsigned long)(sec2 / 60), (unsigned long)(sec2 % 60));
    putAt(OSD_ITEM_TIMER_2, tmp);
  }

  putAtFloat(OSD_ROLL_ANGLE, Utils::toDeg(_model.state.attitude.euler.x), 1, 5);
  putAtFloat(OSD_PITCH_ANGLE, Utils::toDeg(_model.state.attitude.euler.y), 1, 5);
  putAtFloat(OSD_ALTITUDE, _model.state.altitude.height, 1, 5);

  {
    char tmp[16];
    std::snprintf(tmp, sizeof(tmp), "%+.1fm", (double)_model.state.altitude.vario);
    putAt(OSD_NUMERICAL_VARIO, tmp);
  }

  {
    float hdg = Utils::toDeg(_model.state.attitude.euler.z);
    if (hdg < 0) hdg += 360.0f;
    putAtInt(OSD_NUMERICAL_HEADING, (int32_t)hdg, 3);
  }

  putAtInt(OSD_GPS_SATS, _model.state.gps.numSats, 2);

  if (_model.state.gps.fix)
  {
    putAtFloat(OSD_GPS_LAT, (float)_model.state.gps.location.raw.lat / 10000000.0f, 7, 11);
    putAtFloat(OSD_GPS_LON, (float)_model.state.gps.location.raw.lon / 10000000.0f, 7, 12);

    const float vx = (float)_model.state.gps.velocity.raw.north;
    const float vy = (float)_model.state.gps.velocity.raw.east;
    putAtFloat(OSD_GPS_SPEED, (float)sqrtf(vx * vx + vy * vy) / 1000.0f, 0, 4);
    putAtFloat(OSD_HOME_DIST, _model.state.gps.distanceToHome, 0, 5);
    putAtFloat(OSD_FLIGHT_DIST, _model.state.gps.distanceToHome, 0, 5);
  }

  if (_model.state.baro.present)
  {
    putAtFloat(OSD_CORE_TEMPERATURE, _model.state.baro.temperature, 1, 5);
  }

  const uint8_t warn = warning();
  const char* wt = warningText(warn);
  if (wt) putAt(OSD_WARNINGS, wt);
}

void OsdLite::flushDiff()
{
  const uint8_t warn = warning();
  const uint8_t warnRow = visible(OSD_WARNINGS) ? posY(OSD_WARNINGS) : 0xFF;
  // per element blink conditions, mirroring Betaflight alarm driven blink
  const uint8_t mahRow = visible(OSD_MAH_DRAWN) ? posY(OSD_MAH_DRAWN) : 0xFE;
  const uint8_t altRow = visible(OSD_ALTITUDE) ? posY(OSD_ALTITUDE) : 0xFD;
  const bool blinkMah = _model.config.osdCapAlarm > 0 && _mah >= (float)_model.config.osdCapAlarm;
  const bool blinkAlt = _model.config.osdAltAlarm > 0 && _model.isModeActive(MODE_ARMED)
      && _model.state.altitude.height >= (float)_model.config.osdAltAlarm;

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

    const uint8_t span = (uint8_t)(last - first + 1);
    uint8_t payload[4 + COLS];
    payload[0] = DP_WRITE;
    payload[1] = r;
    payload[2] = first;
    const bool blink = (warn != WARN_NONE && r == warnRow)
        || (blinkMah && r == mahRow)
        || (blinkAlt && r == altRow);
    payload[3] = (uint8_t)(blink ? ATTR_BLINK : 0);

    for (uint8_t i = 0; i < span; i++)
    {
      payload[4 + i] = (uint8_t)_chars[r][first + i];
      _sent[r][first + i] = _chars[r][first + i];
    }

    send(payload[0], payload + 1, (uint8_t)(3 + span));
  }
}

} // namespace Espfc::Connect
