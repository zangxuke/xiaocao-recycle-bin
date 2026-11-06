# 固件架构说明

> 目标平台：STM32F103C8T6，64 KB Flash / 20 KB RAM / 72 MHz。
> 没有 RTOS，全部用「10 ms 节拍 + 任务表」调度，最坏执行时间可静态估算。

---

## 1. 启动时序

`main()` 里的顺序是有讲究的，改一行都可能让某个外设不工作：

```c
SCB->VTOR = 0x08001000;          // ① 向量表必须在任何中断之前指对
SystemCoreClockUpdate();         // ② 刷新主频，SysTick 才能算对 1 us
NVIC_PriorityGroupConfig(...);   // ③ 2 位抢占 + 2 位子优先级
SysTick_Config(SystemCoreClock / 1000000);   // ④ 1 us 节拍，Busy_Us 依赖它

Cfg_BringUp();    // ⑤ 从 Flash 装参数，无效则写出厂值
Din_Pins();       // ⑥ 输入（内部先关 JTAG，再配 PA15/PB3/PB4）
Drv_Pins();       // ⑦ 输出
Rtc_BringUp();    // ⑧ RTC + 备份域写保护
Ota_FlagClear();  // ⑨ 清升级标志（必须在 ⑧ 之后，否则备份域写不进去）
Com1/Com2_Pins + Open + Dma;
Adc_Pins + Adc_BringUp;
Hx_Pins();
Sch_Arm();        // ⑩ 启动 100 Hz 节拍
IWDG_...Enable(); // ⑪ 最后开狗，避免初始化超时被复位

while (1) Sch_Pump();
```

两个容易翻车的点：

- **`VTOR` 必须第一行**。应用链接在 `0x08001000`，如果中断在 `VTOR` 设置前触发，CPU 会去 `0x08000000`（Bootloader 的向量表）取函数指针，直接跑飞。
- **`Ota_FlagClear()` 必须在 `Rtc_BringUp()` 之后**。备份寄存器属于备份域，写保护是在 `Rtc_BringUp()` 里才打开的。

---

## 2. 模块划分

```
firmware/fw/
├── boot/     启动与中断绑定
│   ├── app_boot.c       main、初始化顺序、主循环
│   └── irq_bind.c       中断向量挂钩、优先级设置
├── sched/    调度
│   ├── sch_table.c      TIM3 100 Hz、节拍、任务表
│   └── sch_slot.c       三个任务的具体内容
├── sense/    采集
│   ├── hx_bit.c         HX711 位带读、零点/量程标定、克重换算
│   ├── adc_scan.c       3 路 ADC + DMA
│   ├── box_avg.c        10 点滑动平均，去两端各 2 点
│   └── beta_ntc.c       B 值公式换算温度（自带 ln 级数，不引 math 库）
├── io/       执行
│   ├── din_shift.c      74HC165 移位、满溢去抖、柜门联锁
│   └── coil_drv.c       继电器/灯/电锁、门与压机时序状态机
├── host/     协议
│   ├── dec_scan.c       文本行扫描，找完整 `{...}`
│   └── json_seq.c       指令分派、应答拼装、称重任务状态机
├── link/     链路
│   └── com_dma.c        双串口 DMA + 空闲中断，485 方向控制
├── store/    存储
│   └── nvm_page.c       参数页读写、CRC、出厂默认值
├── clock/    时间
│   ├── civil_time.c     日历换算
│   └── bkp_time.c       RTC、备份寄存器、每日 12 V 重启闹钟
└── ota/      升级
    └── ota_flag.c       BKP->DR2 升级标志
```

依赖方向是单向的：`host → io/sense → link/store → 寄存器`。`io` 不反向调 `host`，需要上报时用 `Pkt_*` 接口，避免循环依赖。

---

## 3. 调度

```mermaid
flowchart TD
    T["TIM3 100 Hz 中断<br/>g_tickNow++"] --> P["主循环 Sch_Pump()"]
    P --> B{"距上次执行 ≥ 500 ms?"}
    P --> M{"距上次执行 ≥ 10 ms?"}
    B -->|是| B1["Sch_Blink<br/>喂狗 / 翻转运行灯 / 写 RTC / 恢复 12V"]
    M -->|是| M1["Sch_Motion<br/>收包解析 / 门时序 / 压机时序 / 称重"]
    M -->|是| M2["Sch_Meter<br/>ADC 滤波 / 输入锁存 / 满溢 / 柜门 / 电锁"]
    B1 --> P
    M1 --> P
    M2 --> P
```

任务表是静态数组，`{函数指针, 上次执行节拍, 周期节拍}`，主循环里线性扫描：

```c
JobSlot_t g_jobs[] = {
    {Sch_Blink,  0, 50},   // 50 × 10 ms = 500 ms
    {Sch_Meter,  0, 1},    // 每拍
    {Sch_Motion, 0, 1},    // 每拍
};
```

**为什么不用 RTOS**：RAM 只有 20 KB，每个任务栈至少 512 B，加上内核对象会吃掉 3~4 KB；而且业务是强周期的小计算，没有阻塞等待，协作式调度足够，还省掉了优先级反转和栈溢出的风险。

