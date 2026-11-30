#!/usr/bin/env python3
"""Apply V1.5 changes: BF full-ish element enum (60), profile support, extra element defaults."""
import pathlib

ROOT = pathlib.Path('/home/user/Doubao/chats/38454197506274818/esp-fc')
CFG = ROOT / 'lib/Espfc/src/ModelConfig.hpp'
CLI = ROOT / 'lib/Espfc/src/Connect/Cli.cpp'

p = CFG.read_text()

# profile index default must be 0 (profile 1)
p = p.replace('  uint8_t osdProfile = 1;', '  uint8_t osdProfile = 0;')

extra = '''    osdPositions[Connect::OSD_ITEM_TIMER_2] = Connect::osdPos(8, 3) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_FLYMODE] = Connect::osdPos(19, 0) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_MAH_DRAWN] = Connect::osdPos(9, 2) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_MAIN_BATT_USAGE] = Connect::osdPos(20, 1) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_NUMERICAL_HEADING] = Connect::osdPos(27, 0) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_NUMERICAL_VARIO] = Connect::osdPos(14, 5) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_COMPASS_BAR] = Connect::osdPos(5, 15) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_CORE_TEMPERATURE] = Connect::osdPos(24, 0) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_FLIGHT_DIST] = Connect::osdPos(24, 2) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_PROFILE_NAME] = Connect::osdPos(27, 1) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_STICK_OVERLAY_LEFT] = Connect::osdPos(0, 8) | Connect::OSD_PROFILE_1_FLAG;
    osdPositions[Connect::OSD_STICK_OVERLAY_RIGHT] = Connect::osdPos(24, 8) | Connect::OSD_PROFILE_1_FLAG;
'''

if 'OSD_ITEM_TIMER_2]' not in p:
    anchor = '    osdPositions[Connect::OSD_HOME_DIST]'
    idx = p.index(anchor)
    end = p.index('\n', p.index('\n', idx) + 1)  # keep it simple: insert after HOME_DIST line
    p = p[:end + 1] + extra + p[end + 1:]

CFG.write_text(p)
print('cfg ok', 'OSD_ITEM_TIMER_2]' in p, 'osdProfile = 0' in p)

# CLI param for profile switching
c = CLI.read_text()
if 'osd_profile' not in c:
    anchor = 'Param("osd_elements", &c.osdElements)'
    if anchor in c:
        line_start = c.rindex('\n', 0, c.index(anchor))
        c = c[:line_start + 1] + '  Param("osd_profile", &c.osdProfile, 0, 2);\n' + c[line_start + 1:]
        CLI.write_text(c)
        print('cli ok')
    else:
        print('cli anchor missing')
else:
    print('cli already')
