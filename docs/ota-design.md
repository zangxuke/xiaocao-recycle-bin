# 回收箱控制板 OTA 升级说明（手机 USB 转串口）

适用板卡：STM32F103C8T6 回收箱控制板（64KB Flash / 20KB RAM）
升级通道：板子串口（USART1 或 USART2 都行，自动识别），115200 8N1
手机侧：USB OTG + USB 转串口模块（CH340 / CP2102 / FT232 均可）

---

## 1. 整体思路

板子分成两段：一段永远不动（Bootloader），一段负责业务（应用）。

应用**不参与**升级，它只做一件事：收到 `{"o":"u900"}` 后写一个备份寄存器标志，然后软复位。
复位后 Bootloader 看到标志就占住串口，等手机把新固件发过来，写完校验通过再跳回应用。

这样做的好处是：传输中途断电、手机拔线、固件校验不过，板子都只是停在 Bootloader 里等重传，
**不会变砖**，因为 Bootloader 本身从来不被擦写。

```
手机 App  --USB转串口-->  板子 UART
                              |
                    上电/复位 → Bootloader(4KB)
                              |  有升级标志或镜像无效 → 停在升级模式
                              |  否则                    → 跳应用
                              ↓
                        应用(51KB)
```

---

## 2. Flash 分区

| 区域 | 地址范围 | 大小 | 说明 |
|---|---|---|---|
| Bootloader | 0x08000000 - 0x08000FFF | 4 KB | 只烧一次，OTA 不碰 |
| 应用区 | 0x08001000 - 0x0800DBFF | 51 KB | 向量表在 0x08001000 |
| 镜像元数据 | 0x0800DC00 - 0x0800DFFF | 1 KB | 版本、长度、CRC32，由 Bootloader 写 |
| 参数区 | 0x0800E000 - 0x0800FFFF | 8 KB | 原有整机参数，OTA 不碰 |

> 应用链接地址必须是 `0x08001000`、大小 `0xCC00`；超过 51KB 会撞到元数据页和参数区。

---

## 3. 首次烧写（产线/开发）

这一章只做一件事：**把 Bootloader 装进一块从来没装过的板子**。

为什么必须走这一趟：OTA 升级靠 Bootloader 接收固件，可 Bootloader 本身没法通过 OTA 装进去，
只能靠调试器（ST-Link / J-Link）从外部物理写进 Flash。**每块板子一辈子只有这一次**需要接调试器，
装完之后所有升级都只插串口。

### 3.1 最省事的做法：烧一个合并好的 hex

`tools/merge_hex.py` 已经把 Bootloader 和应用合成一个文件，一次烧完，不用管先后顺序和地址：

```
release/Firmware_All.hex      31796 字节   0x08000000 - 0x08007F6C
```

重新编译固件后重跑一次即可再生成：

```bat
cd /d D://new_work//svn_IC//IC
python tools/merge_hex.py
```

脚本会顺带做重叠检查和回读比对，输出里出现 `自检通过` 才可用。

**用 STM32CubeProgrammer（或 ST-Link Utility / J-Flash）烧：**

1. 接好 SWD 四根线（见 3.2）。
2. 打开 STM32CubeProgrammer → 右上 `ST-LINK` → 点 **Connect**。
3. 左侧 `Open file` → 选 `release/Firmware_All.hex`。
4. 点 **Download**。它会按文件里的地址自动擦、自动写，不用填起始地址。

这条路不用改任何 Keil 设置，最不容易出错。

> ⚠️ 合并后的 hex **不能用 RecycleBin 这个 Keil 工程烧**。因为 3.4 的双保险已经把该工程的
> 下载算法范围收窄到 `0x08001000` 起，Keil 会拒绝写 Bootloader 那一段。用 Keil 就走 3.2 的两步法。

### 3.2 用 Keil 烧：两个工程，各烧各的

1. 打开 `Project/BootLoader/MDK-ARM/BootLoader.uvprojx`，按 **F8**（Download）。
   它的算法只覆盖 `0x08000000 + 4KB`，正好写 Bootloader。
2. 打开 `Project/RecycleBin/MDK-ARM/RecycleBin.uvprojx`，再按 **F8**。
   它的算法覆盖 `0x08001000 + 52KB`，正好写应用 + 元数据页。

