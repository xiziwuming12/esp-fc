// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

namespace Espfc::Connect {

// Betaflight-compatible OSD element ids.
// Order MUST match Betaflight osd.h osd_items_e, because MSP_OSD_CONFIG reports
// positions by index and Betaflight Configurator maps index -> element name.
enum OsdItem : uint8_t
{
    OSD_RSSI_VALUE = 0,
    OSD_MAIN_BATT_VOLTAGE,
    OSD_CROSSHAIRS,
    OSD_ARTIFICIAL_HORIZON,
    OSD_HORIZON_SIDEBARS,
    OSD_ITEM_TIMER_1,
    OSD_ITEM_TIMER_2,
    OSD_FLYMODE,
    OSD_CRAFT_NAME,
    OSD_THROTTLE_POS,
    OSD_VTX_CHANNEL,
    OSD_CURRENT_DRAW,
    OSD_MAH_DRAWN,
    OSD_GPS_SPEED,
    OSD_GPS_SATS,
    OSD_ALTITUDE,
    OSD_ROLL_PIDS,
    OSD_PITCH_PIDS,
    OSD_YAW_PIDS,
    OSD_POWER,
    OSD_PIDRATE_PROFILE,
    OSD_WARNINGS,
    OSD_AVG_CELL_VOLTAGE,
    OSD_GPS_LON,
    OSD_GPS_LAT,
    OSD_DEBUG,
    OSD_PITCH_ANGLE,
    OSD_ROLL_ANGLE,
    OSD_MAIN_BATT_USAGE,
    OSD_DISARMED,
    OSD_HOME_DIR,
    OSD_HOME_DIST,
    OSD_NUMERICAL_HEADING,
    OSD_NUMERICAL_VARIO,
    OSD_COMPASS_BAR,
    OSD_ESC_TMP,
    OSD_ESC_RPM,
    OSD_REMAINING_TIME_ESTIMATE,
    OSD_RTC_DATETIME,
    OSD_ADJUSTMENT_RANGE,
    OSD_CORE_TEMPERATURE,
    OSD_ANTI_GRAVITY,
    OSD_G_FORCE,
    OSD_MOTOR_DIAG,
    OSD_LOG_STATUS,
    OSD_FLIP_ARROW,
    OSD_LINK_QUALITY,
    OSD_FLIGHT_DIST,
    OSD_STICK_OVERLAY_LEFT,
    OSD_STICK_OVERLAY_RIGHT,
    OSD_PILOT_NAME,
    OSD_ESC_RPM_FREQ,
    OSD_RATE_PROFILE_NAME,
    OSD_PID_PROFILE_NAME,
    OSD_PROFILE_NAME,
    OSD_RSSI_DBM_VALUE,
    OSD_RC_CHANNELS,
    OSD_CAMERA_FRAME,
    OSD_EFFICIENCY,
    OSD_TOTAL_FLIGHTS,
    // 60..88 keep Betaflight's order; the wire format used by the configurator carries
    // positions by index, so anything missing here can never be enabled or saved
    OSD_UP_DOWN_REFERENCE,
    OSD_TX_UPLINK_POWER,
    OSD_WATT_HOURS_DRAWN,
    OSD_AUX_VALUE,
    OSD_READY_MODE,
    OSD_RSNR_VALUE,
    OSD_SYS_GOGGLE_VOLTAGE,
    OSD_SYS_VTX_VOLTAGE,
    OSD_SYS_BITRATE,
    OSD_SYS_DELAY,
    OSD_SYS_DISTANCE,
    OSD_SYS_LQ,
    OSD_SYS_GOGGLE_DVR,
    OSD_SYS_VTX_DVR,
    OSD_SYS_WARNINGS,
    OSD_SYS_VTX_TEMP,
    OSD_SYS_FAN_SPEED,
    OSD_GPS_LAP_TIME_CURRENT,
    OSD_GPS_LAP_TIME_PREVIOUS,
    OSD_GPS_LAP_TIME_BEST3,
    OSD_DEBUG2,
    OSD_CUSTOM_MSG0,
    OSD_CUSTOM_MSG1,
    OSD_CUSTOM_MSG2,
    OSD_CUSTOM_MSG3,
    OSD_LIDAR_DIST,
    OSD_CUSTOM_SERIAL_TEXT,
    OSD_BATTERY_PROFILE_NAME,
    OSD_AIRSPEED,
    OSD_ITEM_COUNT_ESPFC
};

// Betaflight profile flags live in bits 11-13 of the position word (3 profiles)
constexpr uint16_t OSD_PROFILE_1_FLAG = (1 << 11);
constexpr uint16_t OSD_PROFILE_2_FLAG = (1 << 12);
constexpr uint16_t OSD_PROFILE_3_FLAG = (1 << 13);
constexpr uint16_t OSD_PROFILE_MASK = (7u << 11);

// BF encoding: x in bits 0-4 (+ bit10 for x >= 32), y in bits 5-9, profile flags bits 11-13
constexpr uint16_t osdPos(uint8_t x, uint8_t y)
{
    return (uint16_t)((x & 31u) | ((x >= 32u) ? 1024u : 0u) | ((y & 31u) << 5));
}

constexpr uint8_t osdPosX(uint16_t p)
{
    return (uint8_t)((p & 31u) | ((p & 1024u) >> 5));
}

constexpr uint8_t osdPosY(uint16_t p)
{
    return (uint8_t)((p >> 5) & 31u);
}

constexpr bool osdPosVisible(uint16_t p)
{
    return (p & OSD_PROFILE_MASK) != 0;
}

// visible for the given profile index (0..2)
constexpr bool osdPosVisibleFor(uint16_t p, uint8_t profile)
{
    return (p & (OSD_PROFILE_1_FLAG << (profile & 3u))) != 0;
}

} // namespace Espfc::Connect
