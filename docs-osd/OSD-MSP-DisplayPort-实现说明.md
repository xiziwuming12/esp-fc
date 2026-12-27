# ESPFC MSP DisplayPort OSD 移植说明（ESP32-S3）

## 1. 先看 Betaflight 是怎么做的

参考源码：`betaflight/src/main/io/displayport_msp.c`（commit 为当前 master 浅克隆）

它的全部秘密就三件事：

```c
static int output(displayPort_t *dp, uint8_t cmd, uint8_t *buf, int len)
{
    return mspSerialPush(displayPortSerial, cmd, buf, len, MSP_DIRECTION_REPLY, MSP_V1);
}
```

1. **通道**：复用飞控的 MSP 串口，以 `MSP_V1` 帧、方向为 `REPLY`（即 `$M>` 那一侧）单向推给图传。
2. **命令**：永远是 `MSP_DISPLAYPORT`（182），真正的动作放在 payload 第 0 字节（子命令）里：

| 子命令 | 值 | 含义 | payload |
|---|---:|---|---|
| `MSP_DP_HEARTBEAT` | 0 | 心跳，防止图传判定 OSD 掉线 | 无 |
| `MSP_DP_RELEASE` | 1 | 释放显示 | 无 |
| `MSP_DP_CLEAR_SCREEN` | 2 | 清屏 | 无 |
| `MSP_DP_WRITE_STRING` | 3 | **在 (row,col) 写一串字符** | row, col, attr, chars… |
| `MSP_DP_DRAW_SCREEN` | 4 | **触发重绘（把缓冲区刷到屏）** | 无 |
| `MSP_DP_OPTIONS` | 5 | 屏幕尺寸等选项（INAV/ArduPilot 用） | 见各自实现 |
| `MSP_DP_SYS` | 6 | 写系统图标 | row, col, 图标 ID |
| `MSP_DP_FONTCHAR_WRITE` | 7 | 写字体点阵（HD 图传传字库用） | addr + 点阵 |

3. **绘制节奏**：`osd` 任务每帧对所有元素调用 `writeString()`，最后 `drawScreen()` 发一次 4。图传收到 4 才真正刷新，所以「写字符串」可以攒着批量发。

帧格式（MSP v1，从 `msp_serial.c` 序列化逻辑反推）：

```
'$' 'M' '<' | size | cmd(182) | payload... | xor
                     ^ size, cmd, payload 全部按字节异或
```

## 2. 移植进 ESPFC 的方案

ESPFC 原本完全没有 OSD 层（`docs/setup.md` 自己写着 `OSD — Not implemented`），所以不是改几行，而是新增一个模块：

### 新增文件

`lib/Espfc/src/connect/osd_lite.hpp` / `osd_lite.cpp`

- 内部维护 16×30 的字符画布 `_chars` 和上一帧 `_sent`
- 每 1/8 秒渲染一次（`Utils::Timer::setRate(8)`），**只发变化的字符段**（行内首尾 diff 区间），总线上不会每帧狂刷 30×16 个字符
- 每 0.5 秒发一次 `MSP_DP_HEARTBEAT`
- 显示内容：`ESPF`/解锁状态、电压+电流+单片电压、油门百分比+失控标志、Roll/Pitch/Yaw、循环频率

### 挂载点（只动了三处）

1. `SerialManager.hpp`：加 `Connect::OsdLite _osd;`，构造时 `_osd(model)`
2. `SerialManager::begin()`：`if (i == ESPFC_OSD_PORT) _osd.begin(port);`
3. `SerialManager::update()`：`if (_current == ESPFC_OSD_PORT) { _osd.update(); processed = true; }`（同时短路掉该口的 MSP 解析，避免把地面站回复和 DP 帧混在一根线上）

### 开关方式

写进 `lib/Espfc/src/target/boards/lolin_s3_mini/config.h`（这样不用改 `platformio.ini` 的全局 build flags，避免触发整个 framework 重编）：

```c
// MSP DisplayPort OSD on UART1 (serial index 2 -> TX 16 / RX 15)
#define ESPFC_OSD 1
#define ESPFC_OSD_PORT 2
```

`ESPFC_OSD_PORT` 用的是 `SerialPort` 枚举值：S3 有 USB CDC 时 `0=USB, 1=UART0, 2=UART1, 3=UART2`。

## 3. 接线（S3 → 图传）

| 图传（DJI O3/O4、Walksnail、HDZero） | ESP32-S3 | 说明 |
|---|---|---|
| RX（图传收） | **GPIO16（UART1 TX）** | 单向输出 DP 帧，115200 8N1 |
| GND | GND | 必接 |
| 图传 5V/9V | 独立 BEC | 不要挂到飞控 3V3 |
| TX（图传发） | 可不接 | 本实现只推不收（不支持画布遥控/菜单回传） |

注意：
- 这根线**不再是 MSP 地面站口**，接上 configurator 会看到乱码（正常）；调试请用 USB CDC（`serial 0`）。
- 图传端要选 **MSP DisplayPort / "Canvas mode"**（DJI 叫 MSP OSD，Walksnail 叫 MSP DisplayPort），选 CRSF 或 SmartAudio 都不会有画面。

## 4. 已知限制

| 限制 | 说明 |
|---|---|
| 只显示 5 行固定字段 | 没有菜单、没有元素位置可配 |
| 16×30（SD 画布） | HD 图传（53×20）会按自己的缩放显示，位置会偏；要完美得改 `COLS/ROWS` 并重排坐标 |
| 无字体上传 | 没实现 `MSP_DP_FONTCHAR_WRITE`，依赖图传内置字库 |
| 不做 MSP 请求解析 | 图传发来的菜单操作会被忽略 |
| 刷新 8 Hz | 电压/电流数字会跳，肉眼可接受；想更快改 `_drawTimer.setRate()` |

如果后面要 UPS 到全系列：把 `ESPFC_OSD` / `ESPFC_OSD_PORT` 加到对应 `target/boards/<board>/config.h` 即可，代码是共用的。
