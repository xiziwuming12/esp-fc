# espfc-allinone (esp-fc-osd)

> The firmware identifies itself as **espfc-allinone** from `v6.0-allinone-beta5` on: `version`, the OSD craft-name banner (`ESPFC AIO`), the WiFi AP (`ESPFC-AIO` / `ESPFC-AIO-OTA`) and the web page titles. The repository name stays `esp-fc` for now and will be renamed at release time.

> ### 📦 [**Latest published pre-release: v6.0-allinone-beta5 → releases page**](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-allinone-beta5)
>
> **Current branch: `v6.0-allinone-beta5` (`osd-rx-cli`)** — the ESP all-in-one line after the Betaflight-style codebase cleanup. It adds **D-Max** and **Anti-Gravity** attitude-control algorithms, keeps the `espfc-allinone` identity, and has build coverage for **six ESP targets**: ESP32-S3, ESP32, ESP32-C3, ESP32-C6, ESP32-C5 and ESP32-S31.
>
> Build status: **all six targets (ESP32-S3, ESP32, ESP32-C3, ESP32-C6, ESP32-C5, ESP32-S31) are compile-verified with the latest D-Max + Anti-Gravity code.** ESP32-S3: RAM 32.6%, Flash 81.7%. **No target has been flight-tested; this is beta quality.**
>
> **ESP32-S3 is the recommended target.** New features are developed and verified on S3 first, and the author's own hardware validation is done on S3 first. ESP32 and ESP32-C3 are the next priorities, with ESP32 before ESP32-C3.

