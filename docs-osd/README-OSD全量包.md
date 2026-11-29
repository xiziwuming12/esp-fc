# ESPFC ESP32-S3 OSD 全量包说明

本包是 `rtlopez/esp-fc`（MIT）在 ESP32-S3 上的编译产物，加上自研的 MSP DisplayPort OSD。
不含 Betaflight 源码，未引入 GPLv3 代码；OSD 全部为自实现，仅使用 BF 的**协议字段顺序**和**字库符号码值**。

仓库：`https://github.com/rtlopez/esp-fc` @ `26a467b8b83ef2625ea7c48a507d62ac172e7694`
工具链：PlatformIO Core 6.2.0 + `espressif32@7.1.3` + `framework-arduinoespressif32@4.20017.0`
构建：`pio run -e esp32s3`，Flash 4 MB，烧录地址 `0x0`（ESP32-S3，4 MB Flash）

> ⚠️ **v5.8 首版事故说明（必读，2026-11-25 追补）**
>
> v5.8 首次交付时，`espfc_esp32*_v5.8.bin` 被误存成**纯 app 镜像**（1,018,336 / 1,061,824 / 1,119,312 B）。
> 而此前 v1.0–v5.7 的每一个 bin 都是 **0x0 整包镜像**（文件 0x8000 处是分区表 `aa 50 …`），习惯上都是直接烧 `0x0`。
> 把纯 app 镜像烧到 `0x0`，等于用应用代码覆盖了 **bootloader + 分区表**，芯片复位后无法启动 → 表现为
> **上电后隔一会儿就 reboot、一开配置器就连不上/复位、只有按住 BOOT 进下载模式才正常**。
> **固件本身没有问题，是烧录地址错了。**
>
> 现已重新打包：`espfc_esp32s3_v5.8.bin` / `espfc_esp32_v5.8.bin` / `espfc_esp32c3_v5.8.bin`
> **恢复为 0x0 整包镜像**（含 bootloader + 分区表 + 新 app）。纯 app 版单独保留为
> `espfc_esp32*_v5.8_app_0x10000.bin`（只烧 `0x10000`，用于不擦 bootloader 的增量升级）。
> 误烧过的板子**重新烧新的 0x0 整包即可恢复**，不需要擦全片。

---

## 一、bin 一览

