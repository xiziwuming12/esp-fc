# ESP-FC on ESP32-S3 —— 自制飞控接线与选型手册

> 固件版本：`rtlopez/esp-fc` master @ `26a467b`（2026-11-16），目标 `esp32s3`（board `lolin_s3_mini`）
> 适配配置软件：**Betaflight Configurator 10.10**（不要用 10.10 以上的新版，会连不上/参数回滚）
> 本机编译产物：`espfc_esp32s3_firmware_0x00.bin`，烧录地址 **0x0**

---

## 0. 一句话结论

ESP-FC 是「ESP32 版 Betaflight」，**支持 Quad X 和基础固定翼（AIRPLANE / FWING 舵机混控）+ 一个 PID profile**，没有 OSD/图传/3D。
所以选硬件时按「四轴 + ELRS 接收 + 4合1电调 + SPI 陀螺」这条最稳的路线走；固定翼可用 S3 的 5~8 路输出接舵机，别照搬 BF 高端机的豪华配置。

---

## 1. 系统架构

```
LiPo 2~6S ─┬─ 4in1 ESC (BLHeli_S/32) ── 4× 无刷电机
           │        └─ 信号线 → GPIO39/40/41/42 (DShot)
           └─ BEC 5V/2A ─┬─ ESP32-S3 DevKit 5V 引脚（板载 LDO → 3.3V）
                         ├─ 陀螺模块 (3V3)
                         ├─ ELRS 接收机 (5V)
                         └─ 蜂鸣器 (5V，经 NPN 驱动)
```

**供电红线**
- ESP32-S3 开 WiFi 时峰值电流可达 **350~500 mA**，加上陀螺、接收机、蜂鸣器，**BEC 至少 5V/2A**，别用 5V/1A 的小 BEC，会掉压重启（表现为「空中失控 / 反复重启」）。
- DevKit 板载 LDO（多数是 AMS1117-3.3 或 ME6211）**只够自己 + 陀螺**。若你外挂了气压计、磁罗盘、WS2812，建议**外置 3.3V/1A 的 DC-DC（如 TPS563201 模块）单独供 3V3**，把 DevKit 的 5V 当输入用。
- 所有模块**必须共地**（ESC 的 GND、BEC 的 GND、ESP32 的 GND、接收机 GND 接在同一颗星点上）。

---

## 2. 引脚总表（ESP32-S3 默认，来自 `target/boards/lolin_s3_mini/config.h`）

| 功能 | CLI 名称 | GPIO | 外围接什么 |
|---|---|---:|---|
| 电机 1（右前 CW） | `pin_output_0` | **39** | 4in1 ESC 信号 M1 |
| 电机 2（左前 CCW） | `pin_output_1` | **40** | M2 |
| 电机 3（右后 CCW） | `pin_output_2` | **41** | M3 |
| 电机 4（左后 CW） | `pin_output_3` | **42** | M4 |
| 陀螺 SPI SCK | `pin_spi_0_sck` | **12** | ICM42688 / MPU6000 SCL/SCK |
| 陀螺 SPI MOSI | `pin_spi_0_mosi` | **11** | SDI/SDA |
| 陀螺 SPI MISO | `pin_spi_0_miso` | **13** | SDO/ADO |
| 陀螺片选 | `pin_spi_cs_0` | **8** | CS（陀螺） |
| 气压计片选 | `pin_spi_cs_1` | **7** | CSB（BMP280/SPL06，用 SPI 时） |
| I2C SCL | `pin_i2c_scl` | **10** | 软 I2C：气压计/磁罗盘/OLED |
| I2C SDA | `pin_i2c_sda` | **9** | 同上 |
| UART0 TX / RX | `pin_serial_0_tx/_rx` | **43 / 44** | **空闲**（配置器显示 UART1），可接接收机/GPS |
| UART1 TX / RX | `pin_serial_1_tx/_rx` | **16 / 15** | **MSP + OSD DisplayPort 共用**（配置器显示 UART2） |
| UART2 TX / RX | `pin_serial_2_tx/_rx` | **18 / 17** | **空闲**（配置器显示 UART3），可接接收机/GPS |
| PPM 输入 | `pin_input_rx` | **6** | 只用 PPM 老接收机时接这里 |
| 蜂鸣器 | `pin_buzzer` | **5** | 经 NPN/MOS 驱动 5V 有源蜂鸣器 |
| 电压检测 ADC | `pin_input_adc_vbat` | **1** | 电池分压 100k/10k |
| 电流检测 ADC | `pin_input_adc_ibat` | **4** | ESC 电流信号 + RC |
| USB（原生） | — | 19 / 20 | DevKit 自带 USB-C（USB CDC） |