两个工程各管自己的地盘，地址不会串。烧完两下，这块板子就再也不用调试器了。

**接线（4 根，ST-Link V2 / J-Link / DAPLink 都一样）：**

| 调试器 | 板子 | LQFP48 引脚 | 说明 |
|---|---|---|---|
| 3.3V | 3V3 | — | 可由调试器供电，也可板子自己供电 |
| GND | GND | — | 必须共地 |
| SWDIO | PA13 | 34 | 网络名 `PA13_DIO` |
| SWCLK | PA14 | 37 | 网络名 `PA14_CLK` |
| RST（可选） | NRST | 7 | 接上更稳，能强制复位进调试 |

⚠️ **这版 PCB 没有找到 4 针 SWD 排针的封装**。原理图里 `PA13_DIO` / `PA14_CLK` / `NRST`
只是以网络名存在（PCB 上落在 MCU 焊盘 34 / 37 / 7 以及另外的单焊盘上）。所以先看实物：

- 板上有 4 个一组、丝印像 `SWD` / `DEBUG` / `J1` 的焊盘 → 直接插杜邦线。
- 只有分散的测试点 → 焊 4 根线上去，或者做一个 4 针探针夹具压着烧。
- 什么都没有 → 直接飞到 MCU 的 34 / 37 脚。0.5mm 间距，用细烙铁 + 0.2mm 漆包线，
  飞完用 UV 胶固定，这块板子烧完这一次就不用再碰了。

**Keil 里确认调试器认到芯片：** `Debug` 标签 → `ST-Link Debugger` → 右边 `Settings...` →
`Port` 选 **SW**（不是 JTAG）→ 右侧 SW Device 框里出现 `IDCODE 0x1BA01477` 就通了。

### 3.3 一定要关掉「Erase Full Chip」

Keil 默认的擦除方式会把整片 Flash 抹掉，**Bootloader 也就没了**。改法：

1. 打开应用工程，菜单 `Project → Options for Target 'RecycleBin'`（或工具栏魔术棒图标）。
2. 切到 **Utilities** 标签，确认勾了 `Use Target Driver for Flash Programming`，
   右边 Driver 选你手上的调试器。
3. 点右边的 **Settings...**，弹出 `Target Driver Setup`，切到 **Flash Download** 标签。
4. 找到 `Download Function` 那一组单选，选 **Erase Sectors**：
   - ☐ Erase Full Chip　← 就是这个不能选
   - ☑ **Erase Sectors**
   - ☐ Do not Erase
5. 下面 `Program` / `Verify` / `Reset and Run` 三个照常勾上。
6. 确认上方 `Programming Algorithm` 里那一行是 `STM32F10x_128`，
   Start = `0x08001000`，Size = `0x0000D000`，然后 OK。

> 另一个入口：`Debug` 标签 → 右上 `Settings...` → `Flash Download`，改的是同一份配置。

### 3.4 工程里已经做了双保险

光靠记性选 Erase Sectors 不保险，所以两个工程的**下载算法范围**已经收窄了：

| 工程 | 算法覆盖范围 | 效果 |
|---|---|---|
| BootLoader | `0x08000000` + 4KB | 烧 BL 只动自己那 4KB |
| RecycleBin | `0x08001000` + 52KB | 应用 51KB + 元数据 1KB |

应用工程的范围刚好停在参数区 `0x0800E000` 之前，所以**即使误选了 Erase Full Chip，
也只能擦到 0x08001000～0x0800DFFF，Bootloader 和参数区都碰不到**。

⚠️ 唯一要留意的是：在 Keil 的 Flash Download 对话框里点 `Add` 会按芯片默认值
（0x08000000 / 128KB）重新添加算法，那样双保险就失效了。加完记得把 Start/Size 改回来。

### 3.5 第一次上电为什么会直接进应用

元数据页要等 OTA 成功刷过一次才会写。首次用 SWD 烧完，元数据页还是空的，
Bootloader 这时会退一步检查应用区开头的向量表（初始 SP 落在 SRAM 内、复位向量落在
应用区内且为 Thumb 地址），确认像个正常镜像就跳过去。

所以第一次烧完上电，板子**直接运行应用**，不会卡在升级模式。反过来，如果应用区被擦空了
（全是 0xFF，向量表不成立），Bootloader 就老老实实停下等主机，永远救得回来。

