# ESP32-C6 试编监控报告（独立于 b32c3-monitor.md）

## 环境与纪律
- 仓库：`/home/user/Doubao/chats/38454197506274818/esp-fc`，HEAD `822cd2d`（三目标 c3/s3/esp32 已全绿收工，本轮只盯 C6）。
- 脚本：`/home/user/Doubao/chats/38454197506274818/c6build.sh`（内部 `cd esp-fc`；日志 `LOG=/home/user/Doubao/chats/38454197506274818/c6build.log`，绝对路径）。
- 每轮 `timeout 1500 pio run -e esp32c6`，最多 40 轮；成功判定 `.pio/build/esp32c6/firmware.bin` 存在 → 写 `=== c6 DONE` 退出；rc 既非 124/143 也非 0 → 写 `=== c6 STOPPED on real error rc=N` 退出。rc=124 timeout、143 SIGTERM 均算"被打断"，继续。
- 平台：pioarduino 55.03.31（Arduino core 3.3.0 + idf5.5 + riscv 14.2）；board `esp32-c6-devkitc-1`；build_flags 含 `-DESP32C6 -DESPFC_BT -DESPFC_OTA -DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1`。
- `platformio.ini`：全局 `lib_ldf_mode = chain+`（行15）；`[env:esp32c6]` 内当前为 `lib_ldf_mode = chain`（行206，用户已由 deep 降级以规避 CmsisDsp；deep 曾用于修 `WiFiGeneric.h:44 Network.h` 缺头，现 chain 下 Network 可能再次掉出图，见下方"当前重点盯防"）。**不要去改 ini**。
- C6 未提交改动（只读记录，不 commit/push）：`?? TargetESP32c6.h`；M：Target.h、EscDriver.hpp、Platform.hpp、EscDriverEsp32.cpp/.hpp、EscDriverEsp32c3.cpp/.hpp、EscDriver.cpp、betaflight/platform.h、platformio.ini。
- 纪律：不改源码/ini/引脚/分支、不 commit、不 push、零对外发布；问题只记录到本文件，每条带时间戳与 HEAD。

## 真错三类预判（见到 error 时优先归类）
1. core 2.0.17 → 3.x API 变化：WiFi/Network/NimBLE/ledc/rmt 签名或枚举改名。
2. C6 RMT/LEDC 通道数量与编号差异：C6 仅 2 个 RMT TX、8 个 LEDC，GPIO 上限低。
3. DShot 位翻转：沿用 C3 `GPIO.out_w1ts` 写法，C6 新版 GPIO 外设 w1ts/w1tc 偏移与位宽可能不同；报错需单独摘出 `out_w1ts` / `out_w1tc` / `GPIO_OUT_W1TS_REG` 行点名。

## 时间线（每轮判定）
| 时间 | HEAD | objs | 脚本/pio | 日志阶段 | 判定/动作 |
|------|------|------|----------|----------|-----------|
| 21:16:09 | 822cd2d | 4 | 脚本 3313 / timeout 3319 / pio 3320 | Network 库：编 NetworkManager.cpp / NetworkServer.cpp（其余 Network .o 已 from cache） | 无 error/undefined reference/collect2；无 DONE/STOPPED。继续等待 |
| 21:35:22 | 822cd2d | 10 | attempt 1 结束 rc=124（timeout 1500s），脚本自动起 attempt 2，新 pio 4226/4227 | WiFi 段（WiFiGeneric/Multi/STA/Scan） | rc=124 属被打断，继续；无真错 |
| 22:00:22 | 822cd2d | 21 | attempt 2 结束 rc=124（timeout 1500s），脚本自动起 attempt 3，新 pio 4938/4939 | WiFi → WifiEspNow → espnow-rclink → SPI | rc=124 属被打断，继续；无真错 |
| 22:01:52 | 822cd2d | 23 | attempt 3 结束 rc=1，`=== c6 STOPPED on real error rc=1`；脚本/pio 均已退出 | 编 `lib76a/CmsisDsp/.../arm_const_structs.c.o`、`arm_common_tables.c.o` 失败 | **历史真错，已被用户处置**：用户把 `[env:esp32c6]` 的 `lib_ldf_mode` 从 `deep` 降到 `chain`（规避 deep 扫入 RP2040 专用 CmsisDsp），清掉 `.pio/build/esp32c6` 后 22:08:14 重建。本条不再当新错报 |