> Every release, including this README, links to the newest one. If the link above is older than the [releases page](https://github.com/xiziwuming12/esp-fc/releases), trust the releases page.


An unofficial fork of [rtlopez/esp-fc](https://github.com/rtlopez/esp-fc) that adds an MSP DisplayPort on-screen display and targets Betaflight Configurator 11.x.

## English

### Scope

Upstream esp-fc provides no OSD implementation and no MSP DisplayPort support. This fork adds one, together with the metadata Betaflight Configurator 11.x requires before it exposes the OSD tab.

The first-party codebase has also been reorganised in **Betaflight style** (naming, formatting, section layout, target/board separation and removal of dead code) while preserving all functionality; third-party libraries and their license headers are left untouched. Attitude control has been brought closer to current Betaflight behaviour with D-Max and Anti-Gravity.

The fork is based on upstream commit `26a467b` (2026-11-16). Upstream `#277` (ICM-42670-P gyro support), `#285` (serial index bounds checking) and `#293` (the hardening batch from the upstream inspection report: MSP payload-length guards, barometer divide-by-zero and NaN handling, GPS message length bounds, timer and model lower bounds) are also included. Upstream `#278` (SmartAudio and Tramp VTX protocols) is deliberately omitted, since it is not required for a digital MSP DisplayPort video link.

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
| Codebase | First-party code reorganised in Betaflight style; dead code removed; MCU target and board configuration split; vendored libraries untouched |
| Attitude control | D-Max: per-axis D boost (`d_max[3]`, gain, advance), 85 Hz PT2 range filter and 35 Hz PT2 low-pass driven by gyro/setpoint activity; Anti-Gravity: throttle-change detector with PT2 filter boosts roll/pitch I term and P gain, yaw excluded |
| Configuration | CLI parameters `d_max_roll`, `d_max_pitch`, `d_max_yaw`, `d_max_gain`, `d_max_advance`, `anti_gravity_gain`, `anti_gravity_cutoff_hz`, `anti_gravity_p_gain`; MSP_PID_ADVANCED exposes Anti-Gravity gain and D-Max fields; `EEPROM_VERSION` bumped to `0x03` |
| ESP targets | ESP32-S3, ESP32, ESP32-C3, ESP32-C6, ESP32-C5 and ESP32-S31 build environments; C5/S31 are compile-trial targets, C6/C5/S31 are shipped without Bluetooth due to flash/feature constraints |
| Tests | Native unit tests cover D-Max and Anti-Gravity (`test_pid_dmax`, `test_pid_anti_gravity`); 358/358 native tests pass |

### Supported targets

| Target | PlatformIO environment | Bluetooth | OSD port | Status |
| --- | --- | --- | --- | --- |
| ESP32-S3 | `esp32s3` | Yes (`ESPFC_BT`) | UART1, TX GPIO16 / RX GPIO15 | Primary target; compile-verified with latest algorithms |
| ESP32 | `esp32` | No (Wi-Fi/USB/UART tuning) | UART1, TX GPIO33 / RX GPIO32 | Compile-verified with latest algorithms |
| ESP32-C3 | `esp32c3` | Yes (`ESPFC_BT`) | UART1, TX GPIO7 / RX GPIO10 | Compile-verified with latest algorithms |
| ESP32-C6 | `esp32c6` | No (4 MB dual-OTA) | UART1, TX GPIO6 / RX GPIO7 | Compile-verified with latest algorithms |
| ESP32-C5 | `esp32c5` | No | UART1, TX GPIO6 / RX GPIO7 | Compile-verified with latest algorithms |
| ESP32-S31 | `esp32s31` | No (16 MB target) | UART1, TX GPIO30 / RX GPIO31 | Compile-verified with latest algorithms |

The OSD port, the receiver port and the GPS port occupy separate UARTs. ESP32-S2 and ESP8266 are not part of the all-in-one build: they fail to link because of DRAM/`.bss` overflow. RP2040/RP2350 are upstream targets but are not maintained as ESP all-in-one targets here.

### Why ESP32-S3 first

1. **Dual-core LX7 at 240 MHz with 512 KB SRAM** — the OSD frame builder, the MSP/CRSF input path and the control loop can spread across cores, so a 2 kHz loop is not competing with OSD rendering for one core.
2. **Three hardware UARTs plus native USB-Serial-JTAG** — OSD/video, receiver and GPS each keep their own port, and flashing or serial debugging uses the same USB cable with no external USB-serial adapter.
3. **Modules with PSRAM and up to 16 MB flash are cheap and common** — a dual-app partition table for browser OTA fits with room to spare, which is not true of the smaller parts.
4. **Wi-Fi and BLE 5.0 on board** — configurator and phone-app tuning need no extra dongle; BLE tuning on S3 has been measured at 202 B/s with zero dropped frames.

### Building

```bash
pio run -e esp32s3    # primary target
pio run -e esp32      # then esp32c3, esp32c6, esp32c5, esp32s31
```

`firmware_0x00.bin` is a complete image: bootloader at 0x0, partition table at 0x8000, boot_app0 at 0xe000, application at 0x10000. `firmware.bin` is the application only.

### Flashing

Prebuilt images are attached to the release:

| File | Address |
| --- | --- |
| `v6.0-allinone-beta5` release assets (S3, C3, ESP32, C6) | **0x0** |
| All-in-one six-target local package (`ESPFC-v6.0-allinone-beta5-ESP-allinone-20261227.zip`) | **0x0** |
| Application-only image (`..._app.bin`, or `firmware.bin` built locally) | **0x10000** |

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


### Release index

Each version links to the next one, so a visitor who lands on an old page still finds the current build.

| Version | Status | Link |
| --- | --- | --- |
| v5.13 | superseded | [Release v5.13](https://github.com/xiziwuming12/esp-fc/releases/tag/v5.13) → **upgrade to [v5.14](https://github.com/xiziwuming12/esp-fc/releases/tag/v5.14)** |
| v5.14 | superseded | [Release v5.14](https://github.com/xiziwuming12/esp-fc/releases/tag/v5.14) → **upgrade to [v6.0-osd-beta3](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-osd-beta3)** |
| v6.0-gps-beta3 | superseded | [v6.0-gps-beta3](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-gps-beta3) → **upgrade to [v6.0-osd-beta3](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-osd-beta3)** |
| v6.0-osd-beta3 | superseded pre-release | [v6.0-osd-beta3](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-osd-beta3) → **upgrade to [v6.0-allinone-beta5](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-allinone-beta5)** |
| **v6.0-allinone-beta5** | **latest published pre-release (four targets); current branch adds BF-style cleanup + D-Max/Anti-Gravity** | [**v6.0-allinone-beta5 release**](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-allinone-beta5) |

The branch currently checked out on GitHub (`osd-rx-cli`) contains the all-in-one six-target build support, the Betaflight-style cleanup and the D-Max/Anti-Gravity work. A refreshed six-target package built from this code is attached to the `v6.0-allinone-beta5` release (`ESPFC-v6.0-allinone-beta5-ESP-allinone-20261227.zip`); all six targets are compile-verified with the latest algorithms. Do not treat these binaries as flight-validated.

### Documentation and code map

- `docs-osd/` — per-board wiring guides, protocol implementation notes, version notes (Chinese)
- `KNOWN_LIMITATIONS.md` — known gaps and untested combinations
- OSD core: `lib/Espfc/src/connect/osd_lite.cpp` with `osd_defs.hpp`, `osd_symbols.hpp`
- MSP glue: `lib/Espfc/src/connect/msp_processor.cpp` (`MSP_OSD_CONFIG`, build-option reporting)
- Serial routing: `lib/Espfc/src/serial_manager.cpp`
- CLI parameters: `lib/Espfc/src/connect/cli.cpp` (`osd_*`)
- Per-target setup: `lib/Espfc/src/target/boards/<board>/config.h` (pins, `ESPFC_OSD`, `ESPFC_OSD_PORT`); MCU capabilities live in `lib/Espfc/src/target/<mcu>/target.h`

Note that enlarging the element table again would grow the configuration block and reset saved
layouts for existing users.

### License

Distributed under the MIT license inherited from upstream; the original copyright notice is preserved in `LICENSE`. The OSD implementation was written against the published MSP and CRSF protocol definitions and contains no code copied from Betaflight, which is licensed under GPLv3.

---

## 中文

> ### 📦 [**最新已发布预发布版：v6.0-allinone-beta5 → 前往发布页**](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-allinone-beta5)
>
> **当前分支：`v6.0-allinone-beta5`（`osd-rx-cli`）** —— 完成 Betaflight 风格代码整理后的 ESP 全能版分支。新增 **D-Max** 与 **Anti-Gravity** 姿态控制算法，保留 `espfc-allinone` 对外名称，覆盖 **六个 ESP 主控**：ESP32-S3、ESP32、ESP32-C3、ESP32-C6、ESP32-C5、ESP32-S31。
>
> 编译状态：**六个目标（ESP32-S3、ESP32、ESP32-C3、ESP32-C6、ESP32-C5、ESP32-S31）均已带最新 D-Max + Anti-Gravity 代码编译通过。** ESP32-S3：RAM 32.6%，Flash 81.7%。**所有目标均未上板实测，属于贝塔性质。**
>
> **优先推荐 ESP32-S3。** 新功能先在 S3 上开发和验证，作者本人的实测也优先在 S3 上做。第二优先级是 ESP32 与 ESP32-C3，其中 ESP32 高于 ESP32-C3。


### 定位

上游 esp-fc 未提供 OSD 与 MSP DisplayPort 支持。本分支补上了这部分实现，并补齐 Betaflight Configurator 11.x 显示 OSD 页签所依赖的构建选项信息。

第一方代码已按 **Betaflight 风格** 重新整理：命名、排版、分段结构、MCU target 与 board 配置拆分、死代码清理，并保持功能不缺失；第三方库及其许可证头保持不变。姿态控制也按当前 Betaflight 语义补齐 D-Max 与 Anti-Gravity。

本分支基于上游提交 `26a467b`（2026-11-16），同时合入上游 `#277`（ICM-42670-P 陀螺仪支持）、`#285`（串口索引越界校验）与 `#293`（上游巡检报告里的一批加固：MSP 载荷长度守卫、气压计除零与 NaN 处理、GPS 报文长度界、定时器与模型参数下限）。上游 `#278`（SmartAudio 与 Tramp 图传协议）未纳入，数字 MSP DisplayPort 图传链路不需要该功能。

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
| 代码风格 | 第一方代码按 Betaflight 风格整流；清理死代码；拆分 MCU target 与 board 配置；不动第三方库 |
| 姿态控制 | D-Max：逐轴 D 项提升（`d_max[3]`、gain、advance），85 Hz PT2 作用范围滤波 + 35 Hz PT2 低通，按陀螺仪/目标值活动度驱动；Anti-Gravity：油门变化率经 PT2 滤波后提升 roll/pitch 的 I 项和 P 增益，yaw 不参与 |
| 配置接口 | CLI 增加 `d_max_roll`、`d_max_pitch`、`d_max_yaw`、`d_max_gain`、`d_max_advance`、`anti_gravity_gain`、`anti_gravity_cutoff_hz`、`anti_gravity_p_gain`；`MSP_PID_ADVANCED` 读写 Anti-Gravity gain 与 D-Max 字段；`EEPROM_VERSION` 升到 `0x03` |
| ESP 目标 | 增加 ESP32-S3、ESP32、ESP32-C3、ESP32-C6、ESP32-C5、ESP32-S31 构建环境；C5/S31 为编译试验目标，C6/C5/S31 因 Flash 或功能取舍不带蓝牙 |
| 测试 | 原生单测覆盖 D-Max 与 Anti-Gravity（`test_pid_dmax`、`test_pid_anti_gravity`），358/358 通过 |

### 支持的目标

| 芯片 | PlatformIO 环境 | 蓝牙 | OSD 串口 | 状态 |
| --- | --- | --- | --- | --- |
| ESP32-S3 | `esp32s3` | 有（`ESPFC_BT`） | UART1，TX GPIO16 / RX GPIO15 | 首要目标；已带最新算法编译通过 |
| ESP32 | `esp32` | 无（Wi-Fi / USB / UART 调参） | UART1，TX GPIO33 / RX GPIO32 | 已带最新算法编译通过 |
| ESP32-C3 | `esp32c3` | 有（`ESPFC_BT`） | UART1，TX GPIO7 / RX GPIO10 | 已带最新算法编译通过 |
| ESP32-C6 | `esp32c6` | 无（4 MB 双 OTA） | UART1，TX GPIO6 / RX GPIO7 | 已带最新算法编译通过 |
| ESP32-C5 | `esp32c5` | 无 | UART1，TX GPIO6 / RX GPIO7 | 已带最新算法编译通过 |
| ESP32-S31 | `esp32s31` | 无（16 MB 目标） | UART1，TX GPIO30 / RX GPIO31 | 已带最新算法编译通过 |

OSD 串口、接收机串口与 GPS 串口各自独立。ESP32-S2 与 ESP8266 不纳入全能版：链接阶段会因 DRAM/`.bss` 溢出失败。RP2040/RP2350 属于上游目标，但不作为这里的 ESP 全能版维护目标。

### 为什么优先 ESP32-S3

1. **双核 LX7 @240 MHz、512 KB SRAM** —— OSD 组帧、MSP/CRSF 输入链路与控制循环可以分核，2 kHz 主循环不必和 OSD 渲染抢同一个核。
2. **三个硬件 UART 加原生 USB-Serial-JTAG** —— OSD/图传、接收机、GPS 各占一个串口；刷写和串口调试共用一根 USB 线，不需要外挂 USB 转串口。
3. **带 PSRAM、Flash 可达 16 MB 的模组便宜好买** —— 双 app 分区做浏览器 OTA 绰绰有余，小容量型号做不到这一点。
4. **板载 Wi-Fi 与 BLE 5.0** —— 配置器和手机 App 调参不需要额外硬件；S3 上 BLE 调参实测 202 B/s、零丢包。

### 编译

```bash
pio run -e esp32s3    # 首要目标
pio run -e esp32      # 之后再编 esp32c3、esp32c6、esp32c5、esp32s31
```

`firmware_0x00.bin` 为完整镜像：bootloader 位于 0x0，分区表位于 0x8000，boot_app0 位于 0xe000，应用程序位于 0x10000。`firmware.bin` 仅为应用程序。

### 烧录

预编译镜像随 Release 提供：

| 文件 | 烧录地址 |
| --- | --- |
| `v6.0-allinone-beta5` Release 附件（S3、C3、ESP32、C6） | **0x0** |
| 全能版六目标本地包（`ESPFC-v6.0-allinone-beta5-ESP-allinone-20261227.zip`） | **0x0** |
| 纯应用镜像（`..._app.bin` 或本地编译的 `firmware.bin`） | **0x10000** |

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


### 版本索引

每个版本都指向下一个版本，从旧页面进来也能直接找到当前版本。

| 版本 | 状态 | 链接 |
| --- | --- | --- |
| v5.13 | 已被替代 | [v5.13 发布页](https://github.com/xiziwuming12/esp-fc/releases/tag/v5.13) → **升级到 [v5.14](https://github.com/xiziwuming12/esp-fc/releases/tag/v5.14)** |
| v5.14 | 已被替代 | [v5.14 发布页](https://github.com/xiziwuming12/esp-fc/releases/tag/v5.14) → **升级到 [v6.0-osd-beta3](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-osd-beta3)** |
| v6.0-gps-beta3 | 已被替代 | [v6.0-gps-beta3](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-gps-beta3) → **升级到 [v6.0-osd-beta3](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-osd-beta3)** |
| v6.0-osd-beta3 | 已被替代的预发布 | [v6.0-osd-beta3](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-osd-beta3) → **升级到 [v6.0-allinone-beta5](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-allinone-beta5)** |
| **v6.0-allinone-beta5** | **最新已发布预发布版（四目标）；当前分支增加 BF 风格整理 + D-Max/Anti-Gravity** | [**v6.0-allinone-beta5 发布页**](https://github.com/xiziwuming12/esp-fc/releases/tag/v6.0-allinone-beta5) |

GitHub 上当前的 `osd-rx-cli` 分支包含全能版六目标构建支持、Betaflight 风格代码整理以及 D-Max/Anti-Gravity 算法。`v6.0-allinone-beta5` 的 Release 已附加基于该代码重编的六目标固件包 `ESPFC-v6.0-allinone-beta5-ESP-allinone-20261227.zip`；六个目标均已带最新算法编译通过。不要把固件包当作已完成实飞验证的固件。

### 文档与代码入口

- `docs-osd/` —— 各板接线说明、协议实现说明、版本说明
- `KNOWN_LIMITATIONS.md` —— 已知缺口与未测试的组合
- OSD 主体：`lib/Espfc/src/connect/osd_lite.cpp`，配合 `osd_defs.hpp`、`osd_symbols.hpp`
- MSP 接入：`lib/Espfc/src/connect/msp_processor.cpp`（`MSP_OSD_CONFIG`、构建选项上报）
- 串口路由：`lib/Espfc/src/serial_manager.cpp`
- CLI 参数：`lib/Espfc/src/connect/cli.cpp`（`osd_*`）
- 各目标配置：`lib/Espfc/src/target/boards/<board>/config.h`（引脚、`ESPFC_OSD`、`ESPFC_OSD_PORT`）；MCU 能力在 `lib/Espfc/src/target/<mcu>/target.h`

再次扩大元素表会继续增大配置块，并让既有用户保存的布局被重置。

### 使用前必读（注意事项）

**许可与来源**
- 本项目是 [rtlopez/esp-fc](https://github.com/rtlopez/esp-fc) 的 fork，沿用其 **MIT** 许可，`LICENSE` 保留原作者版权声明。二次分发请一并保留该声明。
- OSD 部分依据公开的 MSP / CRSF 协议文档独立实现，未包含从 GPLv3 的 Betaflight 复制的代码；但 Betaflight 的**字形表**（自定义符号 0x02/0x03/0x05/0x13/0x72/0x73/0x80–0x88 的语义）是按其公开定义对齐的。

**刷写**
- 整包（`0x0`）含 bootloader 与分区表，**会清空 NVS 中的全部配置**，刷完必须重新 `defaults` + `save`。
- 纯 app（`0x10000`）只替换应用、保留配置；网页 OTA 传的也是这个。
- 若当前从 `app1` 启动，直接往 `0x10000` 手刷不生效，需先 `erase_region 0xe000 0x2000` 清 otadata。
- 配置结构随版本变化，跨版本升级后若出现参数异常，先 `defaults` 再逐项恢复。

**OSD**
- `osd_elements` 是**死参数**：全仓库只有声明与 CLI 暴露，渲染器从不读它。真实开关在 `osdPositions` 的 bit11–13。
- 89 个元素里约 48 个有渲染实现，其余（PIDs、ESC 转速/温度、RTC、blackbox 状态、`sys_*`、lap time、`custom_msg` 等）只是与 Betaflight 元素表对齐的占位，改了不会画。
- 未实现 Betaflight 自定义字形的显示端（多数简易图传模拟器），图标会显示成方块，这是**显示端**的问题，不是飞控。
- 无数据源的元素不画：无电池 → 电压/电流/mAh 全 0；无 GPS → 卫星/坐标不出现。
- `osd` 命令改动立刻生效，但**必须 `save`** 才写进 NVS，否则重启即失效。

**目标差异**
- **经典 ESP32 无法启用蓝牙**：NimBLE 需要约 34 KB IRAM，`iram0_0_seg` 仅 128 KB，实测带蓝牙链接差 12,208 B；裁 NimBLE 角色省 668 B、再去掉 OTA/WiFi 省 816 B，仍差 11,392 B。根因是预编译控制器 `libbtdm_app.a` 的 33.8 KB `.iram`，换 Bluedroid 只会更差。
- ESP32-C3 已编入蓝牙（NimBLE + USB CDC），但 Flash 占用 84.3%，再加功能前要先改分区表。
- S3 两个 env：`esp32s3`（UART0 = 43/44，正式板）与 `esp32s3_tmp`（38/21，43/44 未引出的开发板）。引脚可用 `-DESPFC_SERIAL_0_TX/RX` 覆盖。

**GPS / 返航**
- `gps_set_home_once` 默认 1：每次上电只在**第一次解锁**记录 home；设为 0 则每次解锁重设（Betaflight 语义）。
- home 只在解锁瞬间已有定位且星数 ≥ `gps_min_sats`（默认 8）时写入；不满足则该架次没有 home，GPS Rescue 不生效。
- 手动 `gps set_home` 走 `force`，会绕过星数门槛。

**其它**
- 日志是 2 KB 一次性缓冲，**写满后新日志被丢弃、不覆盖旧内容**，所以 `logs` 永远只显示开机那一段。
- CLI 的 `set` **不接受等号**：`set foo 1` 可以，`set foo = 1` 不行；`dump` 出来的内容也不能直接粘进 Betaflight。
- 没有 `diff`、`feature`、`resource`、`timer` 这些上游/飞控常见的命令；功能开关是编译期宏，MCU 能力在 `target/<mcu>/target.h`，引脚在 `target/boards/<board>/config.h`。

### 许可

沿用上游 MIT 许可，`LICENSE` 中保留原作者版权声明。OSD 部分依据公开的 MSP 与 CRSF 协议定义独立实现，未包含从采用 GPLv3 许可的 Betaflight 复制的代码。