> 顺带一个副作用：用 SWD 重烧应用之后，元数据里的 CRC 对不上，Bootloader 会判镜像无效
> 并停下等升级。这是有意的——防止跳到半截固件。重烧完再走一次 OTA 就恢复正常了。

### 3.6 烧完怎么确认成功

1. **上电看现象**：板子正常跑应用（继电器动作、串口有 JSON 上报）。
2. **查版本**：串口发 `{"o":1103}`，有应答说明应用在跑。
3. **走一次 OTA**（见第 4 章 `--enter-ota`），把元数据写进去，此后就完全脱离调试器了。
4. **断电重上电**，确认能自己起来——这是"已经可以交付"的标志。

---

## 4. 电脑端验证（先用 PC 跑通，再上手机）

手机端改一行代码就要重新打包、安装、授权 USB，调试很费时间。所以先用 PC 把整条链路跑通，
**电脑端和手机端走的是完全相同的协议**，PC 通了再上手机，能省掉一大半排查工作。

### 4.1 一次性准备

```bat
cd /d D:\new_work\svn_IC\IC
python -m pip install pyserial
```

确认两个固件产物存在（每次重新编译后都会更新）：

- `firmware/Project/BootLoader/MDK-ARM/Objects/BootLoader.hex`
- `firmware/Project/RecycleBin/MDK-ARM/Objects/RecycleBin.bin` ← 升级烧的是 **bin**

### 4.2 第 0 步：无硬件自测（30 秒）

```bat
cd tools
python ota_selftest.py
```

它用一个 Python 写的假板卡，把 28524 字节固件完整跑一遍 PING→BEGIN→DATA→END→JUMP，
末尾打印 `结果： PASS`。这一步只验证协议实现和 CRC 算法，**不需要板子**。
这里不过就别接硬件了。

### 4.3 第 1 步：插线，找串口

```bat
python ota_flash.py --list
```

输出示例（这是开发机实测结果）：

```
本机 3 个串口：
  COM56    Intel(R) Active Management Technology - SOL (COM56)
  COM57    蓝牙链接上的标准串行 (COM57)
  COM40    USB Serial Port (COM40)
```

⚠️ **绝对不能选 COM57**，那是 Windows 蓝牙虚拟串口，永远连不到板子。
认准描述里带 `USB Serial Port` / `CH340` / `CP210x` / `FT232` / `Silicon Labs` 的那个。
插拔一次再看，多出来的那个就是你的线。

接线：

| 转接方式 | 接线 |
|---|---|
| USB 转 485（现场标配） | 转换器 A→板子 A，B→板子 B，GND 共地；接反可先对调试 |
| USB 转 TTL（调试用） | 转换器 TX→板子 RX，RX→板子 TX，GND 共地，**3.3V 电平** |

### 4.4 第 2 步：执行升级

**方式 A（板子已经在跑应用，最常用）**——工具会自动发 `u900` 让板子复位进 Bootloader：

```bat
python ota_flash.py COM40 firmware/Project/RecycleBin/MDK-ARM/Objects/RecycleBin.bin --enter-ota --version 0x0102
```

**方式 B（板子没跑应用 / 想强制升级）**——先敲命令让它开始等，再给板子**重新上电或按复位**：

```bat
python ota_flash.py COM40 firmware/Project/RecycleBin/MDK-ARM/Objects/RecycleBin.bin --wait 30
```

> `--wait 30` 是把握手等待拉到 30 秒。板子刚上电只有 500ms 监听窗口，
> 脚本必须先跑起来在等，才有机会撞上这个窗口。

正常输出长这样：

```
向 COM40 发送升级命令 {"o":"u900"} ……
  应用应答：{"u900":1}
  等待 2.5s，让板子完成复位……
固件 ..\Objects\RecycleBin.bin：28524 字节，CRC32 = 0xA833928C
等待 Bootloader 应答……（最多 6 秒）.
握手成功：Bootloader V1.00，单帧最大 124 字节
  进度   0%  124/28524 字节   3.2 KB/s
  进度  25%  7140/28524 字节   3.4 KB/s
  ...
  进度 100%  28524/28524 字节   3.5 KB/s
校验通过，元数据已写入
升级完成，板子正在运行新固件
```

115200 下实际多为 3~8 KB/s，28524 字节大概 **4~10 秒**，其中擦 Flash 约 1 秒。

