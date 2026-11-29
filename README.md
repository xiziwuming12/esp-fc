# esp-fc-osd

An unofficial fork of [rtlopez/esp-fc](https://github.com/rtlopez/esp-fc) that adds an MSP DisplayPort on-screen display and targets Betaflight Configurator 11.x.

## English

### Scope

Upstream esp-fc provides no OSD implementation and no MSP DisplayPort support. This fork adds one, together with the metadata Betaflight Configurator 11.x requires before it exposes the OSD tab.

The fork is based on upstream commit `26a467b` (2026-11-16). Two upstream changes are also included: `#277` (ICM-42670-P gyro support) and `#285` (serial index bounds checking). Upstream `#278` (SmartAudio and Tramp VTX protocols) is deliberately omitted, since it is not required for a digital MSP DisplayPort video link.

### Changes relative to upstream

| Area | Change |
| --- | --- |
| OSD transport | MSP DisplayPort (`CMD_DISPLAYPORT`, 182) with heartbeat, release, clear, write and draw subcommands |
| Canvas | SD 30x16 (PAL) and 30x13 (NTSC), HD 53x20, up to 63x31 accepted |
| Configurator compatibility | `MSP_BUILD_INFO` reports `USE_OSD_SD` (16416) and `USE_OSD_HD` (16417); 11.x derives OSD tab visibility from these build options |
| Element table | 89 entries in Betaflight `osd_items_e` order, so every element the configurator offers can be toggled and stored through `MSP_SET_OSD_CONFIG` |
| Rendered elements | Battery voltage, current, mAh, power, energy, efficiency, attitude, horizon, compass, home arrow, timers, warnings, stick overlay, GPS position/speed/satellites/HDOP, RF link quality (RSSI, LQ, dBm, SNR), VTX band and channel, debug values, G force, camera frame |
| Telemetry | `InputCRSF::applyLinkStats` parses CRSF `LINK_STATISTICS` frames (uplink RSSI, LQ, SNR) into `ModelState::input` |
| Gyro identification | Bidirectional mapping between Espfc and Betaflight gyro hardware identifiers, correcting model names shown by the configurator |
| Serial routing | MSP DisplayPort output is restricted to hardware UARTs; USB CDC and soft serial are rejected |
| Robustness | Invalid video system and canvas dimensions fall back to legal values at boot |

### Supported targets

| Target | PlatformIO environment | OSD port |
| --- | --- | --- |
| ESP32-S3 | `esp32s3` | UART1, TX GPIO16 / RX GPIO15 |
| ESP32 | `esp32` | UART1, TX GPIO33 / RX GPIO32 |
| ESP32-C3 | `esp32c3` | UART1, TX GPIO7 / RX GPIO10 |

The OSD port, the receiver port and the GPS port occupy separate UARTs.

### Building

```bash
pio run -e esp32s3    # or esp32, esp32c3
```

`firmware_0x00.bin` is a complete image: bootloader at 0x0, partition table at 0x8000, boot_app0 at 0xe000, application at 0x10000. `firmware.bin` is the application only.

### Flashing

Prebuilt images are attached to the release:

| File | Address |
| --- | --- |
| `espfc_esp32s3_v5.13.bin`, `espfc_esp32_v5.13.bin`, `espfc_esp32c3_v5.13.bin` | **0x0** |
| Application-only image built locally | **0x10000** |

The byte sequence `aa 50 01 02` at offset 0x8000 identifies a complete image. Offset 0x8000 holds the partition table and is never an application start address.

### Known limitations

- Reported CPU load is a genuine measurement of the main loop, not a placeholder.
- Expanding the element table to 89 entries increases the size of the persisted configuration block. Configurations written by earlier builds may be rejected as size-mismatched and reset to defaults; port and OSD layout then need to be set once.
- A single OSD profile is advertised, because the implementation maintains one position table.
- ICM-42670-P is supported by the firmware, but the 11.x configurator sensor list has no entry for it, so it is reported as NONE.

### Tested scope

Verified: MSP DisplayPort frame generation, Betaflight Configurator 11.x OSD tab visibility,
element toggling and persistence, canvas dimensions, and the wiring documented under `docs-osd/`.
All verification used a bare board and the configurator.

Not verified: the DisplayPort handshake against real HD VTX hardware (DJI O3/O4, Walksnail and
similar), write operations at the 63x31 canvas limit, and blinking elements combined with
differential flushing. See `KNOWN_LIMITATIONS.md` and the Discussions tab.

### Tested setups

| Board | VTX / goggles | Canvas | Elements | Notes |
| --- | --- | --- | --- | --- |
| ESP32-S3 (LOLIN S3 mini) | none, configurator only | 30x16 | toggling and persistence OK | OSD tab appears in 11.x, canvas renders, layout survives reboot |
| ESP32 | none, configurator only | 30x16 | build verified | not yet exercised on hardware |
| ESP32-C3 | none, configurator only | 30x16 | build verified | not yet exercised on hardware |

Rows with a real VTX are still missing — see the pinned test-report discussion. When reporting a
combination, include the VTX and goggles model, the negotiated canvas, whether elements align, and
the `get osd_` output.

### Documentation and code map

- `docs-osd/` — per-board wiring guides, protocol implementation notes, version notes (Chinese)
- `KNOWN_LIMITATIONS.md` — known gaps and untested combinations
- OSD core: `lib/Espfc/src/Connect/OsdLite.cpp` with `OsdDefs.hpp`, `OsdSymbols.hpp`
- MSP glue: `lib/Espfc/src/Connect/MspProcessor.cpp` (`MSP_OSD_CONFIG`, build-option reporting)
- Serial routing: `lib/Espfc/src/SerialManager.cpp`
- CLI parameters: `lib/Espfc/src/Connect/Cli.cpp` (`osd_*`)
- Per-target setup: `lib/Espfc/src/Target/TargetESP32*.h` (`ESPFC_OSD`, `ESPFC_OSD_PORT`)

Note that enlarging the element table again would grow the configuration block and reset saved
layouts for existing users.

### License

Distributed under the MIT license inherited from upstream; the original copyright notice is preserved in `LICENSE`. The OSD implementation was written against the published MSP and CRSF protocol definitions and contains no code copied from Betaflight, which is licensed under GPLv3.

---

## 中文

### 定位

上游 esp-fc 未提供 OSD 与 MSP DisplayPort 支持。本分支补上了这部分实现，并补齐 Betaflight Configurator 11.x 显示 OSD 页签所依赖的构建选项信息。

本分支基于上游提交 `26a467b`（2026-11-16），同时合入两项上游改动：`#277`（ICM-42670-P 陀螺仪支持）与 `#285`（串口索引越界校验）。上游 `#278`（SmartAudio 与 Tramp 图传协议）未纳入，数字 MSP DisplayPort 图传链路不需要该功能。

### 相对上游的改动

| 模块 | 改动 |
| --- | --- |
| OSD 传输 | MSP DisplayPort（`CMD_DISPLAYPORT`，182），实现 heartbeat、release、clear、write、draw 子命令 |
| 画布 | SD 30×16（PAL）、30×13（NTSC），HD 53×20，最大接受 63×31 |
| 配置器兼容 | `MSP_BUILD_INFO` 上报 `USE_OSD_SD`（16416）与 `USE_OSD_HD`（16417）；11.x 依据这些构建选项决定 OSD 页签是否可见 |
| 元素表 | 按 Betaflight `osd_items_e` 顺序实现 89 项，配置器提供的元素均能勾选并通过 `MSP_SET_OSD_CONFIG` 持久化 |
| 渲染内容 | 电池电压、电流、mAh、功率、能耗、效率、姿态、地平线、罗盘、回家箭头、计时器、警告、摇杆叠加、GPS 经纬度/速度/星数/HDOP、链路质量（RSSI、LQ、dBm、SNR）、VTX 波段与频道、调试值、G 力、相机框 |
| 遥测 | `InputCRSF::applyLinkStats` 解析 CRSF `LINK_STATISTICS` 帧的上行 RSSI、LQ、SNR，写入 `ModelState::input` |
| 陀螺仪识别 | Espfc 与 Betaflight 陀螺仪硬件编号的双向映射，修正配置器显示的型号名称 |
| 串口路由 | MSP DisplayPort 仅允许从硬件 UART 输出，USB CDC 与软串口被排除 |
| 健壮性 | 视频制式与画布尺寸非法时在启动阶段回落到合法值 |

### 支持的目标

| 芯片 | PlatformIO 环境 | OSD 串口 |
| --- | --- | --- |
| ESP32-S3 | `esp32s3` | UART1，TX GPIO16 / RX GPIO15 |
| ESP32 | `esp32` | UART1，TX GPIO33 / RX GPIO32 |
| ESP32-C3 | `esp32c3` | UART1，TX GPIO7 / RX GPIO10 |

OSD 串口、接收机串口与 GPS 串口各自独立。

### 编译

```bash
pio run -e esp32s3    # 或 esp32、esp32c3
```

`firmware_0x00.bin` 为完整镜像：bootloader 位于 0x0，分区表位于 0x8000，boot_app0 位于 0xe000，应用程序位于 0x10000。`firmware.bin` 仅为应用程序。

### 烧录

预编译镜像随 Release 提供：

| 文件 | 烧录地址 |
| --- | --- |
| `espfc_esp32s3_v5.13.bin`、`espfc_esp32_v5.13.bin`、`espfc_esp32c3_v5.13.bin` | **0x0** |
| 本地编译得到的纯应用镜像 | **0x10000** |

偏移 0x8000 处为字节序列 `aa 50 01 02` 时表示完整镜像。0x8000 是分区表位置，不是应用程序起始地址。

### 已知限制

- 上报的 CPU 占用率为主循环的真实测量值，并非占位数据。
- 元素表扩展到 89 项会增大持久化配置块。由早期固件写入的配置可能因尺寸不匹配被判定无效并恢复默认值，需重新设置一次端口与 OSD 布局。
- 对外仅声明一个 OSD 配置档，因为实现只维护一张位置表。
- 固件侧已支持 ICM-42670-P，但 11.x 配置器的传感器列表中没有该型号，只能上报为 NONE。

### 验证范围

已验证：MSP DisplayPort 帧生成、Betaflight Configurator 11.x 的 OSD 页签可见性、元素勾选与持久化、
画布尺寸，以及 `docs-osd/` 中的接线说明。验证环境为裸板加配置器。

未验证：与真实高清图传硬件（DJI O3/O4、Walksnail 等）的 DisplayPort 握手、63×31 画布上限处的写入、
闪烁元素与差分刷新叠加时的行为。详见 `KNOWN_LIMITATIONS.md` 与 Discussions。

### 测试矩阵

| 板子 | 图传 / 眼镜 | 画布 | 元素 | 说明 |
| --- | --- | --- | --- | --- |
| ESP32-S3（LOLIN S3 mini） | 无，仅配置器 | 30×16 | 勾选与持久化正常 | 11.x 出现 OSD 页签、画布正常、布局重启后保留 |
| ESP32 | 无，仅配置器 | 30×16 | 编译已验证 | 尚未上板实测 |
| ESP32-C3 | 无，仅配置器 | 30×16 | 编译已验证 | 尚未上板实测 |

带真实图传的组合仍缺记录，见置顶的实测反馈讨论帖。回报时请附图传与眼镜型号、协商到的画布、
元素是否对齐，以及 `get osd_` 的输出。

### 文档与代码入口

- `docs-osd/` —— 各板接线说明、协议实现说明、版本说明
- `KNOWN_LIMITATIONS.md` —— 已知缺口与未测试的组合
- OSD 主体：`lib/Espfc/src/Connect/OsdLite.cpp`，配合 `OsdDefs.hpp`、`OsdSymbols.hpp`
- MSP 接入：`lib/Espfc/src/Connect/MspProcessor.cpp`（`MSP_OSD_CONFIG`、构建选项上报）
- 串口路由：`lib/Espfc/src/SerialManager.cpp`
- CLI 参数：`lib/Espfc/src/Connect/Cli.cpp`（`osd_*`）
- 各目标配置：`lib/Espfc/src/Target/TargetESP32*.h`（`ESPFC_OSD`、`ESPFC_OSD_PORT`）

再次扩大元素表会继续增大配置块，并让既有用户保存的布局被重置。

### 许可

沿用上游 MIT 许可，`LICENSE` 中保留原作者版权声明。OSD 部分依据公开的 MSP 与 CRSF 协议定义独立实现，未包含从采用 GPLv3 许可的 Betaflight 复制的代码。