## 真错记录（22:13:06 回填，HEAD 822cd2d）
### 报错原文（attempt 3 段，`c6build.log` 行 135–167）
```
Compiling .pio/build/esp32c6/lib76a/CmsisDsp/Source/CommonTables/arm_common_tables.c.o
Compiling .pio/build/esp32c6/lib76a/CmsisDsp/Source/CommonTables/arm_const_structs.c.o
In file included from lib/CmsisDsp/Source/CommonTables/arm_const_structs.c:31:
lib/CmsisDsp/Include/arm_math_types.h:126:10: fatal error: cmsis_compiler.h: No such file or directory
  126 | #include "cmsis_compiler.h"
      |          ^~~~~~~~~~~~~~~~~~
compilation terminated.
In file included from lib/CmsisDsp/Source/CommonTables/arm_common_tables.c:30:
lib/CmsisDsp/Include/arm_math_types.h:126:10: fatal error: cmsis_compiler.h: No such file or directory
  126 | #include "cmsis_compiler.h"
      |          ^~~~~~~~~~~~~~~~~~
compilation terminated.
*** [.pio/build/esp32c6/lib76a/CmsisDsp/Source/CommonTables/arm_const_structs.c.o] Error 1
*** [.pio/build/esp32c6/lib76a/CmsisDsp/Source/CommonTables/arm_common_tables.c.o] Error 1
========================= [FAILED] Took 84.59 seconds =========================
==================== 1 failed, 0 succeeded in 00:01:24.590 ====================
=== c6 attempt 3 end 22:01:52 rc=1 objs=23
=== c6 STOPPED on real error rc=1
```

### 归因判断（对照三类预判）
- **不属于** ① core 2.0.17→3.x API 变化（WiFi/Network/NimBLE/ledc/rmt 签名/枚举改名）：WiFi/STA/Scan/EspNow/SPI 段均已编过，未在这些头文件上报错。
- **不属于** ② C6 RMT/LEDC 通道数量/编号差异：报错在第三方库 CMSIS-DSP 的 CommonTables 纯 C 表，尚未进入 Espfc/Hal 的 RMT/LEDC 驱动代码。
- **不属于** ③ DShot 位翻转 / `out_w1ts`/`out_w1tc`/`GPIO_OUT_W1TS_REG`：编译错误发生在 app 驱动之前，日志里没有任何 GPIO 寄存器相关行。
- **实际归类：依赖误纳入 + 缺 CMSIS Core 头。**
  - `lib/CmsisDsp`（CMSIS-DSP 1.18.0）本是 RP2040 专用：仓库内唯一 `#include <arm_math.h>` 来自 `lib/Hal/src/RP2040/Fft.cpp`。
  - CmsisDsp 的 `arm_math_types.h:126` 依赖 CMSIS Core 头 `cmsis_compiler.h`；该头在 RP2350 env 由 pico-sdk CMSIS stub 提供（`platformio.ini` 行269 的 `-I .../pico-sdk/src/rp2_common/cmsis/stub/CMSIS/Core/Include`），该 include 路径只存在于 rp2350 env，`[env:esp32c6]` 没有。
  - 已核验：`framework-arduinoespressif32`、`framework-arduinoespressif32-libs`、`toolchain-riscv32-esp` 内均**没有** `cmsis_compiler.h`；仓库 `lib/` 内也没有。
  - 旧三目标（c3/s3/esp32）build 目录里**零** CmsisDsp `.o`，未触发此问题。