### 4.5 第 3 步：验证升级真的成功了

升级完不能只看脚本说成功，还要确认**应用确实跳起来在跑**：

```bat
python ota_flash.py COM40 --probe
```

它发一条应用认识的 `{"o":1103}`，有应答就说明应用正常运行：

```
向 COM40 发送 {"o":1103}，看应用有没有应答 ……
  收到应答：{"o":1103,"d":...}
  应用在正常运行。
```

没应答说明跳转失败或板子还停在 Bootloader，进第 4.6 节排查。

### 4.6 握手失败怎么排查

脚本会打印四条排查建议，按下面的顺序走：

| 现象 | 原因 | 处理 |
|---|---|---|
| 一直 `.....` 到超时 | 板子里没有 Bootloader | 用 SWD 烧 `BootLoader.hex` |
| 同上，且板子亮着在跑 | 应用不应答 OTA 帧 | 加 `--enter-ota`，或按复位键配合 `--wait 30` |
| `应用应答` 那行是空的 | `u900` 没被识别 | 确认应用是改过的那版（`json_seq.c` 里有 u900 分支） |
| 串口打不开 | 号选错 / 被别的软件占用 | `--list` 重看；关掉串口助手、Keil 的 Debug 串口 |
| 偶尔握手成功但传一半断开 | 485 干扰、没共地、线太长 | 共地、缩短线、A/B 加 120Ω 终端电阻 |

### 4.7 升级成功后再做两件事

1. **断电重上电**，确认板子能自己起来（说明 `u900` 标志已被新应用清掉）。
2. 再跑一次 `--enter-ota` 升级，确认**可以反复升级**——这是 OTA 真正可用的标志。

---

## 5. 升级流程

### 5.1 板子已经在跑应用（日常升级）

1. 手机发一行 JSON：`{"o":"u900"}`
2. 板子回 `{"u900":"..."}` 后自行复位，进入 Bootloader
3. 手机立刻开始 PING（每 100ms 一次，最多 3 分钟）
4. 握手成功后依次 BEGIN → DATA… → END → JUMP
5. 板子校验通过、写元数据、跳回应用

### 5.2 板子没跑应用 / 想强制升级（救砖）

手机持续 PING（每 50ms 一次），然后给板子**重新上电**。
Bootloader 上电后有 500ms 的监听窗口，只要在这期间收到帧就直接进入升级模式。

> 如果没有可用镜像，Bootloader 会一直等，不设超时，插上就能升。

---

## 6. 通信协议

### 6.1 帧格式（小端）

| 偏移 | 字段 | 长度 | 说明 |
|---|---|---|---|
| 0 | 帧头 1 | 1 | 固定 `0xAA` |
| 1 | 帧头 2 | 1 | 固定 `0x55` |
| 2 | CMD | 1 | 命令字 |
| 3 | SEQ | 1 | 序号，应答原样回填 |
| 4-5 | LEN | 2 | 负载长度，0 ~ 128 |
| 6… | PAYLOAD | LEN | 负载 |
| 末尾 | CRC16 | 2 | CCITT-FALSE（多项式 0x1021，初值 0xFFFF），覆盖 CMD 到负载末尾 |

帧之间没有转义，靠帧头 + 长度 + CRC 三重保证；收到坏帧直接丢弃重新找帧头。

### 6.2 命令

| CMD | 名称 | 请求负载 | 应答 CMD | 应答负载 |
|---|---|---|---|---|
| 0x01 | PING | 空 | 0x81 | status(1) + BL版本(2) + 单帧上限(2) |
| 0x02 | BEGIN | size(4) + crc32(4) + version(4) | 0x82 | status(1) |
| 0x03 | DATA | offset(4) + 数据（4 字节对齐，≤124） | 0x83 | status(1) + 下一偏移(4) |
| 0x04 | END | size(4) + crc32(4) | 0x84 | status(1) |
| 0x05 | JUMP | 空 | 0x85 | status(1) |

### 6.3 状态码

| 值 | 含义 | 处理建议 |
|---|---|---|
| 0x00 | 成功 | 继续 |
| 0x01 | 未知命令 | 检查命令字 |
| 0x02 | 参数不合法 | 检查 size/version |
| 0x03 | Flash 擦写失败 | 重试；仍失败则换板子 |
| 0x04 | CRC 校验不通过 | 从 BEGIN 重来 |
| 0x05 | 还没收到 BEGIN | 先发 BEGIN |
| 0x06 | 偏移不合法 | 按应答里的「下一偏移」重发 |

