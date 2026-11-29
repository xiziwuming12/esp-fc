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

### 许可

沿用上游 MIT 许可，`LICENSE` 中保留原作者版权声明。OSD 部分依据公开的 MSP 与 CRSF 协议定义独立实现，未包含从采用 GPLv3 许可的 Betaflight 复制的代码。
