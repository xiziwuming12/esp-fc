#pragma once

#include <cstdint>

#include "Connect/OsdDefs.hpp"
#include "Model.hpp"
#include "Stream/ReadWritable.hpp"
#include "Utils/Timer.hpp"

namespace Espfc::Connect {

// MSP DisplayPort OSD, Betaflight compatible positions/profiles, self implemented renderer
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

  static constexpr uint8_t ATTR_BLINK = 0x40;

  explicit OsdLite(Model& model);

  int begin(Stream::ReadWritable* serial);
  int update();

private:
  void send(uint8_t subcmd, const uint8_t* data, uint8_t len);
  void render();
  void flushDiff();

  bool visible(OsdItem item) const;
  uint8_t posX(OsdItem item) const;
  uint8_t posY(OsdItem item) const;

  void putRaw(uint8_t y, uint8_t x, const char* text);
  void putAt(OsdItem item, const char* text);
  void putAtRight(OsdItem item, const char* text);
  void putAtInt(OsdItem item, int32_t value, uint8_t width);
  void putAtFloat(OsdItem item, float value, uint8_t decimals, uint8_t width);

  void drawArtificialHorizon();
  void drawHorizonSidebars();
  void drawCompassBar();
  void drawHomeArrow();
  void drawStickOverlay(OsdItem item, float roll, float pitch);

  uint8_t warning() const;
  const char* warningText(uint8_t warn) const;
  void updateCounters();

  Model& _model;
  Stream::ReadWritable* _serial;
  Utils::Timer _drawTimer;
  Utils::Timer _hbTimer;
  uint32_t _ticks;
  uint32_t _armedTicks;
  float _mah;
  char _chars[ROWS][COLS];
  char _sent[ROWS][COLS];
};

} // namespace Espfc::Connect