> **不能用的脚**：S3-WROOM 的 GPIO26~37 被 Flash/PSRAM 占用；GPIO0/3/45/46 是 strapping；GPIO43/44 是 UART0，接 USB 时别乱改。可安全重映射的富余脚：2、14、21、38、47、48 等。

---

## 3. 分模块接线（含外围电路）

### 3.1 SPI 陀螺（首推，4kHz 环）

**推荐 ICM-42688-P（SPI 版模块）**，其次 MPU-6000（SPI 版），再次 ICM-20602 / BMI160。

| 陀螺模块脚 | 接到 | 备注 |
|---|---|---|
| VCC | 3V3 | **一定 3.3V**，ICM42688 不耐 5V |
| GND | GND | 与 ESP32 共地 |
| SCL/SCK | GPIO12 | 走线 <5cm，串 33Ω 可选 |
| SDA/SDI | GPIO11 | |
| SDO/ADO | GPIO13 | |
| CS | GPIO8 | 单独片选，**别和气压计共用** |
| INT1 | 3V3（不需要） | ESPFC 不读中断，悬空即可 |

外围电路：
- 模块 VCC–GND 就近并 **100nF + 10µF**。
- SPI 线较长（>10cm）时，每根信号串 **33~100Ω** 阻尼电阻，SCK 可并 22pF 到地。
- 陀螺模块若为 GY-91/GY-521 这类「5V 输入带 LDO」的板子，`VCC` 接 5V 才会让板载 LDO 输出 3.3V；**但 SPI 信号仍按 3.3V 逻辑**（S3 是 3.3V IO，通常能识别）。若模块带电平转换/上拉，务必确认 SDO 不被拉到 5V。
- **I2C 陀螺（MPU6050）只建议练手**：软 I2C 最高 2kHz 环，实际 1kHz 左右，`ESPFC_GYRO_I2C_RATE_MAX 2000`。

### 3.2 气压计 / 磁罗盘

- **BMP280 / SPL06-001**：走 SPI 时把 CSB 接 **GPIO7**（`pin_spi_cs_1`），SCK/MOSI/MISO 与陀螺并联；走 I2C 时 SCL=10、SDA=9，地址 BMP280 0x76/0x77、SPL06 0x76。
- **QMC5883L / HMC5883L**：只能 I2C（GPIO10/9）。**必须外接 4.7kΩ 上拉到 3.3V**（很多模块已自带，确认一下）。
- I2C 走线长时加 100pF~1nF 对地滤波，SCL/SDA 各串 33Ω。

> ESPFC 的气压计只用于高度显示/记录，**不支持 AltHold**（作者 Todo 里还没做），别指望定高。

### 3.3 ELRS / CRSF 接收机（最实用的一条）

| 接收机 | 接到 | 说明 |
|---|---|---|
| 5V | BEC 5V | ELRS 接收机吃 5V，别接 3V3 |
| GND | GND | |
| TX（接收机发） | **GPIO17**（`pin_serial_2_rx`） | CRSF 是串口，交叉接 |
| RX（接收机收） | **GPIO18**（`pin_serial_2_tx`） | 遥测回传用 |
| CH5 等 | 不需要 | 通道走 CRSF 协议 |

配置步骤（Betaflight Configurator）：
1. `Ports` 页 UART3（对应 serial_2）勾选 **Serial RX**。
2. `Receiver` 页：Receiver mode = `Serial`，Provider = `CRSF`。
3. 先在地面用 `status` 看 `input: xx Hz`，有数说明协议通了。