### 6.4 关键约定

- **CRC32 是标准 zlib 算法**（多项式 0xEDB88320，初值/结果异或 0xFFFFFFFF），
  和 Java `java.util.zip.CRC32`、Python `zlib.crc32` 完全一致。
- **DATA 的 offset 必须 4 字节对齐，数据长度也必须是 4 的倍数**，
  最后一包不足就补 `0xFF`（补的内容不计入 size，也不影响 CRC，因为 CRC 只算前 size 字节）。
- **重发同一块是安全的**：Bootloader 记得上一块的位置，重复写会直接回 ACK，不会报 Flash 错误。
- **一帧只带 124 字节**，这是 `128 负载上限 - 4 字节偏移` 的结果，不要改大。

### 6.5 示例帧（以 28524 字节固件、CRC32=0xA833928C 为例）

```
PING        aa 55 01 01 00 00 44 c5
PING 应答   aa 55 81 01 05 00 00 00 01 7c 00 93 08     → 成功, BL V1.00, 单帧 124
BEGIN       aa 55 02 02 0c 00 6c 6f 00 00 8c 92 33 a8 01 01 00 00 82 29
DATA(首块)  aa 55 03 03 0c 00 00 00 00 00 50 32 00 20 05 11 00 08 0c c4
END         aa 55 04 04 08 00 6c 6f 00 00 8c 92 33 a8 aa d7
```

---

## 7. 速度与容量

- 115200 8N1 理论线速约 11.5 KB/s；每帧 124 字节数据要配 8 字节帧头 + 7 字节应答，
  有效载荷约占 89%，理论有效约 **10 KB/s**。
- 实际还要叠加每帧一次 USB 转串口往返延迟，实测多在 **3~8 KB/s**，
  当前固件 28524 字节整包大约 **4~10 秒**，其中擦 28 页 Flash 约 1 秒。
- 应用区上限 51KB，按 8 KB/s 估算约 6.5 秒，留足余量。

---

## 8. 已知限制

1. **没有回滚**。新固件如果逻辑有问题，只能再刷一次旧版本。要回滚必须换 128KB 的 CBT6 做双区。
2. **上电有 500ms 的监听窗口**。这段时间里应用还没跑，所有输出引脚处于复位状态（输入悬空）。
   如果某个继电器/电磁阀驱动没有下拉电阻，需要把 `bl_cfg.h` 里的 `BL_LISTEN_MS` 调小，
   或者在硬件上补下拉。
3. **Bootloader 不主动开看门狗**。因为应用启动时 `Rtc_BringUp` 里有一段 2 秒等 32.768kHz 晶振，
   狗一旦开着就会形成复位循环。Bootloader 只在狗已经跑着的时候继续喂它。
4. **元数据页在收到 BEGIN 时就被擦掉**。这是故意的：宁可回到 Bootloader，也不跳半截固件。
   所以 BEGIN 之后断电，板子会停在升级模式，重新连上再发一遍就行。

---

## 9. 救砖

三重保险，从便宜到麻烦：

1. Bootloader 永远在，只要串口能通就能重刷（第 4.2 节）。
2. BOOT0 拉高 + USART1，用 ST 官方协议（AN3155）刷，不需要任何自制程序。
3. SWD（PA13/PA14）+ ST-Link，直接烧两个 hex。

---

## 10. 相关文件

| 文件 | 作用 |
|---|---|
| `firmware/bl/` | Bootloader 源码（4 个 .c + 配置头） |
| `firmware/Project/BootLoader/MDK-ARM/BootLoader.uvprojx` | Bootloader Keil 工程 |
| `firmware/fw/ota/ota_flag.c/h` | 应用侧升级标志 |
| `firmware/fw/host/json_seq.c` | 新增 `u900` 命令分支 |
| `firmware/Project/RecycleBin/MDK-ARM/` | 应用工程，已改到 0x08001000，编译自动出 bin |
| `tools/ota_flash.py` | PC 版升级工具（先用它在电脑上验证，再写手机） |
| `android/` | 安卓端实现（协议 + USB/板载串口，可一键编出 apk） |