| 文件 | 大小 (B) | 说明 |
|---|---:|---|
| `espfc_esp32s3_firmware_0x00.bin` | 1,074,944 | 原始 ESPFC，无 OSD |
| `espfc_esp32s3_v1.0.bin` | 1,076,576 | 最小 OSD，固定 5 行文字 |
| `espfc_esp32s3_v1.2.bin` | 1,076,960 | 16 位 `osd_elements` 掩码，13 项可开关 |
| `espfc_esp32s3_v1.4.bin` | 1,077,728 | BF 兼容 `MSP_OSD_CONFIG(84/85/189)` + 32 元素位置表 |
| `espfc_esp32s3_v1.5.bin` | 1,077,552 | 60 元素、3 profile、地平线/罗盘/摇杆叠加（角度单位有 bug） |
| `espfc_esp32s3_v1.5.1.bin` | 1,079,584 | 修弧度/角度 bug（roll/pitch/航向/地平线） |
| `espfc_esp32s3_v1.6.bin` | 1,080,208 | BF 符号码 + 53×20 HD 画布 + 逐元素闪烁 + mAh 上电清零 |
| `espfc_esp32s3_v1.7.bin` | 1,080,224 | v1.6 基础上把 31 个默认元素位置重排为 53×20 布局 |
| `espfc_esp32s3_v1.8.bin` | 1,080,800 | MSP 协议补齐（2 计时器 / 20 警告 / 全字段 SET / 计时器按配置源运行与到点闪烁） |
| `espfc_esp32s3_v1.9.bin` | 1,080,944 | 审计修复（画布运行中切换生效、只发变化字符、警告状态每帧只算一次） |
| `espfc_esp32s3_v2.0.bin` | 1,081,104 | MSP 双向严格对齐 BF（写盘字段顺序、定时器写入、3 剖面、SET_OSD_CANVAS） |
| `espfc_esp32s3_v2.1.bin` | 1,081,024 | 发送侧对齐 BF（`$M>` 方向字节、单帧 ≤30 字符、左锚点、切画布先清屏） |
| `espfc_esp32s3_v2.2.bin` | 1,081,184 | 遥测量纲修正（GPS 地速 km/h、回家箭头按真方位 12 档） |
| `espfc_esp32s3_v2.3.bin` | 1,081,216 | UART1 专供 OSD（不再兼 MSP），OSD 更新不再被 RX_SERIAL 判定跳过，CLI 参数解开误绑 |
| `espfc_esp32s3_v2.4.bin` | 1,081,344 | 电量百分比修正、按实测帧间隔积分、计时器前缀随计时源 |
| `espfc_esp32s3_v2.5.bin` | 1,081,376 | 统计页写入不再污染位置表、电压小数位/高度单位/Roll-Pitch 前缀与 BF 对齐 |
| `espfc_esp32s3_v2.6.bin` | 1,081,904 | 摇杆叠加 7×5×3 字形 + 遥控模式映射、单位开关、里程积分、UART TX 保护 |
| `espfc_esp32s3_v2.7.bin` | 1,081,952 | 油门百分比修正（−1..1 全轴归一）、高度/升降率需气压计在线、机型名兜底 ESPFC |
| `espfc_esp32s3_v2.8.bin` | 1,081,984 | 修复「先标记后发送」导致 TX 缓冲不足时永久空洞 |
| `espfc_esp32s3_v2.9.bin` | 1,082,208 | 警告受 `osdWarnings` 位掩码控制（位序对齐 BF）、计时器支持精度位 |
| `espfc_esp32s3_v3.0.bin` | 1,082,288 | 换电池自动清零 mAh、剖面/布局/画布默认值复核通过 |
| `espfc_esp32s3_v3.1.bin` | 1,082,304 | OSD 口恢复 MSP 接收（此前 `processed=true` 吞掉图传回传的分辨率与配置查询） |
| `espfc_esp32s3_v3.2.bin` | 1,082,176 | 画布缓冲扩到 BF 上限 63×31（4K 图传画布不再被截断） |
| `espfc_esp32s3_v3.3.bin` | 1,082,176 | MSP+OSD 合并到 GPIO16/15，其余两口释放给接收机/GPS；修 v3.1 死分支 |
| `espfc_esp32s3_v3.4.bin` | 1,082,352 | LAST_ARMED 用上一架次、画布变更清屏重绘、OSD 配置改动 2 秒防抖后落盘 |
| `espfc_esp32s3_v3.5.bin` | 1,082,592 | 距离元素补 m/ft 单位后缀 |
| `espfc_esp32s3_v3.6.bin` | 1,082,672 | 航向源修正：GPS 对地航向优先，否则机头偏航 |
| `espfc_esp32s3_v3.7.bin` | 1,082,704 | 修「配置保存永不触发」，改为主循环轮询落盘 |
| `espfc_esp32s3_v3.8.bin` | 1,082,720 | 仅解锁关闭时写 flash，落地后下一次 disarm 再落盘 |
| `espfc_esp32s3_v3.9.bin` | 1,082,896 | 补 BF 风格 CLI 参数 osd_units / osd_video_system / osd_canvas_width / osd_canvas_height / osd_overlay_mode |
| `espfc_esp32s3_v4.0.bin` | 1,083,008 | 补齐 BF blink 语义：`osd_device_blink`（默认 on），关闭时 FC 按 2Hz/250ms 相位隐去元素 |
| `espfc_esp32s3_v4.1.bin` | 1,083,040 | 航向使用 GPS 对地航向前校验有效性，无效回退机头偏航 |
| `espfc_esp32s3_v4.2.bin` | 1,083,072 | OSD 口收到图传回推的 `MSP_DISPLAYPORT` 帧不再回 `$M!`；画布变更不再重复发两次 DP_CLEAR |
| `espfc_esp32s3_v4.3.bin` | 1,083,104 | 回家箭头改为相对机头（减 yaw）；飞行距离按架次清零，需 GPS home 有效 |
| `espfc_esp32s3_v4.4.bin` | 1,083,056 | 罗盘条改为 BF 的 16 扇区制（左边缘=机头、字母每 4 扇区、22.5°/格）；数值不再左补空格，严格从配置列开始** |
| `espfc_esp32s3_v4.5.bin` | 1,083,392 | 警告文案对齐 BF（`FAIL SAFE`/`RSSI LOW`/`LOW BATTERY`），无法解锁时显示具体原因位名（NOGYRO/ANGLE/THROTTLE/RXLOSS 等）** |
| `espfc_esp32s3_v4.6.bin` | 1,083,392 | mAh 后补 `m` 单位符（BF `%4d%c`）；MSP 写元素位置改为原样地址+范围检查，不再 `&0x7F` 误写** |
| `espfc_esp32s3_v4.7.bin` | 1,083,392 | 摇杆叠加 Mode 3/4 左右横轴互换已按 BF radioModes 修正；地平线侧边栏高度 11 行改回 BF 的 7 行（±3）** |
| `espfc_esp32s3_v4.8.bin` | 1,083,392 | MSP 自报 OSD 剖面数改为 1（原先谎报 3 个但只有一张位置表，切剖面会互相覆盖布局）** |
| `espfc_esp32s3_v4.9.bin` | 1,083,424 | 修卡顿——渲染 8→12 Hz，每帧 DP_WRITE 限 256 B，超出的差分顺延到下一帧，不再让 UART 挤占主循环** |
| `espfc_esp32s3_v5.0.bin` | 1,083,568 | 补齐 BF 闪烁规则——电池电压/平均电芯电压低电闪烁、GPS 卫星数不足或失锁闪烁、电量百分比按 BF 双条件闪烁** |
| `espfc_esp32s3_v5.1.bin` | 1,083,584 | LAST_ARMED 计时源改为上一架次时长（原来是累计在涨）；警告优先级改为解锁原因 > FAIL SAFE > RSSI > 低电，与 BF 一致** |
| `espfc_esp32s3_v5.2.bin` | 1,083,648 | 升降率改 BF 格式（小箭头+绝对值+单位/s）；航向数字补零三位（`045` 而非 `45`）** |
| `espfc_esp32s3_v5.3.bin` | 1,083,616 | 回家箭头改用 BF 的 16 扇区（22.5°/档）映射，原来 12 档套 16 箭头符号会整体转错角；到 home 点时显示 over-home 符号 |
| `espfc_esp32s3_v5.4.bin` | 1,083,632 | OSD 口不再受 Ports 页功能位影响——即使 functionMask 被清成 NONE，OSD 口的串口流仍会建立、波特率兜底 115200，避免图传全黑且无任何提示；同时完成 OSD 运行时调用链的二进制级验证 |
| **`espfc_esp32s3_v5.5.bin`** | **1,083,664** | **当前版本：MSP_FEATURE_CONFIG 回包补上 BF 的 FEATURE_OSD（bit 18）。此前 Betaflight Configurator 因这一位为空而根本不渲染 OSD 页签——固件里 OSD 一直在跑，界面上却看不见，这是"找不到 OSD"的真正原因** |
| **`espfc_esp32_v5.5.bin`** | **1,127,136** | **经典 ESP32 带 OSD 版（首版）：OSD 走 UART1（GPIO33 TX / GPIO32 RX），与 MSP 共口 115200 8N1；接收机保持 UART2（17/16）** |
| `espfc_esp32s3_v5.5.bin` | 1,083,664 | MSP_FEATURE_CONFIG 补上 BF 的 FEATURE_OSD（bit 18），配置器才开始渲染 OSD 页签 |
| `espfc_esp32_v5.5.bin` | 1,127,136 | 经典 ESP32 首版 OSD，UART1（33/32）与 MSP 共口 |
| `espfc_esp32c3_v5.5.bin` | 1,184,592 | C3 首版 OSD，UART1 改为 7/10，陀螺需走 I2C |
| **`espfc_esp32s3_v5.6.bin`** | **1,083,680** | **当前版本：对照 Betaflight 源码修三处——MSP_OSD_CONFIG 增发 OSD_DEVICE_DETECTED(bit5)（配置器据此判断设备在线、才允许编辑元素）；SD 画布行数按制式区分（NTSC 13 行 / PAL 16 行，原来一律 16 行）；MSP_SET_OSD_CONFIG 的 16 位字段判断改成 `remain() >= 2`，避免截断包把后续字段整体错位。同时删掉无效的 `feature_osd` CLI 参数** |
| **`espfc_esp32_v5.6.bin`** | **1,127,136** | **经典 ESP32 同上修复** |
| `espfc_esp32c3_v5.6.bin` | 1,184,624 | C3 同上修复 |
| **`espfc_esp32s3_v5.7.bin`** | **1,083,712** | **当前版本：代码级复查修正——setupCanvas() 也按制式区分 NTSC 13 行（此前只有 MSP_SET 路径区分，开机默认仍按 16 行）；send() 增加 len<=64 钳位，堵住校验位/发送长度越界写；CORE_TEMPERATURE 不再用气压计温度冒充 MCU 温度，标签改为 B（baro）；FLYMODE 补 AIR 状态（原来只有 ANGLE/ACRO）** |
| **`espfc_esp32_v5.7.bin`** | **1,127,152** | **经典 ESP32 同上修复** |
| **`espfc_esp32c3_v5.7.bin`** | **1,184,672** | **C3 同上修复** |
| **`espfc_esp32s3_v5.8.bin`** | **1,083,872** | **当前版本：修「端口页开 OSD 保存重启不生效」——配置器 11.x 的端口页 OSD 选项写的是 bit 17（BF 的 VTX_MSP），此前的 `SERIAL_FUNCTION` 枚举没有这一位、`sanitize()` 的 allowedMask 也不放行，写入后立刻被清掉再被存盘，所以永远存不住。v5.8 补上 `SERIAL_FUNCTION_MSP_DISPLAYPORT`、并入 allowedMask，并让 OSD 实际输出口跟随被标记的那个口（无标记才回落到编译期默认口）。同时修「OSD 画布塌成一条线」：`MSP_OSD_CANVAS` 增发合法性兜底（非法/过小画布按制式回落），`MSP_SET_OSD_CANVAS` 拒绝小于 20×8 的伪造画布** |
| **`espfc_esp32_v5.8.bin`** | **1,127,360** | **经典 ESP32 同上修复** |
| **`espfc_esp32c3_v5.8.bin`** | **1,184,848** | **C3 同上修复** |