**没有 ELRS 模块？** ESPFC 自带 **ESP-NOW 接收机**：用另一块 ESP32 当发射端（`espnow-rclink`），`Receiver mode` 选 `SPI Rx`，无需接线，仅需两块板同 WiFi 信道。适合室内/近距离测试。

### 3.4 4合1 电调（DShot）

| ESC | 接到 |
|---|---|
| 信号 M1~M4 | GPIO39、40、41、42 |
| GND | 共地（**必须**，否则 DShot 误码） |
| 5V（若 ESC 带 BEC） | 可给 ESP32 5V（二选一，别和外部 BEC 并联） |

- 协议在 `Motors` 页选 **DSHOT300**（首选）/ DSHOT150（老 ESC）。ESPFC `ESPFC_DSHOT_TELEMETRY` 已开启，支持双向 DShot 遥测（转速滤波 RPM filter 要用到）。
- **不要用 PWM 模式带四轴**：PWM 只到 480Hz，且要单独做油门行程校准（步骤见官方 setup.md）。
- 电机转向：**不要靠软件反转**，直接对调电机与 ESC 的三根相线（ESPFC 的 "Motor direction is reversed" 只是告诉飞控方向，不反转硬件）。

### 3.5 蜂鸣器驱动电路（GPIO5）

```
GPIO5 ──1kΩ──┬── 2N3904 / 2N7002 栅极(B/G)
             │
           10kΩ 下拉到 GND
BEC 5V ── 有源蜂鸣器 ── 集电极(D)，发射极(S) → GND
蜂鸣器两端并 1N4148（负极接 5V）
```

- 有源蜂鸣器（自带振荡）最省事；无源的要 PWM 音频。
- 若用**低电平触发**的模块，CLI 里 `set pin_buzzer_invert 1`。
- 电流 >100mA 的蜂鸣器换 AO3400 / SI2302。

### 3.6 电压检测（GPIO1，ADC1_CH0）

```
VBAT ──10kΩ──┬──1kΩ── GND
             │
             ├──100nF── GND
             └── GPIO1
```
- **固定阻值：10 kΩ / 1 kΩ（11:1）**，6S 25.2 V → 2.29 V，落在 ADC 线性区（≤2.8 V）。
  选 10k/1k 而不是 100k/10k：Thevenin 阻抗只有 909 Ω，ADC 采样误差小；漏电流 2.3 mA 可忽略。
- **免校准的固定参数**（源码 `VBatConfig`：`scale` 是 uint8，最大 255）：
  ```
  set vbat_source ADC
  set vbat_scale 110     # = 分压比×10
  set vbat_mul 1         # 默认是 1，必须改成 1
  set vbat_div 1         # 默认是 10，不改会再乘 0.1，读数只有 1/10
  save
  ```
  固件公式：`Vbat = ADC电压 × (scale/10) × (mul/div)` = `ADC × 11 × 1/1` = 11 倍，1% 电阻误差 <1%，**不需要逐台校准**。
- 需要微调（比如电阻实测 11.3:1）：把 `vbat_mul / vbat_div` 当微调比例用，如 `mul 102 / div 100` → 11 × 1.02 = 11.22。
- **必须用 ADC1**（GPIO1~10）；ADC2 在 WiFi 开启时不可用。

### 3.7 电流检测（GPIO4）

- 4合1 ESC 一般有 `CURR` 模拟输出（典型 50mV/A 或 20mV/A）。高于 3.3V 的先分压；串 **1kΩ + 100nF** 到 GPIO4 构成 RC。
- 固件公式：`电流(A) = ADC电压(mV) × 10 / ibat_scale + ibat_offset / 1000`，与 Betaflight 的 `current_meter_scale`（单位 mV/10A）、`current_meter_offset`（单位 mA）同口径，BF 配置里的数值可以直接搬过来。
  - **50 mV/A、不加分压** → `set ibat_scale 500`（满量程约 66 A，5 寸机够用）
  - **50 mV/A、2:1 分压（20k/20k）** → `set ibat_scale 1000`（满量程约 132 A）
  - **20 mV/A** → `set ibat_scale 200`
  - **40 mV/A** → `set ibat_scale 400`（Betaflight 默认值）
  - 记得 `set ibat_source ADC`，静止时用 `set ibat_offset` 微调零漂（单位 mA，正加负减）