- **处置状态（用户已自行规避，22:08:14 重建）**：用户将 `[env:esp32c6]` 的 `lib_ldf_mode` 由 `deep` 改为 `chain`（理由：deep 会把只有 RP2040 用的 CmsisDsp 扫进来），并 `rm -rf .pio/build/esp32c6` 后重启脚本（新脚本 PID 5317 / timeout 5323 / pio 5324，PPID 5314 孤儿化到 init）。干净重建日志打印 `LDF Modes: Finder ~ chain`，未再编译 CmsisDsp。本条作为已解决历史记录，不再当新错报。本监控侧未自行改 ini/源码/引脚/分支，未 commit/push。

| 22:22:39 | 822cd2d | 35 | 干净重建 attempt 1（22:08:14 起）进程被外部周期性杀掉，脚本/pio 均消失，**未写** attempt end rc 行、无 FAILED/SUCCEEDED/STOPPED/DONE；末行停在 NimBLERemoteCharacteristic.cpp.o | 容器周期性杀进程，属被打断，非真错。已快照 `esp-fc/c6.killed.222254.log`，无残留 pio/scons，重拉脚本 703 / timeout 710 / pio 711，靠 .o 缓存续编 |

| 22:30:14 | 822cd2d | 41 | 脚本 bash 703 已被容器杀掉（timeout 710 被孤儿化到 init，PPID=1），pio 711 + scons 730 仍在跑（编 NimBLEServer/Service）。**脚本实例 0、pio 1**：不并发重拉以免两个 pio 抢 build 目录；等当前孤儿 pio 退出后再重拉脚本 | 非真错，继续观察 |

| 22:36:47 | 822cd2d | 46 | 出现游离实例：上一轮孤儿 scons 1859（PPID=1，父 pio 已死）与新脚本 2117 / timeout 2124 / pio 2125 / scons 2131 并存，两个 scons 抢同一 build 目录。已杀游离树 1859 及其子 sh 2134/2175、孤儿编译器 2136/2137/2176/2177；保留活树 2117→2124→2125→2131。现为一脚本一 pio | 容器杀父进程后残留子进程所致，非真错 |

| 22:40:40 | 822cd2d | 76 | 再次出现游离：孤儿 scons 2131 与新脚本 2496 / timeout 2503 / pio 2504 / scons 2522 并存。已清游离树 2131（子 sh 2601/2681、ccache 2602/2682、cc1 2685/2686）；保留活树 2496→2503→2504→2522。新轮已在编 `libb23/Network/NetworkClient.cpp.o`、`NetworkEvents.cpp.o`——chain 下 Network 库实际仍进了图，暂未出现 Network.h 缺失 | 非真错；继续盯 Network.h / main.cpp 段 |

| 22:56:07 | 822cd2d | 76 | 第三次游离：孤儿 scons 2522 与新脚本 3749 / timeout 3758 / pio 3759 / scons 3790 并存（新启动命令带 `-j 4`）。已清游离树 2522（子 sh 3668/3673、ccache 3669/3674、cc1plus 3671/3676）；保留活树 3749→3758→3759→3790。当前重新扫描依赖图阶段 | 非真错；继续盯 Network.h / main.cpp |

