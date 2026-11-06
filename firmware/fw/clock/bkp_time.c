/*
 * RTC。优先外部 32.768kHz，起不来就用内部 LSI。闹钟用来每天切断再恢复 12V。
 */
#include "bkp_time.h" /* 包含 bkp_time.h */

uint8_t g_clockOnInternal = 0; /* 定义 时钟改用内部源，初值为 0 */

/* 忙等若干微秒。计数由 SysTick 中断每 1us 减一。 */
extern void Busy_Us(uint32_t cnt); /* 声明函数 Busy_Us */
/* 备份域没有魔数时启动 LSE，超时则改用 LSI。 */
void Rtc_BringUp(void) /* 定义函数 Rtc_BringUp */
{ /* 进入语句块 */
    uint32_t crystalWait = 0; /* 定义 crystalWait，初值为 0 */

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE); /* 打开或关闭APB1外设时钟 */

    PWR_BackupAccessCmd(ENABLE); /* 允许访问备份域 */


    if (BKP_ReadBackupRegister(BKP_DR1) != CLOCK_MAGIC) { /* 若 BKP_ReadBackupRegister(BKP_DR1) 不等于 时钟已初始化魔数 成立 */
        crystalWait = CLOCK_CRYSTAL_WAIT; /* crystalWait 设为 CLOCK_CRYSTAL_WAIT */
        RCC_LSEConfig(RCC_LSE_ON); /* 控制外部32.768kHz晶振 */
        Busy_Us(2000000); /* 忙等指定微秒 */
        while(RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET) { /* 当 RCC_GetFlagStatus(RCC_FLAG_LSERDY) 等于 无效 时重复 */
            if ((crystalWait--) == 0) { /* 若 (crystalWait--) 等于 0 成立 */
                RCC_LSICmd(ENABLE); /* 控制内部低速时钟 */
                while(RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET); /* 当 RCC_GetFlagStatus(RCC_FLAG_LSIRDY) 等于 无效 时重复 */
                RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI); /* 选择RTC时钟源 */
                g_clockOnInternal = 1; /* 时钟改用内部源 设为 1 */
                break; /* 离开当前分支或循环 */
            } /* 语句块结束 */
        } /* 语句块结束 */
        if(!g_clockOnInternal) /* 若 !时钟改用内部源 成立 */
            RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE); /* 选择RTC时钟源 */

        RCC_RTCCLKCmd(ENABLE); /* 打开RTC时钟 */
        RTC_WaitForSynchro(); /* 等待RTC寄存器与APB同步 */
        RTC_WaitForLastTask(); /* 等待上一次RTC写操作完成 */
        if(!g_clockOnInternal) /* 若 !时钟改用内部源 成立 */
            RTC_SetPrescaler(32767); /* 设置RTC分频，使计数单位为1秒 */
        else /* 上述条件不成立时 */
            RTC_SetPrescaler(39999); /* 设置RTC分频，使计数单位为1秒 */
        RTC_WaitForLastTask(); /* 等待上一次RTC写操作完成 */
        RTC_SetCounter(0); /* 设置RTC当前秒计数 */
        RTC_WaitForLastTask(); /* 等待上一次RTC写操作完成 */
        RTC_ITConfig(RTC_IT_ALR, ENABLE); /* 打开RTC闹钟中断 */
        RTC_WaitForLastTask(); /* 等待上一次RTC写操作完成 */
        Nvic_Hook(RTC_IRQn, 2, 0); /* 按优先级打开这条中断 */
        if(!g_clockOnInternal) /* 若 !时钟改用内部源 成立 */
            BKP_WriteBackupRegister(BKP_DR1, CLOCK_MAGIC); /* 写入备份寄存器 */
    } /* 语句块结束 */
    else { /* 上述条件不成立时 */
        RCC_RTCCLKCmd(ENABLE); /* 打开RTC时钟 */
        RTC_WaitForSynchro(); /* 等待RTC寄存器与APB同步 */
        RTC_WaitForLastTask(); /* 等待上一次RTC写操作完成 */
        RTC_ITConfig(RTC_IT_ALR, ENABLE); /* 打开RTC闹钟中断 */
        RTC_WaitForLastTask(); /* 等待上一次RTC写操作完成 */
        Nvic_Hook(RTC_IRQn, 2, 0); /* 按优先级打开这条中断 */
    } /* 语句块结束 */
} /* 语句块结束 */