- 没有电流计就不接，功能禁用即可。

### 3.8 状态 LED / 按键

- `pin_led` 默认 **-1（未启用）**。要用 WS2812 就 `set pin_led 48`（S3 可用脚），注意 WS2812 需 5V 供电 + 3.3V 数据（一般能识别）。
- `pin_button` 默认 **-1**。想用 BOOT 键做解锁：`set pin_button 0`（GPIO0 是 strapping，开机时别按住）。

---

## 4. 硬件选型建议（务实派清单）

| 部件 | 首选 | 备选 | 说明 / 价位参考（淘宝散件，¥） |
|---|---|---|---|
| MCU 模块 | **ESP32-S3-WROOM-1 N4**（4MB Flash） | ESP32-S3 DevKitC-1 | 必须 ≥4MB Flash（分区表 `partitions_4M_nota` 占满 4MB）；**不需要 PSRAM**；¥20~35 |
| 陀螺 | **ICM-42688-P SPI 模块** | MPU-6000 SPI / ICM-20602 | 42688 噪声低、支持 4kHz；¥15~30（拆机件便宜） |
| 陀螺备选（便宜） | MPU-9250 + BMP280 二合一块（GY-91） | GY-521（MPU6050，仅 I2C） | GY-91 自带 5V LDO，SPI 走线要短；¥15~25 |
| 气压计 | BMP280 / SPL06-001 | — | ¥5~12 |
| 磁罗盘（可选） | QMC5883L | HMC5883L | ¥8~15 |
| 电调 | **BLHeli_S 4合1 20A/30A（支持 DShot300）** | BLHeli_32 45A | 别买纯 PWM 的旧款；¥60~150 |
| 接收机 | **ELRS 2.4G（RP1 / RP3 / BetaFPV Nano）** | ESP-NOW 双板方案 | CRSF 协议直连 UART2；¥50~90 |
| BEC | **5V/2A 同步整流 UBEC（MP1584EN 模块）** | 5V/3A UBEC | 一定看实测带载能力；¥6~15 |
| 蜂鸣器 | 5V 有源蜂鸣器 + 2N3904 | 无源 + PWM | ¥2~5 |
| 结构 | 5寸/3寸机架 + 分电板 | — | 先做台架，不装机 |

> 如果用 ESP32-S3 做飞控，**不要**买「S3 摄像头开发板」那种带 PSRAM/摄像头排线的板子，引脚被占死、且 USB 走线容易干扰 SPI。

---

## 5. 烧录与首次配置

**烧录（3 种方式，任选）**
1. `esptool.py --chip esp32s3 --port /dev/ttyACM0 --baud 921600 write_flash 0x0 espfc_esp32s3_firmware_0x00.bin`
2. 浏览器：<https://espressif.github.io/esptool-js/> → Connect → 选文件 → 地址 `0x0` → Program
3. PlatformIO：`pio run -e esp32s3 -t upload`（需完整工程）

进下载模式：**按住 BOOT(GPIO0) → 插 USB → 松开**。烧完按 RST。

**首次配置顺序**
1. Betaflight Configurator → Options：关闭 `Auto-Connect`、关闭 `Advanced CLI AutoComplete`、勾选 `Show all serial devices`。
2. CLI：`get pin` 核对引脚；`defaults` 恢复；改完 `save`。
3. 陀螺校准：机体水平放置 → Setup 页 `Calibrate Accelerometer`。
4. `Configuration` 页 PID loop 设 1kHz~2kHz（S3 建议 2kHz 起步，看 CPU Load <50%）。
5. `Motors` 页选 Quad X + DSHOT300，**拆桨**逐路试转，确认方向和顺序。
6. `Modes` 页设置 ARM / ANGLE / AIRMODE 通道。
7. 看 `stats` 命令，CPU 占用别超 60~70%。

**常用 CLI 改引脚示例**
```
set pin_spi_0_sck 12
set pin_spi_cs_0 8
set pin_serial_2_rx 17
set pin_output_0 39
save
```

---

## 6. 常见坑（血泪版）