其他芯片（无 OSD，纯 ESPFC）：`espfc_esp32s2`、`espfc_esp8266`；不带 `_v5.5` 后缀的 `espfc_esp32` / `espfc_esp32c3` 是不含 OSD 的原始固件。
ESP32-C6 不在 ESPFC 支持范围内（无 `TargetESP32c6.h`，Arduino-ESP32 2.0.17 也不支持）。

**建议烧 `espfc_esp32s3_v5.8.bin`（S3）/ `espfc_esp32_v5.8.bin`（经典 ESP32）/ `espfc_esp32c3_v5.8.bin`（C3）。**

### v5.8 新增说明：端口页 OSD 与画布

**为什么"端口页开 OSD、保存重启后不生效"**

Betaflight Configurator 11.x 的端口页里，OSD 那个外设写进 `functionMask` 的是 **bit 17**（BF 源码 `serial.h` 里叫 `FUNCTION_VTX_MSP`）。ESPFC 原有的 `SERIAL_FUNCTION` 枚举最大只到 bit 16，且 `Model.hpp::sanitize()` 的 `serialFunctionAllowedMask` 不放行 bit 17，于是：

```
配置器写入 functionMask(bit17) → _model.reload() → sanitize() 把 bit17 清 0
→ MSP_EEPROM_WRITE 存的是清过的 mask → 重启后端口页显示没开
```