### 当前重点盯防（chain 模式下的预判）
- 现状依赖图只链到 `espnow-rclink / NimBLE-Arduino / Espfc / Hal`，**WiFi、Network 都不在图里**（deep 那轮 libb23/Network/*、lib031/WiFi/* 是在编的）。`chain` 比 `chain+` 更弱，而 core 3.x 的 `WiFi.h` 内部 `#include "Network.h"` 属 Network 库。
- 预判：编到 `src/main.cpp` 或 WebServer/WiFi 相关单元时，可能再次冒出 `WiFiGeneric.h:44 fatal error: Network.h: No such file or directory` 或同类 `Network.h` 缺失。一旦出现，立刻全文上报，归因记为"**LDF 从 deep 降到 chain 后 Network 库没进依赖图**"，供用户决定：改回 deep + `lib_ignore = CmsisDsp`，或给 c6 显式 `lib_deps = Network`。监控侧不动 ini。

## 最终状态（22:58:02 交接，HEAD 822cd2d）
- 活树：脚本 3749 / timeout 3758 / pio 3759 / scons 3790（命令带 `-j 4`），objs=74，单脚本单 pio，无残留游离进程。
- 尚未出包：`firmware.bin` 不存在；当前轮（22:55:25 起）在编 `lib031/WiFi/AP.cpp.o / STA.cpp.o / WiFi.cpp.o / WiFiAP.cpp.o`，Network/WiFi 均已进图，**未再现** `Network.h` 缺失。
- 日志中唯一真错仍为行174 CmsisDsp `cmsis_compiler.h`（已被用户降级 LDF 到 chain 规避，历史记录）；后续各轮均为容器周期性杀父进程导致的孤儿/打断，已逐轮清理游离树，无 `error:` / `undefined reference` / `collect2`。
- 取证清单未回填（未出包）：RAM/Flash 原文、esptool image_info、strings 三计数、版本串、bin 字节数+sha256、nm 符号。

## 取证（出包后回填）
- 待出包：`RAM:`/`Flash:` 原文、esptool image_info（flash size/segment 数/app 段大小）、strings 三计数、版本串实测（预期 `v6.0-allinone-beta5-bt`）、bin 字节数 + 完整 sha256、可选 riscv32-esp-elf-nm 查 `InputMsp::setChannels`/`OtaServer`。

---

# 出包成功（12-15 00:06，branch osd-rx-cli）

本轮从 23:39 的失败点往下连续改，一共三处真错，改完即编，最后一次 `[SUCCESS] Took 415.04s`，`firmware.bin` 已回拷。

| 时间 | 报错原文（截取） | 归因 | 改法 |
|---|---|---|---|
| 23:39 | `RgbLed.cpp:33:22: error: 'I2S_MCLK_MULTIPLE_DEFAULT' was not declared` | core3/IDF5 删掉了这个默认值枚举 | C6 分支改用 `I2S_MCLK_MULTIPLE_384`（IDF 文档里 16bit 的等价默认值），其它芯片保持原样 |
| 23:39 | `Serial.cpp:200:17: error: 'USB_DP_GPIO_NUM' was not declared` | C6 头文件只留 `USB_INT_PHY0_DP_GPIO_NUM`（GPIO13 = USB D+） | 抽一个 `usbDpPin` 常量，C6 取 `USB_INT_PHY0_DP_GPIO_NUM`，其余不变 |
| 23:43 | `esp_twi.cpp:50/52/53/55: error: 'GPIO' was not declared in this scope` | 软 I2C 走的是老 `GPIO` 结构体分支（C6 只有寄存器宏） | 新增 `#elif defined(ESP32C6)` 分支，用 `REG_WRITE(GPIO_ENABLE_W1TS/W1TC_REG)`、`REG_WRITE(GPIO_OUT_W1TC_REG)`、`REG_READ(GPIO_IN_REG)` |
| 23:44 | `esp_twi.cpp:26:10: fatal error: soc/cpu.h: No such file or directory` | C6 没有 `soc/cpu.h`（那是 C3 的 xtensa 遗留路径） | 拆开 include：C3 仍引 `soc/cpu.h`；C6 引 `esp_cpu.h` + `soc/gpio_reg.h` + `soc/soc.h` |
| 23:46 | `esp_twi.cpp:196: __asm__ "esync; rsr %0,ccount"` 在 RISC-V 上不成立 | 周期计数走 xtensa 分支 | 新增 C6 分支返回 `esp_cpu_get_cycle_count()`（IDF5 的新名字） |
| 23:52 | 链接成功，但 `Error: The program size (1775588 bytes) is greater than maximum allowed (1572864 bytes)`，`Flash 112.9%` | 镜像 1.70MB，4MB 的 OTA 槽只有 1.5MB；board json 里 `esp32-c6-devkitc-1` 是 **8MB** 板 | 新加 `partitions_8M_ota.csv`（app0/app1 各 3MB，spiffs 1.875MB），`[env:esp32c6]` 改用它；仍保留双 OTA 槽 |

## 产物与取证
- `esp-fc/.pio/build/esp32c6/firmware.bin`：1,859,984 字节，sha256 `7f2fca15041dc89feed70645bfd27c3ad2e5bf1a7297c14c713d53c61fe3e7a4`
- `firmware_0x00.bin`（bootloader+分区表+app 合并的整片镜像）：1,925,520 字节，烧写偏移 0x0
- `firmware.elf` / `firmware.map` / `partitions.bin` 一并回拷
- 资源占用原文：`RAM: 30.9% (used 101112 bytes from 327680 bytes)`，`Flash: 56.4% (used 1775588 bytes from 3145728 bytes)`
- 镜像头（esptool v5.1.0 image-info）：Chip ID 13 (ESP32-C6)，Flash size 8MB，80m，5 segments
- 分区表实测：`app0 0x010000/0x300000`，`app1 0x310000/0x300000`，`spiffs 0x610000/0x1E0000`，`coredump 0x7F0000/0x10000`
- 版本串（strings）：`v6.0-allinone-beta5-bt`，另见 `OTA AP: ESPFC-AIO-OTA  http://192.168.4.1`
- 符号（riscv32-esp-elf-nm）：NimBLE 相关 48 个、`OtaServer` 5 个、dshot 5 个 —— 蓝牙与浏览器 OTA 代码确实链进去了

## 需上板验证（不能靠编译判断）
1. **DShot 时序**：C6 复用 C3 的定时器位翻转驱动，`ESC_OUT_SET/CLR` 换成寄存器宏后时序只做了等价替换，没上板量过；`ESC_TIMER_DIVIDER`/`dshotDelay` 的常数是按 C3 推的。
2. **引脚全表**：`TargetESP32c6.h` 里的输出 0-4（GPIO0-3、11）、串口 16/17、软串口 6/7 只是"避开 strapping 4/5/8/9/15、USB 12/13、flash 24-30"的第一版，不是验证过的板级布局。
3. **USB CDC 重枚举**：C6 的 D+ 取 GPIO13，`SerialUsb::reenumerate()` 的拉低-延时-放开是否真能让主机重新枚举，得插电脑看。
4. **软 I2C 时钟拉伸计数**：`esp_cpu_get_cycle_count()` 的计数单位与 xtensa ccount 不同，`esp_twi_getDelay` 那份 160MHz 常数表对 C6 没校过，I2C 速率可能偏。
5. **8MB flash 前提**：分区表按 8MB 排，如果手上的 C6 模组是 4MB（WROOM-1-N4），烧进去会越界，需换成缩水功能或单 app 布局 —— 这条要人拍。
6. **RgbLed**：C6 的 I2S 旧驱动仍可用但已被 IDF 标弃用，`I2S_MCLK_MULTIPLE_384` 是否产生正确的 WS2812 时序未验证。

---

# 改回 4MB（12-15 20:20~21:00，HEAD b5f4f54）

用户拍板 C6 用 **4MB** 模组，8MB 那套作废。

## 环境改动（已 commit）
- `[env:esp32c6]`：`board_build.flash_size = 4MB`、`board_upload.flash_size = 4MB`、`board_build.partitions = partitions_4M_ota.csv`（app0/app1 各 0x180000 = 1.5MB，spiffs 0x0E0000）。
- 删除 `partitions_8M_ota.csv`，删除 `bin/pio_ccache.py` 及 `post:` 钩子（本容器没 `/usr/bin/ccache`，钩子会让所有编译以 `exec: /usr/bin/ccache: not found` 失败）。
- 其它 env（esp32/c3/s3/s2/8266/rp2040/rp2350）一字未动。

## 三组实测（同一套 C6 源码，只有裁剪不同；1.5MB 槽 = 1,572,864 B）

| 组 | 配置 | app bin | ELF(text+data) | 占 1.5MB 槽 | 结论 |
|---|---|---:|---:|---:|---|
| ① 完整 | BT + OTA（仓库现状） | 1,859,984 | 1,775,588 | **112.9%** | 装不下，超 287,120 B（ELF 口径超 202,724 B） |
| ② 去 BT | 去掉 `-DESPFC_BT` + NimBLE-Arduino | 1,513,984 | 1,436,932 | 91.4% | 能进，余 58,880 B |
| ③ 去 BT + 去 OTA | 再去掉 `-DESPFC_OTA` | 1,450,304 | 1,381,110 | 87.8% | 能进，余 122,560 B |

每项省多少（bin 口径 / ELF 口径）：
- **蓝牙（NimBLE 2.1）**：346,000 B / 338,656 B
- **OTA（OtaServer + WebConfig 配置页 + WebServer + Update）**：63,680 B / 55,822 B
- 两个加一起也才 409,680 B；只砍 OTA 保留蓝牙约为 1,796,304 B，仍超 223,440 B —— **保留蓝牙就进不去 1.5MB**

未实测的杠杆：`-fno-exceptions -fno-rtti`（C++ 异常/RTTI 全项目没用到，估算 3~5%，即 55~90 KB，补不上 287 KB）、LTO（估 5~10%，同上补不上）。要真按这条路，还得连 OSD 或 CLI/MSP 一起动，那就不是"最小裁剪"了。

## 待决策（不自己拍）
双 OTA 1.5MB 只有丢掉**蓝牙**（用户明确要过的功能）才塞得进去。所以请选：
- **A**：C6 放弃蓝牙，双 OTA 1.5MB 保持不变 —— 就是本包里的这版（1,513,984 B）；
- **B**：保留蓝牙 + OTA，改 4MB 单 app 布局（`partitions_4M_nota.csv` 那类，app ≈ 3MB，没有浏览器 OTA）—— 需要新写一份 C6 专用 4MB 单 app 分区表，我按 B 再出一版；
- **C**：保留蓝牙、保持双 OTA，但接受 C6 只编译不出包（现状）。

## 本包这版 C6 的实际产出（= 方案 A 的测量产物）
- `firmware.bin` 1,513,984 B，sha256 `1fd85a686656afcfb298391be0ff4243395177d9fb3f2882e601beb1f33684c7`
- `firmware_0x00.bin`（整片）1,579,520 B，sha256 `67db73b11dccd766fa9ed2f558bf7df493fc95804e23d842d003f5c46ba8c1b3`
- `RAM: 26.5% (86,884 / 327,680)`，`Flash: 91.4% (1,436,932 / 1,572,864)`
- `esptool image-info`：Chip ID 13 (ESP32-C6)，**Flash size: 4MB**，80m，6 segments
- 整片偏移核对：0x00 = 0xe9（bootloader）、0x8000 = 0xaa50（分区表）、0xe000（boot_app0）、0x10000 与 app bin 前 16 字节一致；分区表 app0 0x010000/0x180000、app1 0x190000/0x180000、spiffs 0x310000/0x0E0000 ✓
- 这版**没有蓝牙**（`-DESPFC_BT` 与 NimBLE 依赖被移除），OTA/Web 配置页/OSD/固定翼都在

## 环境备注（踩坑记录）
- `/tmp` 连同 `/tmp/user`（pmem2 本地盘）会被容器周期性清空，甚至 Build 目录整个消失。`c6setup.sh` 负责幂等重建（rsync 工程 + 只拷 riscv 工具链/framework/penv 这几个包，4.2GB），`c6measure.sh` 每轮先 setup 再编，且成功瞬间把 elf/整片镜像/分区表拷回持久盘。
- 持久盘 `~/.platformio` 里的工具链被 `wrap_ccache.sh` 包过；本容器没有 ccache 二进制，必须把 `*.ccache-real` 改回去才能编。
