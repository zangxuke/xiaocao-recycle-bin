/*
 * 协作式调度。TIM3 每 10ms 加一拍，主循环检查到期任务。
 */
#include "sch_table.h" /* 包含 sch_table.h */

volatile uint64_t g_tickNow = 0; /* 定义 当前10毫秒节拍，初值为 0 */

JobSlot_t g_jobs[] = { /* 定义 任务表，初值为 { */

    {Sch_Blink, 0, 50}, /* 计算 {Sch_Blink, 0, 50}, */

    {Sch_Meter, 0, 1}, /* 计算 {Sch_Meter, 0, 1}, */

    {Sch_Motion, 0, 1}, /* 计算 {Sch_Motion, 0, 1}, */
}; /* 语句块结束 */

/* 把 TIM3 配成 100Hz。APB1 为 36MHz 时定时器时钟是 72MHz。 */
void Sch_Arm(void) /* 定义函数 Sch_Arm */
{ /* 进入语句块 */
    TIM_TimeBaseInitTypeDef tmrBaseConfig; /* 定义 tmrBaseConfig */

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE); /* 打开或关闭APB1外设时钟 */

    TIM_TimeBaseStructInit(&tmrBaseConfig); /* 先把定时器配置恢复成默认值 */
    tmrBaseConfig.TIM_CounterMode = TIM_CounterMode_Up; /* tmrBaseConfig.TIM_CounterMode 设为 TIM_CounterMode_Up */
    tmrBaseConfig.TIM_ClockDivision = TIM_CKD_DIV1; /* tmrBaseConfig.TIM_ClockDivision 设为 TIM_CKD_DIV1 */


    tmrBaseConfig.TIM_Period = 100 - 1; /* tmrBaseConfig.TIM_Period 设为 100 - 1 */
    tmrBaseConfig.TIM_Prescaler = 7200 - 1; /* tmrBaseConfig.TIM_Prescaler 设为 7200 - 1 */
    tmrBaseConfig.TIM_RepetitionCounter = 0; /* tmrBaseConfig.TIM_RepetitionCounter 设为 0 */
    TIM_TimeBaseInit(TIM3, &tmrBaseConfig); /* 写入定时器时基 */

    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE); /* 打开定时器更新中断 */
    Nvic_Hook(TIM3_IRQn, 0x02, 0x01); /* 按优先级打开这条中断 */

    TIM_Cmd(TIM3, ENABLE); /* 启动定时器 */
} /* 语句块结束 */

/* 更新中断有效时把节拍加一。 */
void Sch_Tick(void) /* 定义函数 Sch_Tick */
{ /* 进入语句块 */
    if (TIM_GetITStatus(TIM3, TIM_IT_Update)) /* 若 TIM_GetITStatus(定时器3, TIM_IT_Update) 成立 */
    { /* 进入语句块 */
        g_tickNow++; /* 更新 当前10毫秒节拍 */
        TIM_ClearITPendingBit(TIM3, TIM_IT_Update); /* 清除定时器中断挂起 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 读取当前 10ms 节拍。 */
static uint64_t Sch_Now(void) /* 定义函数 Sch_Now */
{ /* 进入语句块 */
    return g_tickNow; /* 返回 当前10毫秒节拍 */
} /* 语句块结束 */

/* 主循环调用。到期任务执行一次，并预约下一次。 */
void Sch_Pump(void) /* 定义函数 Sch_Pump */
{ /* 进入语句块 */
    for (uint8_t i = 0; i < COUNT_OF(g_jobs); i++) /* 按括号中的初值、条件和步进循环 */
    { /* 进入语句块 */
        if (g_jobs[i].uNextTick <= Sch_Now()) /* 若 任务表[i].uNextTick 不大于 Sch_Now() 成立 */
        { /* 进入语句块 */
            g_jobs[i].uNextTick += g_jobs[i].uLenTick; /* 任务表[i].uNextTick + 设为 任务表[i].uLenTick */
            g_jobs[i].fTask(); /* 计算 任务表[i].fTask() */
        } /* 语句块结束 */
    } /* 语句块结束 */
} /* 语句块结束 */