v5.8 的改法：`SERIAL_FUNCTION_MSP_DISPLAYPORT = (1 << 17)` 补进枚举并加入 allowedMask；`SerialManager` 在 `begin()` 时扫描哪个口被标了 bit 17，就把它当 OSD 输出口（没有标记才回落到 `ESPFC_OSD_PORT`）。所以现在端口页里把 **UART2 设为 OSD** 才会真正生效。

**为什么"OSD 画布塌成一条线"**

配置器画布的行列只取 `MSP_OSD_CANVAS` 的两个字节。如果固件回了一个 1 或 0 的行数，配置器预览就只剩一行。v5.8 在两个方向都做了兜底：`MSP_OSD_CANVAS` 回包前校验，非法值按当前制式回落到 30×16 / 30×13 / 53×20；`MSP_SET_OSD_CANVAS` 拒绝 cols<20 或 rows<8 的伪造画布（并把制式跟着画布宽度修正，宽度 >30 才算 HD）。

### v5.5 新增说明：为什么之前配置器里没有 OSD 页签

Betaflight Configurator 显示 OSD 页签的条件是 **FEATURE 掩码里 `FEATURE_OSD`（bit 18）为 1**，而不是判断 `MSP_OSD_CONFIG` 有没有回包。ESPFC 的 feature 枚举里从来没有这一位（只有 RX_PPM/RX_SERIAL/SOFTSERIAL/GPS/TELEMETRY 等），所以配置器一直认为这架机没有 OSD，整页不渲染。