**为什么看门狗放在 500 ms 任务里**：只有这一个任务喂狗，另外两个任务一旦卡死（比如等 HX711 的 while、等 USART 标志），狗就会复位。反过来，如果把喂狗放在 10 ms 任务里，卡死的是它自己，狗反而喂不上——放在低频任务里，“活着”的判据更严格。

---

## 4. 中断分配

| 中断 | 抢占 / 子优先级 | 做的事 |
|---|---|---|
| TIM3 | 2 / 1 | 只加节拍，10 ms 一次 |
| USART1 | 2 / 0 | DMA 空闲中断：置收包标志、记录长度 |
| USART2 | 2 / 0 | 同上，另含 485 方向切换 |
| RTC | 2 / 0 | 闹钟：每日 12 V 重启、秒计数 |
| SysTick | 默认 | 1 us 倒计时，供 `Busy_Us` 与 HX711 时序 |

中断里**只做标志位搬运**，JSON 解析、动作推进全部在主循环。USART 空闲中断的处理只有几行：

```c
if (USART_GetITStatus(LINK_A, USART_IT_IDLE)) {
    (void)LINK_A->SR; (void)LINK_A->DR;      // 清 IDLE 标志的固定动作
    g_linkARxCount = RX_SIZE - DMA_GetCurrDataCounter(...);
    DMA_SetCurrDataCounter(...);             // 重装，准备下一帧
}
```

---

## 5. 一次数据流

以「上位机发开门指令」为例：

```
USART1 RX → DMA 写入 g_linkARx[]
    → 空闲中断（一帧结束）→ g_linkARxCount = N
    → Sch_Motion (10 ms) 发现计数非 0
    → Pkt_Consume()：dec_scan 找到完整 {...}，cJSON_Parse
    → 取 "o" = 8001（number）→ 取 "d".bin_no = 1, "d".code = 1
    → 若满溢禁投 → 回 {"man":1} 并退出
    → g_doorGoal = OPEN，回显 {"r":8001,"d":{...}}
    → 后续每个 10 ms：Seq_DoorCycle() 推进
         上电（DOOR_PWR）→ 继电器换向（DOOR_RLY）→ 采样电流
         → 限位/超时/堵转 → 断电 → 上报 code:"ok"
```

发送侧同理：`Pkt_*` 拼好 JSON 后一次性 `DMA_Send`，485 通道先拉高方向脚，发完（TC 中断）再拉低。

---

## 6. 称重任务状态机

称重不是“读一次就完”，而是一个跨节拍的短状态机（`g_scaleJob`）：

| 状态 | 触发 | 行为 |
|---|---|---|
| `JOB_IDLE` | 空闲 | 不动作 |
| `JOB_ZERO` | 收到 `1900` | 连续 10 次取平均写零点，回 `1900` |
| `JOB_SPAN` | 收到 `1901` | 连续 10 次取平均，按砝码重量算比例，回 `1901` |
| `JOB_BASE` | 开门瞬间 | 记录 `g_openLoad` 作为差重基准 |
| `JOB_DROP` | 关门后 | 称重 → 减去基准 → 低于起投重量归零 → 上报 `1204` |
| `JOB_QUERY` | 收到 `S002` | 上报 `1601`（含满溢、温度、烟感、重量） |
| `JOB_TARE` | 收到 `1401` | 当前重量写为皮重，回 `1401` |

HX711 转换需要时间，读得太快会拿到上一次的数据。所以每次只推进“一步”，没准备好就返回哨兵值，下一个 10 ms 节拍再试——这比 `while(DOUT==1);` 死等安全得多，不会把看门狗拖死。

---

## 7. 参数存储

```
Flash 0x0800E000（8 KB 中的第 0 页）
┌──────────────────────────────────────┐
│ Profile_t  60 B  │ SN 15 B │ CRC 4 B │
└──────────────────────────────────────┘
```

- 上电：读页 → 校验 `profileValid == 1` 且 CRC 正确 → 装入 `g_profile`；否则写出厂值。
- 写入：收齐一条设置指令 → 改内存 → `Cfg_Commit()` 整页擦写一次。
- 为什么不每条指令都写：Flash 擦写寿命 1 万次，一条指令一擦，调试阶段几天就能写废一页。

---

## 8. 与 Bootloader 的边界

| 事项 | 应用 | Bootloader |
|---|---|---|
| 向量表 | 设 `VTOR = 0x08001000` | 默认 `0x08000000` |
| 参数区 | 读写 `0x0800E000` | **绝不触碰** |
| 元数据页 | 不读不写 | 写 magic / size / crc32 / state |
| 升级触发 | 收 `u900` → 写 `BKP->DR2` → 复位 | 读 `DR2` 决定是否进升级模式 |
| 跳转 | — | 校验镜像 → 设 MSP → 跳 `0x08001004` |

Bootloader 的详细设计与帧协议见 [ota-design.md](ota-design.md)。
