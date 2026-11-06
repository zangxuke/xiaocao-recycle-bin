/*
 * 三个周期任务。节拍单位是 10ms。
 * Sch_Blink 每 500ms，采样和动作流程每个节拍都跑。
 */
#include "sch_slot.h" /* 包含 sch_slot.h */

/* 500ms：喂狗、翻转运行灯、按请求写 RTC，并恢复被闹钟切断的 12V。 */
void Sch_Blink(void) /* 定义函数 Sch_Blink */
{ /* 进入语句块 */
    uint8_t LSIRunLedCtrlCount = 0; /* 定义 LSIRunLedCtrlCount，初值为 0 */

    IWDG_ReloadCounter(); /* 喂狗 */

    if (g_clockOnInternal) /* 若 时钟改用内部源 成立 */
        LSIRunLedCtrlCount++; /* 更新 LSIRunLedCtrlCount */
    if (LSIRunLedCtrlCount / 2 == 0) /* 若 LSIRunLedCtrlCount / 2 等于 0 成立 */
        BeatLed_Flip; /* 执行 运行灯翻转 */

    if (g_clockWriteAsk) /* 若 请求写入时钟 成立 */
    { /* 进入语句块 */
        Rtc_Stamp(g_clockWriteValue); /* 把Unix秒写入RTC */
        Rtc_Daily(); /* 按设定时刻武装下一次闹钟 */
        g_clockWriteAsk = 0; /* 请求写入时钟 设为 0 */
        g_clockWriteValue = 0; /* 待写入的Unix秒 设为 0 */
    } /* 语句块结束 */
    Rtc_RailBack(); /* 闹钟后恢复12V并重设下一天 */
} /* 语句块结束 */

/* 每个节拍：先解析串口帧，再推进门、压机和称重。 */
void Sch_Motion(void) /* 定义函数 Sch_Motion */
{ /* 进入语句块 */
    if (g_linkARxCount || g_linkBRxCount) /* 若 串口1已收字节数 或者 串口2已收字节数 成立 */
    { /* 进入语句块 */
        Pkt_Consume(); /* 解析一帧主机报文 */

        if (g_linkARxCount) /* 若 串口1已收字节数 成立 */
        { /* 进入语句块 */
            g_linkARxCount = 0; /* 串口1已收字节数 设为 0 */
            memset(g_linkARx, 0, sizeof(g_linkARx)); /* 把这段内存清成 0 */
        } /* 语句块结束 */
        if (g_linkBRxCount) /* 若 串口2已收字节数 成立 */
        { /* 进入语句块 */
            g_linkBRxCount = 0; /* 串口2已收字节数 设为 0 */
            memset(g_linkBRx, 0, sizeof(g_linkBRx)); /* 把这段内存清成 0 */
        } /* 语句块结束 */
    } /* 语句块结束 */
    Seq_DoorCycle(); /* 推进舱门时序 */
    Seq_PressCycle(); /* 推进压机时序 */
    Seq_Weigh(); /* 执行当前称重任务 */
} /* 语句块结束 */

/* 每个节拍：采样电流和温度，刷新输入，并走电锁时序。 */
void Sch_Meter(void) /* 定义函数 Sch_Meter */
{ /* 进入语句块 */
    Adc_Grab(); /* 取走三路最新采样 */
    g_senseFiltered.thermCounts = Mavg_Ntc(g_senseRaw.thermCounts); /* 滤波后的热敏计数 取 对热敏计数做滑动平均 */
    g_senseFiltered.thermC = 10 * Ntc_Solve(g_senseFiltered.thermCounts); /* 滤波后的温度 设为 10 * Ntc_Solve(滤波后的热敏计数) */
    g_senseFiltered.pressAmp = (Mavg_Press(g_senseRaw.pressCounts) * SENSE_VOLT_PER_COUNT - 1.65) * SENSE_PRESS_GAIN; /* 滤波后的压机电流 设为 (Mavg_Press(压机电流原始值) * 每码对应电压 - 1.65) * 压机电流增益 */
    g_senseFiltered.doorAmp = (Mavg_Door(g_senseRaw.doorCounts) * SENSE_VOLT_PER_COUNT - 1.65) * SENSE_DOOR_GAIN; /* 滤波后的门电流 设为 (Mavg_Door(门电流原始值) * 每码对应电压 - 1.65) * 门电流增益 */
    Din_Latch(); /* 锁存并拆开全部输入 */
    Din_WatchFull(); /* 判断满箱是否持续成立 */
    Din_WatchCabinet(); /* 按柜门状态切断或送上市电 */
    if (g_lockPulseAsk) /* 若 请求开锁 成立 */
    { /* 进入语句块 */
        if (Drv_Lock()) /* 若 Drv_Lock() 成立 */
            g_lockPulseAsk = 0; /* 请求开锁 设为 0 */
    } /* 语句块结束 */
    Drv_LockGap(); /* 累计两次开锁的间隔 */
} /* 语句块结束 */