v5.5 在 `MspProcessor.cpp` 的 `MSP_FEATURE_CONFIG` 回包中，编译了 OSD 时把 `1<<18` 置上（`#ifdef ESPFC_OSD`），不改动 `ModelConfig.hpp` 这类被全工程引用的头文件。同时 CLI 新增 `feature_osd` 参数（bit 18）便于查看。

注意：这个位是**对外声明**，不落盘；`featureMask` 的存储与 sanitize 逻辑没变，所以不会因为升级这一版导致 EEPROM 校验失败或配置被重置。

---

## 二、V1.6 的 OSD 能力

### 输出

- 协议：MSP v1 `$M<`，命令号 `182`（MSP DisplayPort）
- 物理口：**芯片 UART1，GPIO16(TX) → 图传 RX，115200 8N1**，GND 共地
- 注意：配置器 Ports 页把这个口显示为 **UART2**（配置器会把端口 id 加 1 显示），别去改 UART1（那是 GPIO43/44）
- 刷新：8 Hz 全画布 diff，2 Hz 心跳
- 画布：HD（`osd_video_system 3`）自动 53×20；SD 为 30×16

### 元素（60 项，索引与 BF `osd_items_e` 同序）

真正会画的：

十字准星、人工地平线（9 段斜杠精灵 0x80–0x88，带 pitch 偏移）、地平线侧边条、罗盘条、回家箭头、
摇杆叠加左/右、机型名、飞行模式、剖面名（P1/P2/P3）、DISARMED、
主电压、单片电压、电量百分比、电流、mAh、油门、
计时器 1（解锁计时）/ 计时器 2（上电计时）、Roll / Pitch 角度、高度、升降率、数值航向、
GPS 星数 / 纬度 / 经度 / 地速 / 回家距离 / 飞行距离、飞控温度、警告横幅

