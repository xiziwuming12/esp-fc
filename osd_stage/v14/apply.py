#!/usr/bin/env python3
"""Apply V1.4 changes: Betaflight-compatible MSP_OSD_CONFIG (84/85) + MSP_OSD_CANVAS."""
import re, sys, pathlib

ROOT = pathlib.Path('/home/user/Doubao/chats/38454197506274818/esp-fc')
CFG = ROOT / 'lib/Espfc/src/ModelConfig.hpp'
MSP = ROOT / 'lib/Espfc/src/Connect/MspProcessor.cpp'

# ---------- 1. config fields ----------
p = CFG.read_text()
if 'osdPositions' not in p:
    anchor = '  int32_t osdElements = 0xFFFF; // MSP DisplayPort OSD element bitmask\n'
    block = '''
  // OSD (Betaflight compatible MSP DisplayPort)
  uint8_t osdVideoSystem = 3; // 0 auto, 1 PAL, 2 NTSC, 3 HD
  uint8_t osdUnits = 0;
  uint8_t osdRssiAlarm = 0;
  uint16_t osdCapAlarm = 0;
  uint16_t osdAltAlarm = 0;
  uint32_t osdWarnings = 0xFFFFFFFF;
  uint8_t osdProfile = 1;
  uint8_t osdCameraFrameWidth = 0;
  uint8_t osdCameraFrameHeight = 0;
  uint16_t osdLinkQualityAlarm = 0;
  uint16_t osdRssiDbmAlarm = 0;
  uint16_t canvasCols = 30;
  uint16_t canvasRows = 16;
  uint16_t osdPositions[Connect::OSD_ITEM_COUNT_ESPFC] = {
      [Connect::OSD_MAIN_BATT_VOLTAGE] = (uint16_t)(Connect::osdPos(0, 1) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_CROSSHAIRS] = (uint16_t)(Connect::osdPos(14, 7) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_ITEM_TIMER_1] = (uint16_t)(Connect::osdPos(0, 3) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_CRAFT_NAME] = (uint16_t)(Connect::osdPos(0, 0) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_THROTTLE_POS] = (uint16_t)(Connect::osdPos(0, 2) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_CURRENT_DRAW] = (uint16_t)(Connect::osdPos(9, 1) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_GPS_SPEED] = (uint16_t)(Connect::osdPos(17, 5) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_GPS_SATS] = (uint16_t)(Connect::osdPos(0, 5) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_ALTITUDE] = (uint16_t)(Connect::osdPos(8, 5) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_WARNINGS] = (uint16_t)(Connect::osdPos(9, 7) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_AVG_CELL_VOLTAGE] = (uint16_t)(Connect::osdPos(24, 1) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_GPS_LAT] = (uint16_t)(Connect::osdPos(0, 6) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_GPS_LON] = (uint16_t)(Connect::osdPos(13, 6) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_PITCH_ANGLE] = (uint16_t)(Connect::osdPos(8, 4) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_ROLL_ANGLE] = (uint16_t)(Connect::osdPos(0, 4) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_DISARMED] = (uint16_t)(Connect::osdPos(20, 0) | Connect::OSD_PROFILE_1_FLAG),
      [Connect::OSD_HOME_DIST] = (uint16_t)(Connect::osdPos(17, 2) | Connect::OSD_PROFILE_1_FLAG),
  };
'''
    p = p.replace(anchor, anchor + block, 1)
    # OsdDefs must be visible in ModelConfig.hpp
    if '#include "Connect/OsdDefs.hpp"' not in p:
        p = p.replace('#include "Target/Target.h"', '#include "Connect/OsdDefs.hpp"\n#include "Target/Target.h"', 1)
    CFG.write_text(p)
    print('config: osd fields added')

# ---------- 2. MSP handlers ----------
p = MSP.read_text()
if 'case MSP_OSD_CONFIG' not in p:
    if '#include "Connect/OsdDefs.hpp"' not in p:
        p = p.replace('#include "MspProcessor.hpp"', '#include "MspProcessor.hpp"\n#include "Connect/OsdDefs.hpp"', 1)
    anchor = '''    case MSP_SET_NAME:
'''
    block = '''    case MSP_OSD_CONFIG: {
      // Betaflight compatible layout, see bf msp/msp.c case MSP_OSD_CONFIG
      r.writeU8(0x01 | 0x40);                    // OSD_FEATURE | OSD_MSP_DEVICE
      r.writeU8(_model.config.osdVideoSystem);
      r.writeU8(_model.config.osdUnits);
      r.writeU8(_model.config.osdRssiAlarm);
      r.writeU16(_model.config.osdCapAlarm);
      r.writeU8(0);
      r.writeU8((uint8_t)OSD_ITEM_COUNT_ESPFC);
      r.writeU16(_model.config.osdAltAlarm);
      for (uint8_t i = 0; i < OSD_ITEM_COUNT_ESPFC; i++)
      {
        r.writeU16(_model.config.osdPositions[i]);
      }
      r.writeU8(0);                              // OSD_STAT_COUNT
      r.writeU8(1);                              // OSD_TIMER_COUNT
      r.writeU16(0);
      r.writeU16((uint16_t)(_model.config.osdWarnings & 0xFFFF));
      r.writeU8(1);                              // warnings count
      r.writeU32(_model.config.osdWarnings);
      r.writeU8(1);                              // available profiles
      r.writeU8(1);                              // selected profile
      r.writeU8(0);                              // stick overlay mode
      r.writeU8(_model.config.osdCameraFrameWidth);
      r.writeU8(_model.config.osdCameraFrameHeight);
      r.writeU16(_model.config.osdLinkQualityAlarm);
      r.writeU16(_model.config.osdRssiDbmAlarm);
      break;
    }

    case MSP_SET_OSD_CONFIG: {
      const uint8_t addr = m.readU8();
      if ((int8_t)addr == -1)
      {
        _model.config.osdVideoSystem = m.readU8();
        _model.config.osdUnits = m.readU8();
        _model.config.osdRssiAlarm = m.readU8();
        _model.config.osdCapAlarm = m.readU16();
        m.readU16(); // legacy timer alarm
        _model.config.osdAltAlarm = m.readU16();
        _model.config.osdWarnings = m.readU16();
        _model.state.rebootRequired = true;
      }
      else if (addr < OSD_ITEM_COUNT_ESPFC)
      {
        _model.config.osdPositions[addr] = m.readU16();
      }
      break;
    }

    case MSP_OSD_CANVAS: {
      r.writeU8((uint8_t)_model.config.canvasCols);
      r.writeU8((uint8_t)_model.config.canvasRows);
      break;
    }

'''
    if anchor not in p:
        print('MSP anchor missing', file=sys.stderr)
        sys.exit(1)
    p = p.replace(anchor, block + anchor, 1)
    MSP.write_text(p)
    print('msp: OSD config handlers added')

print('done')