uint8_t g_clockWriteAsk = 0; /* 定义 请求写入时钟，初值为 0 */
uint32_t g_clockWriteValue = 0; /* 定义 待写入的Unix秒，初值为 0 */
/* 把 RTC 计数器写成指定的 Unix 秒。 */
void Rtc_Stamp(uint32_t UnixTime) /* 定义函数 Rtc_Stamp */
{ /* 进入语句块 */
    RTC_SetCounter(UnixTime); /* 设置RTC当前秒计数 */
    RTC_WaitForLastTask(); /* 等待上一次RTC写操作完成 */
} /* 语句块结束 */

/* 按参数中的时分，把下一次闹钟设到今天或明天。 */
void Rtc_Daily(void) /* 定义函数 Rtc_Daily */
{ /* 进入语句块 */
    if(!g_profile.railEnable) /* 若 !定时断电开关 成立 */
        return; /* 从当前函数返回 */

    uint32_t nowSeconds = 0, alarmSeconds = 0, alarmDelta = 0; /* 定义 nowSeconds，初值为 0, alarmSeconds = 0, alarmDelta = 0 */
    uint32_t NowTime = RTC_GetCounter(); /* 定义 NowTime，读取RTC当前秒计数 */

    Epoch_Split(NowTime, &g_calendar, 0); /* Unix秒转成东八区日历 */
    nowSeconds   = g_calendar.hour * 3600 + g_calendar.minute * 60; /* nowSeconds 设为 当前日历.hour * 3600 + 当前日历.minute * 60 */
    alarmSeconds = g_profile.railHour * 3600 + g_profile.railMinute * 60; /* alarmSeconds 设为 断电小时 * 3600 + 断电分钟 * 60 */
    if(nowSeconds >= alarmSeconds) /* 若 nowSeconds 不小于 alarmSeconds 成立 */
        alarmDelta = 86400 - nowSeconds + alarmSeconds; /* alarmDelta 设为 86400 - nowSeconds + alarmSeconds */
    else if(nowSeconds < alarmSeconds) /* 否则若 nowSeconds 小于 alarmSeconds 成立 */
        alarmDelta = alarmSeconds - nowSeconds; /* alarmDelta 设为 alarmSeconds - nowSeconds */

    RTC_SetAlarm(NowTime + alarmDelta); /* 设置下一次闹钟的秒计数 */
    RTC_WaitForLastTask(); /* 等待上一次RTC写操作完成 */
} /* 语句块结束 */

uint8_t g_clockAlarmSeen = 0; /* 定义 闹钟已触发，初值为 0 */
/* 闹钟到达时切断 12V，并记下待恢复标志。 */
void Rtc_Alarm(void) /* 定义函数 Rtc_Alarm */
{ /* 进入语句块 */
    if(RTC_GetITStatus(RTC_IT_ALR)) /* 若 RTC_GetITStatus(RTC_IT_ALR) 成立 */
    { /* 进入语句块 */
        if(g_profile.railEnable) /* 若 定时断电开关 成立 */
            Rail_Cut; /* 执行 切断12V */
        g_clockAlarmSeen = 1; /* 闹钟已触发 设为 1 */
        RTC_ClearITPendingBit(RTC_IT_ALR); /* 清除RTC闹钟挂起 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 切断几个节拍后重新送上 12V，再把闹钟推到约 24 小时后。 */
void Rtc_RailBack(void) /* 定义函数 Rtc_RailBack */
{ /* 进入语句块 */
    static uint8_t time = 0; /* 定义 time，初值为 0 */

    if(g_clockAlarmSeen && time <= 6) { /* 若 闹钟已触发 并且 time 不大于 6 成立 */
        time ++; /* 更新 time */
    } /* 语句块结束 */
    if(time >= 6) { /* 若 time 不小于 6 成立 */
        if(g_profile.railEnable) /* 若 定时断电开关 成立 */
            Rail_Feed; /* 执行 送上12V */
        g_clockAlarmSeen = 0; /* 闹钟已触发 设为 0 */
        time = 0; /* time 设为 0 */

        uint32_t NowTime = RTC_GetCounter(); /* 定义 NowTime，读取RTC当前秒计数 */
        RTC_SetAlarm(NowTime + 86400 - 3); /* 设置下一次闹钟的秒计数 */
        RTC_WaitForLastTask(); /* 等待上一次RTC写操作完成 */
    } /* 语句块结束 */
} /* 语句块结束 */