画不出来（ESPFC 状态里没有数据源）：RSSI、LQ、LQ dBm、VTX 通道、ESC 温度/转速、G 力、DEBUG、
RC 通道条、相机框、效率、剩余时间估算、真实 home 方位。

### 闪烁（逐字符 attr，`BIT(6) = 0x40`）

| 元素 | 触发条件 |
|---|---|
`OSD_WARNINGS` | RX LOSS / FAILSAFE / BAT LOW / CANNOT ARM |
`OSD_MAH_DRAWN`、`OSD_MAIN_BATT_USAGE`、`OSD_REMAINING_TIME_ESTIMATE` | `osd_cap_alarm > 0` 且累计 mAh 达标 |
`OSD_ALTITUDE` | `osd_alt_alarm > 0`、已解锁、高度超标 |

---

## 三、烧录

1. 装 `esptool`（或直接用 PlatformIO/Flash Download Tool）
2. USB 接 S3 的**原生 USB**口（`ARDUINO_USB_CDC_ON_BOOT=1`，枚举成串口）
3. 需要下载模式时按住 BOOT 再点 RST
4. 擦除 + 烧写：

```bash
# 0x0 整包（推荐，含 bootloader + 分区表 + app；文件名不带 _app_ 后缀的都是这种）
esptool.py --chip esp32s3 --baud 921600 write_flash -z 0x0 espfc_esp32s3_v5.8.bin

# 只升级 app（保留板上已有 bootloader/分区表）
esptool.py --chip esp32s3 --baud 921600 write_flash -z 0x10000 espfc_esp32s3_v5.8_app_0x10000.bin
```

**烧录地址对照（别再混了）：**

| 芯片 | 0x0 整包 | bootloader 位置 | 纯 app 位置 |
|---|---|---|---|
| ESP32-S3 / S2 / C3 | ✅ 烧 `0x0` | `0x0` | `0x10000` |
| 经典 ESP32 | ✅ 烧 `0x0` | `0x1000` | `0x10000` |

判断一个 bin 是不是整包：文件 `0x8000` 偏移处若是 `aa 50 01 02` 开头，就是含分区表的整包；若是 `00 00 00 00` / 一串指针地址，就是纯 app。

5. 复位，`serial 0`（USB CDC）跑 MSP，接 Configurator

Flash 必须 4 MB（分区表 `partitions_4M_nota.csv`，app 上限 1.25 MB，当前占 82%）。

---

## 四、配置（CLI）

```
feature -OSD                    # 若不需要 OSD 可关（本版 OSD 由宏开启，默认开）
osd_profile 0                   # 三套布局，0..2
osd_elements 65535              # V1.2 遗留的位掩码，V1.6 不再看它
vbat_source ADC
vbat_scale 110                  # uint8，上限 255；11:1 分压（10k/1k）→ 110
ibat_source ADC
ibat_scale 200
save
```

**注意**：`ModelConfig` 结构变过（V1.2 / V1.4 各一次），字段 `size` 与 EEPROM 记录不符会自动回默认值。
V1.6 之后结构稳定，只需重配一次 PID / 分压 / 协议。

---

## 五、调参器兼容

- `MSP_API_VERSION` 报 `1.48`
- `MSP_OSD_CONFIG` 返回 flags `0x01 | 0x40`（OSD 支持 + MSP DisplayPort 设备）
- `MSP_OSD_CANVAS` 返回真实画布（53×20 / 30×16）
- OSD 页可读、可拖、可写（`MSP_SET_OSD_CONFIG` 支持 `addr=0xFF` 通用设置与 `addr=0..59` 单元素）

v1.8 起：计时器报 2 个（与 BF `OSD_TIMER_COUNT` 一致）、警告报 20 个、通用设置分支全字段解析、配置器可直接切 profile。

