# esp-fc-osd

基于 [rtlopez/esp-fc](https://github.com/rtlopez/esp-fc)（MIT）的非官方修改版，**新增 MSP DisplayPort OSD**，让 Betaflight Configurator **11.x** 能正确识别与配置。

上游（截至 2026-11-27 的 master `cd540da`）没有任何 OSD 实现，也没有 MSP DisplayPort。本仓库补上了这一块。

## 这个版本做了什么

- **MSP DisplayPort OSD**：`CMD_DISPLAYPORT(182)` 全套子命令（HEARTBEAT / RELEASE / CLEAR / WRITE / DRAW），SD 30×16、30×13 与 HD 53×20 画布，闪烁、diff 发送、字节预算控制。
- **配置器 11.x 兼容**：`MSP_BUILD_INFO` 上报 `USE_OSD_SD(16416)` / `USE_OSD_HD(16417)`，这是 11.x 显示 OSD 页签的前提；10.7 走另一套逻辑不看这些选项。
- **89 项元素表**：与 Betaflight 的 `osd_items_e` 顺序一致，勾选后可保存。早期自研版本只有 60 项，高序号元素勾了存不住。
- **渲染内容**：电压/电流/mAh/功率 W/累计 Wh/效率 mAh·km⁻¹、姿态、地平线、罗盘、回家箭头、计时器、警告、摇杆叠加、GPS 经纬度/速度/星数/HDOP、RF 链路（RSSI / LQ / dBm / SNR）、VTX 波段频道、DEBUG、G 力、相机框等。
- **CRSF 链路统计解析**：`InputCRSF::applyLinkStats()` 解析 `LINK_STATISTICS` 帧的上行 RSSI / LQ / SNR，写入 `ModelState::input`。
- **陀螺仪硬件 id 双向映射**：修正 ESPFC 枚举与 Betaflight 硬件号不一致导致的"选了 MPU6050 显示成 6500 类"。
- **OSD 只占用真 UART**：USB VCP 与软串口不能作为 MSP DisplayPort 出口，避免 CDC 被 OSD 帧淹没导致"一直转圈连不上"。
- **画布兜底**：`video_system` / 画布行列越界时回落到合法值，避免配置器 OSD 预览只剩一条横带。

## 支持的芯片与引脚

| 芯片 | 环境 | OSD 出口 | 说明 |
|---|---|---|---|
| ESP32-S3 | `esp32s3` | UART1 TX16 / RX15 | 配置器里显示为 UART2 |
| ESP32（经典） | `esp32` | UART1 GPIO33 / GPIO32 | 接收机走 UART2 17/16 |
| ESP32-C3 | `esp32c3` | UART1 GPIO7 / GPIO10 | 陀螺 I2C SCL6 / SDA8 |

OSD 口与接收机、GPS 各占一个 UART，互不冲突。详细接线见 `docs-osd/01`、`02`、`03`。

## 烧录（重点）

| 文件 | 地址 |
|---|---|
| `firmware/espfc_esp32s3_v5.13.bin` 等整包 | **0x0** |
| 纯 app（自行从 `.pio/build/<env>/firmware.bin` 取） | **0x10000** |

判定方法：文件 `0x8000` 处是 `aa 50 01 02` = 含分区表整包；是指针地址 = 纯 app。**0x8000 是分区表位置，不是 app 起点。**

## 构建

```bash
pio run -e esp32s3   # 或 esp32 / esp32c3
# 整包：.pio/build/<env>/firmware_0x00.bin（bootloader@0x0 + 分区表@0x8000 + boot_app0@0xe000 + app@0x10000）
# 纯 app：.pio/build/<env>/firmware.bin
```

## 文档

- `docs-osd/06-v5.12-v5.13-版本说明.md`：本版改动明细、元素能力对照、已知限制
- `docs-osd/OSD-MSP-DisplayPort-实现说明.md`：协议实现细节
- `docs-osd/README-OSD全量包.md`、`00`–`05`：全量包索引与各芯片接线
- `docs-osd/v5.13-sources.patch`：相对上游 `26a467b` 的全部源码改动

## 已知限制

- CPU 占用显示是真实测量值（`Espfc::update()` 整体计时），不是假数据。
- 元素表扩到 89 项使配置存储块变大，从旧版本升级时 NVS 配置可能被判尺寸不符并回落默认，需重设一次端口与 OSD 布局。
- 只对外宣称 1 个 OSD 配置档（内部只有一张位置表），避免配置器切档却写进同一张表。
- ICM-42670-P 已在固件侧支持，但 11.x 配置器的传感器表里没有该型号，只能回显 NONE。

## 许可与致谢

本仓库遵循上游 **MIT** 许可，`LICENSE` 保留原作者 rtlopez 的版权声明。OSD 部分为按 MSP 协议规范独立实现，未复制 Betaflight（GPLv3）源码。若在此基础继续修改并分发，请同样保留版权与许可声明。