| 现象 | 原因 / 解决 |
|---|---|
| 连不上 Configurator | 用了 BF Configurator 10.10+ 或没装 CH340/CDC 驱动；换 10.10 |
| 一开 WiFi 就重启 | BEC 带载不足 / 3.3V 电流不够；换 5V/2A + 外置 3.3V DC-DC |
| 陀螺识别不到 | 3.3V 供电不足、CS 接错、SPI 线太长；先 `status` 看 `devices:` |
| 电机乱转/抽搐 | 未共地、DShot 线太长、ESC 不支持该协议 |
| 空中掉电重启 | 电机反电动势拉垮 BEC；加 470µF 低 ESR 电容在 ESC 电源端 |
| 电压读数不准 | 分压电阻误差、没接 100nF；实测用万用表校准 scale |
| 姿态反向 | Configuration 页 Board orientation / Sensor Alignment 调，别改接线 |

---

## 7. 明确不支持的功能（别浪费钱）

OSD、图传控制、GPS 航点导航、AltHold 定高、3D 模式、多机架类型、Presets 预设、Adjustments。
（固定翼基础混控和舵机输出已支持：`wing airplane` / `wing fwing`。）
GPS 只有「串口读数据 + 记录」，配置只能用 CLI。

---

## 附录 A：ESP32（经典款）默认引脚

来源 `lib/Espfc/src/target/boards/lolin32/config.h`，与 S3 差异较大，换板务必核对。

| 功能 | CLI 名称 | GPIO |
|---|---|---:|
| 电机 1–4 | `pin_output_0`…`_3` | 27 / 25 / 4 / 12 |
| （可扩展到 8 路） | `pin_output_4`…`_7` | -1（默认未启用） |
| SPI SCK / MOSI / MISO | `pin_spi_0_sck` / `_mosi` / `_miso` | 18 / 23 / 19 |
| 陀螺 CS / 气压计 CS | `pin_spi_cs_0` / `pin_spi_cs_1` | 5 / 13 |
| I2C SCL / SDA | `pin_i2c_scl` / `pin_i2c_sda` | 22 / 21 |
| UART0 TX / RX | `pin_serial_0_tx/_rx` | 1 / 3 |
| UART1 TX / RX | `pin_serial_1_tx/_rx` | 33 / 32 |
| UART2 TX / RX（接收机） | `pin_serial_2_tx/_rx` | 17 / 16 |
| PPM 输入 | `pin_input_rx` | 35 |
| 蜂鸣器 | `pin_buzzer` | 26 |
| 状态 LED | `pin_led` | 2 |
| 电压检测 ADC | `pin_input_adc_vbat` | 36（ADC1_CH0） |
| 电流检测 ADC | `pin_input_adc_ibat` | 39（ADC1_CH3） |

> ESP32 经典款有 **8 路输出**（`ESPFC_OUTPUT_COUNT 8`），S3 默认只有 4 路；多轴/固定翼可以按需映射。
> 注意 GPIO 34–39 是**只输入**脚（不能做输出/上拉），GPIO 6–11 接 Flash，别用。

## 附录 B：两个固件烧录对照

| 目标 | 文件 | esptool chip | 烧录地址 | 进下载模式 |
|---|---|---|---|---|
| ESP32-S3 | `espfc_esp32s3_firmware_0x00.bin` | `esp32s3` | 0x0 | 按住 BOOT(GPIO0) 插 USB |
| ESP32 | `espfc_esp32_firmware_0x00.bin` | `esp32` | 0x0 | 按住 BOOT(GPIO0) 再上电 |

```
esptool.py --chip esp32s3 --port /dev/ttyACM0 --baud 921600 write_flash 0x0 espfc_esp32s3_firmware_0x00.bin
esptool.py --chip esp32  --port /dev/ttyUSB0 --baud 921600 write_flash 0x0 espfc_esp32_firmware_0x00.bin
```

---

*文档基于仓库 `docs/wiring.md`、`docs/setup.md`、`docs/cli.md` 与 `lib/Espfc/src/target/boards/lolin_s3_mini/config.h`、`target/boards/lolin32/config.h` 的实际默认值整理，引脚以固件默认值为准。*
