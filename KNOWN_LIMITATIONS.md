# Known limitations

## English

- Not yet validated on real HD VTX hardware. All verification so far used Betaflight Configurator
  with a bare board; the MSP DisplayPort handshake against DJI O3/O4, Walksnail and similar units
  is untested. See the Discussions tab for user reports.
- `osd_lite.cpp` has no unit tests. Edge cases are uncovered: writes beyond a 63x31 canvas, the last
  row of an HD canvas, and the interaction between blinking elements and diff-based flushing.
- A single OSD profile is advertised. The implementation keeps one position table, so switching
  profiles in the configurator would write into the same table.
- The element table grew to 89 entries, which enlarges the persisted configuration block. Configs
  written by earlier builds may be rejected as size-mismatched and reset to defaults.
- ICM-42670-P is supported by the firmware, but the 11.x configurator sensor list has no entry for
  it, so it is reported as NONE.
- Reported CPU load is a genuine measurement of the main loop, not a placeholder value.
- OSD output is restricted to hardware UARTs. USB CDC and soft serial cannot be used as the
  DisplayPort exit.
- OSD is information-only and is not part of the control link.

## 中文

- 尚未在真实高清图传硬件上验证。目前所有验证都是裸板加 Betaflight Configurator，DJI O3/O4、
  Walksnail 等设备的 MSP DisplayPort 握手未测试，实测结果见 Discussions。
- `osd_lite.cpp` 没有单元测试，以下边界未覆盖：超过 63×31 画布的写入、HD 画布最后一行、
  闪烁元素与差分刷新叠加时的行为。
- 对外只声明一个 OSD 配置档。实现只维护一张位置表，在配置器中切换配置档会写入同一张表。
- 元素表扩展到 89 项使持久化配置块变大，早期固件写入的配置可能因尺寸不匹配被判无效并恢复默认值。
- 固件侧支持 ICM-42670-P，但 11.x 配置器的传感器列表没有该型号，只能上报为 NONE。
- 上报的 CPU 占用率为主循环的真实测量值，不是占位数据。
- OSD 仅允许从硬件 UART 输出，USB CDC 与软串口不能作为 DisplayPort 出口。
- OSD 仅用于信息显示，不参与控制链路。
