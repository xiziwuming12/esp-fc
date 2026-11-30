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

OsdLite::OsdLite(Model& model)
  : _model(model)
  , _serial(nullptr)
  , _ticks(0)
  , _armedTicks(0)
  , _mah(0.0f)
  , _cols(SD_COLS)
  , _rows(SD_ROWS)
{
  std::memset(_chars, ' ', sizeof(_chars));
  std::memset(_sentChars, ' ', sizeof(_sentChars));
  std::memset(_attr, 0, sizeof(_attr));
  std::memset(_sentAttr, 0xFF, sizeof(_sentAttr));
}

int OsdLite::begin(Stream::ReadWritable* serial)
{
  _serial = serial;
  if (!_serial) return 0;

  setupCanvas();

  _drawTimer.setRate(8);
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
  if (_model.config.osdVideoSystem == 3)
  {
    _cols = HD_COLS;
    _rows = HD_ROWS;
  }
  else
  {
    _cols = SD_COLS;
    _rows = SD_ROWS;
  }

  _model.config.canvasCols = _cols;
  _model.config.canvasRows = _rows;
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

bool OsdLite::visible(OsdItem item, bool ignoreProfile) const
{
  const uint16_t p = _model.config.osdPositions[item];
  if (ignoreProfile) return osdPosVisible(p);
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

bool OsdLite::blinkFor(OsdItem item) const
{
  const uint8_t warn = warning();

  switch (item)
  {
    case OSD_WARNINGS:
      return warn != WARN_NONE;
    case OSD_MAH_DRAWN:
    case OSD_REMAINING_TIME_ESTIMATE:
    case OSD_MAIN_BATT_USAGE:
      return _model.config.osdCapAlarm > 0 && _mah >= (float)_model.config.osdCapAlarm;
    case OSD_ITEM_TIMER_1:
      return timerBlink(0);
    case OSD_ITEM_TIMER_2:
      return timerBlink(1);
    case OSD_ALTITUDE:
      return _model.config.osdAltAlarm > 0
          && _model.isModeActive(MODE_ARMED)
          && _model.state.altitude.height >= (float)_model.config.osdAltAlarm;
    default:
      return false;
  }
}

// MSP v1 frame: '$' 'M' '<' size cmd payload... xor
void OsdLite::send(uint8_t subcmd, const uint8_t* data, uint8_t len)
{
  if (!_serial) return;

  uint8_t buf[72];
  const uint8_t size = (uint8_t)(1 + len);
  uint8_t sum = (uint8_t)(size ^ CMD_DISPLAYPORT ^ subcmd);

  buf[0] = '$';
  buf[1] = 'M';
  buf[2] = '<';
  buf[3] = size;
  buf[4] = CMD_DISPLAYPORT;
  buf[5] = subcmd;

  for (uint8_t i = 0; i < len && (uint8_t)(6 + i) < (uint8_t)sizeof(buf); i++)
  {
    buf[6 + i] = data[i];
    sum ^= data[i];
  }

  buf[6 + len] = sum;
  _serial->write(buf, (size_t)(7 + len));
}

void OsdLite::putRaw(uint8_t y, uint8_t x, const char* text, uint8_t attr)
{
  if (!text || y >= _rows) return;
  while (*text && x < _cols)
  {
    _chars[y][x] = *text++;
    _attr[y][x] = attr;
    x++;
  }
}

void OsdLite::putAt(OsdItem item, const char* text)
{
  if (!text || !visible(item)) return;
  putRaw(posY(item), posX(item), text, attrOf(item));
}

void OsdLite::putAtRight(OsdItem item, const char* text)
{
  if (!text || !visible(item)) return;
  int16_t x = (int16_t)posX(item) - (int16_t)std::strlen(text) + 1;
  if (x < 0) x = 0;
  putRaw(posY(item), (uint8_t)x, text, attrOf(item));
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

void OsdLite::putAtUnit(OsdItem item, float value, uint8_t decimals, uint8_t width, uint8_t unit)
{
  if (!visible(item)) return;

  char tmp[20];
  if (decimals)
  {
    std::snprintf(tmp, sizeof(tmp), "%*.*f", (int)width, (int)decimals, (double)value);
  }
  else
  {
    std::snprintf(tmp, sizeof(tmp), "%*ld", (int)width, (long)value);
  }

  const size_t n = std::strlen(tmp);
  if (n + 1 < sizeof(tmp))
  {
    tmp[n] = (char)unit;
    tmp[n + 1] = '\0';
  }

  putAtRight(item, tmp);
}

void OsdLite::drawArtificialHorizon()
{
  if (!visible(OSD_ARTIFICIAL_HORIZON)) return;

  const uint8_t cx = posX(OSD_ARTIFICIAL_HORIZON);
  const uint8_t cy = posY(OSD_ARTIFICIAL_HORIZON);

  // Betaflight geometry: 9 bar sprites, each one covering an 1/9 row slice.
  // roll/pitch are shown in tenths of a degree, as Betaflight does internally.
  const int roll10 = (int)lrintf(Utils::toDeg(_model.state.attitude.euler.x) * 10.0f);
  const int pitch10 = (int)lrintf(Utils::toDeg(_model.state.attitude.euler.y) * 10.0f);

  int pitchTerm = pitch10 / 8; // 20 deg full scale -> 25/200 factor, kept simple
  pitchTerm -= 41;             // centre bias, matches BF's 4*9+5 sprite offset

  for (int i = 0; i < (int)Sym::AH_SYMBOL_COUNT; i++)
  {
    const int x = i - 4;
    const int y = ((-roll10 * x) / 64) - pitchTerm;

    if (y < 0 || y > 81) continue;

    const int16_t px = (int16_t)cx + x;
    const int16_t py = (int16_t)cy + (y / (int)Sym::AH_SYMBOL_COUNT);
    if (px < 0 || px >= (int16_t)_cols || py < 0 || py >= (int16_t)_rows) continue;

    _chars[py][px] = (char)(Sym::AH_BAR9_0 + (uint8_t)(y % (int)Sym::AH_SYMBOL_COUNT));
    _attr[py][px] = 0;
  }
}

void OsdLite::drawHorizonSidebars()
{
  if (!visible(OSD_HORIZON_SIDEBARS)) return;

  const uint8_t cx = posX(OSD_HORIZON_SIDEBARS);
  const uint8_t cy = posY(OSD_HORIZON_SIDEBARS);
  const uint8_t halfWidth = 7;
  const uint8_t halfHeight = 5;

  for (uint8_t dy = 0; dy <= halfHeight * 2; dy++)
  {
    const int16_t y = (int16_t)cy - (int16_t)halfHeight + (int16_t)dy;
    if (y < 0 || y >= (int16_t)_rows) continue;

    const int16_t left = (int16_t)cx - (int16_t)halfWidth;
    const int16_t right = (int16_t)cx + (int16_t)halfWidth;
    if (left >= 0 && left < (int16_t)_cols) _chars[y][left] = (char)Sym::AH_DECORATION;
    if (right >= 0 && right < (int16_t)_cols) _chars[y][right] = (char)Sym::AH_DECORATION;
  }

  const int16_t yLevel = (int16_t)cy;
  const int16_t leftLevel = (int16_t)cx - (int16_t)halfWidth + 1;
  const int16_t rightLevel = (int16_t)cx + (int16_t)halfWidth - 1;
  if (yLevel >= 0 && yLevel < (int16_t)_rows)
  {
    if (leftLevel >= 0 && leftLevel < (int16_t)_cols) _chars[yLevel][leftLevel] = (char)Sym::AH_LEFT;
    if (rightLevel >= 0 && rightLevel < (int16_t)_cols) _chars[yLevel][rightLevel] = (char)Sym::AH_RIGHT;
  }
}

void OsdLite::drawCompassBar()
{
  if (!visible(OSD_COMPASS_BAR)) return;

  const uint8_t y = posY(OSD_COMPASS_BAR);
  const uint8_t x0 = posX(OSD_COMPASS_BAR);
  if (y >= _rows) return;

  float hdg = Utils::toDeg(_model.state.attitude.euler.z);
  if (hdg < 0) hdg += 360.0f;

  const uint8_t width = 9;
  char bar[10];
  for (uint8_t i = 0; i < width; i++) bar[i] = (char)Sym::HEADING_LINE;
  bar[width] = '\0';

  // every 45 degrees a marker, cardinal directions get letters
  const char labels[8] = {
    (char)Sym::HEADING_N, (char)Sym::HEADING_E, (char)Sym::HEADING_S, (char)Sym::HEADING_W,
    (char)Sym::HEADING_N, (char)Sym::HEADING_E, (char)Sym::HEADING_S, (char)Sym::HEADING_W
  };

  for (uint8_t i = 0; i < width; i++)
  {
    bar[i] = (char)((i % 2 == 0) ? Sym::HEADING_LINE : Sym::HEADING_DIVIDED_LINE);
  }

  for (uint8_t i = 0; i < 8; i++)
  {
    float delta = ((float)(i * 45) - hdg);
    while (delta > 180.0f) delta -= 360.0f;
    while (delta < -180.0f) delta += 360.0f;

    const int16_t slot = (int16_t)lrintf((delta / 45.0f) + (float)(width / 2));
    if (slot < 0 || slot >= (int16_t)width) continue;
    bar[slot] = labels[i];
  }

  putRaw(y, x0, bar, 0);
}

void OsdLite::drawHomeArrow()
{
  if (!visible(OSD_HOME_DIR)) return;
  // ESPFC keeps no home bearing; draw the north marker while home is available
  char tmp[2];
  tmp[0] = (char)Sym::ARROW_NORTH;
  tmp[1] = '\0';
  putAt(OSD_HOME_DIR, tmp);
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
      if ((uint8_t)(cy + r) >= _rows || (uint8_t)(cx + c) >= _cols) continue;
      _chars[cy + r][cx + c] = (r == 2 && c == 2) ? '+' : ' ';
      _attr[cy + r][cx + c] = 0;
    }
  }

  const int8_t sx = (int8_t)lrintf((roll < -1.0f ? -1.0f : (roll > 1.0f ? 1.0f : roll)) * 2.0f);
  const int8_t sy = (int8_t)lrintf((pitch < -1.0f ? -1.0f : (pitch > 1.0f ? 1.0f : pitch)) * 2.0f);

  const uint8_t px = (uint8_t)(2 + sx);
  const uint8_t py = (uint8_t)(2 + sy);
  if ((uint8_t)(cy + py) < _rows && (uint8_t)(cx + px) < _cols) _chars[cy + py][cx + px] = 'o';
}

uint32_t OsdLite::timerSeconds(uint8_t idx) const
{
  if (idx > 1) return 0;

  const uint16_t word = _model.config.osdTimers[idx];
  const uint8_t src = (uint8_t)(word & 0x0F);
  const uint32_t onSec = _ticks / 8;
  const uint32_t armedSec = _armedTicks / 8;

  switch (src)
  {
    case 1: // TOTAL_ARMED
    case 2: // LAST_ARMED
    case 4: // LAUNCH_TIME
      return armedSec;
    case 3: // ON_OR_ARMED
      return _model.isModeActive(MODE_ARMED) ? armedSec : onSec;
    case 0: // ON
    default:
      return onSec;
  }
}

bool OsdLite::timerBlink(uint8_t idx) const
{
  if (idx > 1) return false;

  const uint16_t word = _model.config.osdTimers[idx];
  const uint8_t alarmMin = (uint8_t)((word >> 8) & 0xFF);
  if (alarmMin == 0) return false;

  return timerSeconds(idx) >= (uint32_t)alarmMin * 60u;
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
  for (uint8_t r = 0; r < _rows; r++)
  {
    std::memset(_chars[r], ' ', _cols);
    std::memset(_attr[r], 0, _cols);
  }

  drawArtificialHorizon();
  drawHorizonSidebars();
  drawCompassBar();
  drawHomeArrow();
  drawStickOverlay(OSD_STICK_OVERLAY_LEFT, _model.state.input.ch[AXIS_ROLL], _model.state.input.ch[AXIS_PITCH]);
  drawStickOverlay(OSD_STICK_OVERLAY_RIGHT, _model.state.input.ch[AXIS_YAW], _model.state.input.ch[AXIS_THRUST]);

  if (visible(OSD_CROSSHAIRS))
  {
    char up[2] = { (char)Sym::CROSSHAIRS_UPPER, '\0' };
    putAt(OSD_CROSSHAIRS, up);
  }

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
    putAtUnit(OSD_MAIN_BATT_VOLTAGE, _model.state.battery.voltage, 2, 5, Sym::VOLT);
    putAtUnit(OSD_AVG_CELL_VOLTAGE, _model.state.battery.cellVoltage, 2, 4, Sym::VOLT);

    char tmp[16];
    std::snprintf(tmp, sizeof(tmp), "%d%%", (int)(_model.state.battery.percentage * 100.0f));
    putAt(OSD_MAIN_BATT_USAGE, tmp);
  }

  putAtUnit(OSD_CURRENT_DRAW, _model.state.battery.current, 2, 5, Sym::AMP);
  putAtInt(OSD_MAH_DRAWN, (int32_t)_mah, 4);

  putAtInt(OSD_THROTTLE_POS, (int32_t)(_model.state.input.ch[AXIS_THRUST] * 100.0f), 3);

  {
    char tmp[20];
    const uint32_t sec1 = timerSeconds(0);
    std::snprintf(tmp, sizeof(tmp), "%c%02lu:%02lu", (char)(_model.isModeActive(MODE_ARMED) ? Sym::FLY_M : Sym::ON_M),
                  (unsigned long)(sec1 / 60), (unsigned long)(sec1 % 60));
    putAt(OSD_ITEM_TIMER_1, tmp);

    const uint32_t sec2 = timerSeconds(1);
    std::snprintf(tmp, sizeof(tmp), "%02lu:%02lu", (unsigned long)(sec2 / 60), (unsigned long)(sec2 % 60));
    putAt(OSD_ITEM_TIMER_2, tmp);
  }

  putAtFloat(OSD_ROLL_ANGLE, Utils::toDeg(_model.state.attitude.euler.x), 1, 4);
  putAtFloat(OSD_PITCH_ANGLE, Utils::toDeg(_model.state.attitude.euler.y), 1, 4);
  putAtFloat(OSD_ALTITUDE, _model.state.altitude.height, 1, 5);

  {
    char tmp[16];
    std::snprintf(tmp, sizeof(tmp), "%+.1fm", (double)_model.state.altitude.vario);
    putAt(OSD_NUMERICAL_VARIO, tmp);

    float hdg = Utils::toDeg(_model.state.attitude.euler.z);
    if (hdg < 0) hdg += 360.0f;
    putAtInt(OSD_NUMERICAL_HEADING, (int32_t)hdg, 3);
  }

  putAtInt(OSD_GPS_SATS, _model.state.gps.numSats, 2);

  if (_model.state.gps.fix)
  {
    putAtUnit(OSD_GPS_LAT, (float)_model.state.gps.location.raw.lat / 10000000.0f, 7, 10, Sym::LAT);
    putAtUnit(OSD_GPS_LON, (float)_model.state.gps.location.raw.lon / 10000000.0f, 7, 11, Sym::LON);

    const float vx = (float)_model.state.gps.velocity.raw.north;
    const float vy = (float)_model.state.gps.velocity.raw.east;
    putAtUnit(OSD_GPS_SPEED, (float)sqrtf(vx * vx + vy * vy) / 1000.0f, 0, 3, Sym::SPEED);
    putAtUnit(OSD_HOME_DIST, _model.state.gps.distanceToHome, 0, 4, Sym::TOTAL_DISTANCE);
    putAtUnit(OSD_FLIGHT_DIST, _model.state.gps.distanceToHome, 0, 4, Sym::TOTAL_DISTANCE);
  }

  if (_model.state.baro.present)
  {
    putAtUnit(OSD_CORE_TEMPERATURE, _model.state.baro.temperature, 1, 4, Sym::TEMPERATURE);
  }

  const uint8_t warn = warning();
  const char* wt = warningText(warn);
  if (wt) putAt(OSD_WARNINGS, wt);
}

void OsdLite::flushDiff()
{
  for (uint8_t r = 0; r < _rows; r++)
  {
    uint8_t c = 0;
    while (c < _cols)
    {
      const bool changed = (_chars[r][c] != _sentChars[r][c]) || (_attr[r][c] != _sentAttr[r][c]);
      if (!changed)
      {
        c++;
        continue;
      }

      const uint8_t attr = _attr[r][c];
      uint8_t start = c;

      while (c < _cols && (_attr[r][c] == attr)) c++;

      const uint8_t span = (uint8_t)(c - start);
      uint8_t payload[4 + MAX_COLS];
      payload[0] = DP_WRITE;
      payload[1] = r;
      payload[2] = start;
      payload[3] = attr;

      for (uint8_t i = 0; i < span; i++)
      {
        payload[4 + i] = (uint8_t)_chars[r][start + i];
        _sentChars[r][start + i] = _chars[r][start + i];
        _sentAttr[r][start + i] = attr;
      }

      send(payload[0], payload + 1, (uint8_t)(3 + span));
    }
  }
}

} // namespace Espfc::Connect
