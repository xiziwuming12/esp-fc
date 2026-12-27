// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

// Betaflight font symbol codes (values taken from Betaflight osd_symbols.h).
// These are byte codes sent over MSP DisplayPort; the goggle renders them with
// its built-in Betaflight font. Only code values are used, no Betaflight code.
namespace Espfc::Connect {
namespace Sym {

constexpr uint8_t NONE = 0x00;
constexpr uint8_t BLANK = 0x20;

constexpr uint8_t VOLT = 0x06;
constexpr uint8_t AMP = 0x9A;
constexpr uint8_t MAH = 0x07;
constexpr uint8_t ALTITUDE = 0x7F;
constexpr uint8_t SPEED = 0x70;
constexpr uint8_t LAT = 0x89;
constexpr uint8_t LON = 0x98;
constexpr uint8_t THR = 0x04;
constexpr uint8_t TEMPERATURE = 0x7A;
constexpr uint8_t ROLL = 0x14;
constexpr uint8_t PITCH = 0x15;
constexpr uint8_t TOTAL_DISTANCE = 0x71;

constexpr uint8_t ON_M = 0x9B;
constexpr uint8_t FLY_M = 0x9C;

constexpr uint8_t CROSSHAIRS_UPPER = 0x72;
constexpr uint8_t CROSSHAIRS_LOWER = 0x73;

constexpr uint8_t AH_LEFT = 0x03;
constexpr uint8_t AH_RIGHT = 0x02;
constexpr uint8_t AH_DECORATION = 0x13;
constexpr uint8_t AH_BAR9_0 = 0x80;
constexpr uint8_t AH_SYMBOL_COUNT = 9;

constexpr uint8_t HEADING_N = 0x18;
constexpr uint8_t HEADING_S = 0x19;
constexpr uint8_t HEADING_E = 0x1A;
constexpr uint8_t HEADING_W = 0x1B;
constexpr uint8_t HEADING_DIVIDED_LINE = 0x1C;
constexpr uint8_t HEADING_LINE = 0x1D;

constexpr uint8_t STICK_SPRITE_HIGH = 0x08;
constexpr uint8_t STICK_SPRITE_MID = 0x09;
constexpr uint8_t STICK_SPRITE_LOW = 0x0A;
constexpr uint8_t STICK_CENTER = 0x0B;
constexpr uint8_t STICK_VERTICAL = 0x16;
constexpr uint8_t STICK_HORIZONTAL = 0x17;

constexpr uint8_t OVER_HOME = 0x05;

constexpr uint8_t ARROW_SMALL_UP = 0x75;
constexpr uint8_t ARROW_SMALL_DOWN = 0x76;

constexpr uint8_t ARROW_SOUTH = 0x60;
constexpr uint8_t ARROW_EAST = 0x64;
constexpr uint8_t ARROW_NORTH = 0x68;

} // namespace Sym
} // namespace Espfc::Connect