勾选未实现的元素不会报错、不影响其他元素，只是屏幕上不出现。取消勾选已实现元素会立即消失。

---

## 六、已知短板

1. 地平线是字符精灵近似，没有 BF 的 `ah_max_pitch/ah_max_roll` 可调项
2. 回家箭头固定朝北（ESPFC 不保存 home 方位角）
3. mAh 只在**上电**清零，换电池请断电重上电
4. 默认位置表已按 53×20 重排（v1.7），烧写前请 `erase_flash` 或 CLI 执行 `defaults` 才能生效
5. 没实现 `MSP_DP_FONTCHAR_WRITE`（子命令 7），用不了自定义字库

---

## 七、改了哪些源码

```
lib/Espfc/src/Connect/OsdDefs.hpp        # 60 项元素枚举 + 位置编码 + 3 profile 标志
lib/Espfc/src/Connect/OsdSymbols.hpp     # BF 字库符号码常量（只有码值）
lib/Espfc/src/Connect/OsdLite.hpp/.cpp   # 渲染器：画布、地平线、罗盘、闪烁、diff 发送
lib/Espfc/src/Connect/MspProcessor.cpp   # MSP_OSD_CONFIG(84) / SET(85) / CANVAS(189)
lib/Espfc/src/Connect/Cli.cpp            # osd_elements、osd_profile 参数
lib/Espfc/src/ModelConfig.hpp            # OSD 字段 + osdPositions[60] + 默认位置
lib/Espfc/src/Target/TargetESP32s3.h     # ESPFC_OSD 1 / ESPFC_OSD_PORT 2
```


### 串口编号说明（重要）

内部 `SerialPort` 枚举里 USB 占 0，所以索引与目标宏名不是一一对应：

| `serial[]` 索引 | 枚举 | 实际引脚 | 默认功能 |
|---|---|---|---|
| 0 | `SERIAL_USB` | USB CDC | MSP |
| 1 | `SERIAL_UART_0` | TX 43 / RX 44 | MSP |
| 2 | `SERIAL_UART_1` | TX 16 / RX 15 | **OSD（已改为 NONE，专供）** |
| 3 | `SERIAL_UART_2` | TX 18 / RX 17 | RX_SERIAL（接收机） |

CLI 改引脚时按“扣掉 USB 后的连续编号”索引：`pin_serial_0_*` 改的是 TX43/44，想要改 TX16/15 要用 `pin_serial_1_*`。


---

## 版本追加：v5.12 / v5.13（2026-11-29）

三颗 OSD 芯片到 v5.13 已内容一致，详见 `06-v5.12-v5.13-版本说明.md`。

| 芯片 | 最新整包 | 大小 | md5 | 烧录地址 |
|---|---|---|---|---|
| ESP32-S3 | `espfc_esp32s3_v5.13.bin` | 1,085,104 B | `d18bbc808c774c7f8ba62dbfbcb147fd` | 0x0 |
| ESP32（经典） | `espfc_esp32_v5.13.bin` | 1,128,592 B | `89de3898b40dd1987679714a501fe266` | 0x0 |
| ESP32-C3 | `espfc_esp32c3_v5.13.bin` | 1,186,384 B | `3a1bf3fa24e7f7544d39afe09f41901b` | 0x0 |

要点：OSD 元素表扩到 89 项（勾选保存生效）、陀螺仪 BF 硬件 id 双向映射（MPU6050 不再显示成 6500 类）、CRSF 链路统计真解析（RSSI/LQ/dBm/SNR 有真实数据）、13 个原空白元素补上数值（功率/Wh/效率/VTX 频道/DEBUG/飞手名/G 力/上下箭头/相机框）。

注意：元素表变大会让 `ModelConfig` 存储块变大，旧配置可能被判 `BAD_SIZE` 回落默认，端口与 OSD 布局需重设一次。
