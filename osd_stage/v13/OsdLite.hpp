#pragma once

#include <cstdint>

#include "Model.hpp"
#include "Stream/ReadWritable.hpp"
#include "Utils/Timer.hpp"

namespace Espfc::Connect {

// MSP DisplayPort OSD, element set configurable via `osd_elements` bitmask
class OsdLite
{
public:
  static constexpr uint8_t COLS = 30;
  static constexpr uint8_t ROWS = 16;

  static constexpr uint8_t CMD_DISPLAYPORT = 182;
  static constexpr uint8_t DP_HEARTBEAT = 0;
  static constexpr uint8_t DP_RELEASE = 1;
  static constexpr uint8_t DP_CLEAR = 2;
  static constexpr uint8_t DP_WRITE = 3;
  static constexpr uint8_t DP_DRAW = 4;

  // displayport msp attribute bits (see bf io/displayport_msp.h)
  static constexpr uint8_t ATTR_BLINK = 0x40;

  // osd_elements bits
  static constexpr uint16_t EL_VOLTAGE = 1 << 0;
  static constexpr uint16_t EL_CURRENT = 1 << 1;
  static constexpr uint16_t EL_CELL = 1 << 2;
  static constexpr uint16_t EL_THROTTLE = 1 << 3;
  static constexpr uint16_t EL_ATTITUDE = 1 << 4;
  static constexpr uint16_t EL_LOOP = 1 << 5;
  static constexpr uint16_t EL_ARM = 1 << 6;
  static constexpr uint16_t EL_NAME = 1 << 7;
  static constexpr uint16_t EL_PERCENT = 1 << 8;
  static constexpr uint16_t EL_GPS = 1 << 9;
  static constexpr uint16_t EL_ALT = 1 << 10;
  static constexpr uint16_t EL_WARN = 1 << 11;
  static constexpr uint16_t EL_SIGN = 1 << 12;
  static constexpr uint16_t EL_TIMER = 1 << 13;
  static constexpr uint16_t EL_POSITION = 1 << 14;
  static constexpr uint16_t EL_SPEED = 1 << 15;

  enum Warn : uint8_t
  {
    WARN_NONE = 0,
    WARN_RXLOSS,
    WARN_FAILSAFE,
    WARN_BAT_LOW,
    WARN_ARM_BLOCK,
  };

  explicit OsdLite(Model& model);

  int begin(Stream::ReadWritable* serial);
  int update();

private:
  void send(uint8_t subcmd, const uint8_t* data, uint8_t len);
  void render();
  void flushDiff();
  void put(uint8_t row, uint8_t col, const char* text);
  void putRight(uint8_t row, uint8_t rightCol, const char* text);
  void putInt(uint8_t row, uint8_t col, int32_t value, uint8_t width);
  void putFloat(uint8_t row, uint8_t col, float value, uint8_t decimals, uint8_t width);
  bool enabled(uint16_t bit) const;
  uint8_t warning() const;
  const char* warningText(uint8_t warn) const;

  Model& _model;
  Stream::ReadWritable* _serial;
  Utils::Timer _drawTimer;
  Utils::Timer _hbTimer;
  uint32_t _ticks;
  char _chars[ROWS][COLS];
  char _sent[ROWS][COLS];
};

} // namespace Espfc::Connect
