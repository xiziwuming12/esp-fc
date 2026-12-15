# esp32 / esp32c3 回归核对（12-15 22:00~22:12，HEAD 65a45da）

目的：确认 12-14~12-15 那轮 C6 改动没有把两个已验证目标弄坏。结论：**没坏，两个 env 都出包，而且和 822cd2d 编译出来的字节数完全一样。**

## 构建方式

- 工程副本 `/tmp/user/w32`（pmem2 本地盘），core `/tmp/user/bcore`，脚本 `b32c3.sh <env>`，日志 `b32c3.<env>.log`。
- 编译前先跑 `wrap_ccache.sh`：本容器无 ccache，脚本把 `*.ccache-real` 还原成原始二进制（输出 `ccache 不在，已还原原始工具链，本轮不加速`）。
- 工具链：c3 用 `toolchain-riscv32-esp 8.4.0+2021r2-patch5`（C6 那轮装的 14.2.0 被替换掉了，pio 重新装回 8.4.0）；esp32 用 `toolchain-xtensa-esp32 8.4.0+2021r2-patch5`。框架包为 `framework-arduinoespressif32 4.20017.260907+sha.dcc1105b`。
- 只编不发布：没 push、没建 Release、没发评论。

## 结果

| 项 | esp32c3 | esp32 |
|---|---|---|
| app `firmware.bin` | **1,415,648 B** | **1,147,648 B** |
| sha256 | `bd8127c74eb82348b81b5010ef81f9e2e91e4bab99d072cd119512856bf89d12` | `24c531fd47bb0c35a2925f66392ec79c46ed064e587ef9e129ef40d92e7fafcd` |
| 整片 `firmware_0x00.bin` | 1,481,184 B / `30f54ee50e4c46aace85db55df3f16dad9cf0cef09adbd8f04190490a25d63f2` | 1,213,184 B / `417d4e4c29840a073e31486fb016857d121a6348863affe32663a4fd89f0b1f3` |
| RAM | 29.7%（97,308 / 327,680） | 27.3%（89,488 / 327,680） |
| Flash | 85.0%（1,336,858 / 1,572,864） | 72.5%（1,141,073 / 1,572,864） |
| strings `ESPFC AIO` | 1 | 1 |
| strings `espfc-allinone` | 4 | 4 |
| strings `ESPFC-AIO-OTA` | 3 | 3 |
| 版本串 | `v6.0-allinone-beta5-bt` ✓ | `v6.0-allinone-beta5` ✓（无 -bt） |

产物：`b32c3_out/<env>.firmware*.bin`、`esp-fc/.pio/build/<env>/`（elf / map / partitions / bootloader 同在 `b32c3_out/`）。

## 对照实验：和 822cd2d 逐字节比

把 822cd2d 用 `git archive` 导到 `/tmp/user/wold`（补了 gitignore 的 `include/generated/Revision.hpp`），用**同一套工具链/框架**重编两个 env：

| env | 822cd2d 今天重编 | 当前 HEAD 65a45da | 差 |
|---|---:|---:|---:|
| esp32c3 | 1,415,648 B | 1,415,648 B | **0 B** |
| esp32 | 1,147,648 B | 1,147,648 B | **0 B** |

sha256 不同，但逐字节 diff 只落在三处（esp32c3 76 字节 / esp32 77 字节）：
1. `0xb0..0xcf`：esptool 的 `--elf-sha256-offset` 字段；
2. `~0x1fc29` / `~0x1ce40`：`Dec 15 2026` + `21:56:49` 与 `22:06:17` 的编译时间戳、以及 git 短哈希 `65a45da` 与 `822cd2d`；
3. 镜像末尾 32 字节：整片 SHA256 校验。

也就是说：**代码段、数据段、符号、尺寸全部一致，差异只有构建戳和哈希。C6 的隔离是干净的，本轮不需要修任何东西，也就没有 fix commit。**

关于 1,415,776 → 1,415,648 的 −128 B：把 822cd2d 在今天的工具链/框架下重编也是 1,415,648，所以这 128 字节不是我们改出来的，来源是框架包换过一次（`4.20017.0` → `4.20017.260907+sha.dcc1105b`），与 C6 无关。

## 环境备注

- `~/.platformio/packages/toolchain-riscv32-esp` 现在是 8.4.0；C6 要再编时 pio 会重新下 14.2.0（旧的一份残留在 `toolchain-riscv32-esp@src-a68446f8…`，2.4 GB，未删）。
- `/tmp` 与 `/tmp/user` 仍会被周期性清空，`b32c3.sh` 每轮先做幂等 setup（rsync 工程 + 拷 framework/两条工具链/penv 约 1.4 GB）。