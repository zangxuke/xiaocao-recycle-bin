/*
 * 中断入口。向量名必须与启动文件一致，不能改。
 * SysTick 只负责微秒延时，TIM3 负责任务节拍。
 */
#include "irq_bind.h" /* 包含 irq_bind.h */
#include "bkp_time.h" /* 包含 bkp_time.h */
#include "com_dma.h" /* 包含 com_dma.h */
#include "sch_table.h" /* 包含 sch_table.h */

extern volatile uint32_t g_waitTicks; /* 声明外部对象 微秒剩余计数 */

/* 打开一条中断，并设置抢占优先级和子优先级。 */
void Nvic_Hook(uint8_t irq, uint8_t pre, uint8_t sub) /* 定义函数 Nvic_Hook */
{ /* 进入语句块 */
    NVIC_InitTypeDef nvicInit; /* 定义 nvicInit */

    nvicInit.NVIC_IRQChannel = irq; /* nvicInit.NVIC_IRQChannel 设为 irq */
    nvicInit.NVIC_IRQChannelPreemptionPriority = pre; /* nvicInit.NVIC_IRQChannelPreemptionPriority 设为 pre */
    nvicInit.NVIC_IRQChannelSubPriority = sub; /* nvicInit.NVIC_IRQChannelSubPriority 设为 sub */
    nvicInit.NVIC_IRQChannelCmd = ENABLE; /* nvicInit.NVIC_IRQChannelCmd 执行 使能 */
    NVIC_Init(&nvicInit); /* 把中断优先级写入NVIC */
} /* 语句块结束 */

/* 不可屏蔽中断，本工程不处理。 */
void NMI_Handler(void) /* 定义函数 NMI_Handler */
{ /* 进入语句块 */
} /* 语句块结束 */

/* 硬件故障后停住，便于调试器停在这里。 */
void HardFault_Handler(void) /* 定义函数 HardFault_Handler */
{ /* 进入语句块 */
    while (1) /* 无限循环 */
    { /* 进入语句块 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 存储器管理故障，停住。 */
void MemManage_Handler(void) /* 定义函数 MemManage_Handler */
{ /* 进入语句块 */
    while (1) /* 无限循环 */
    { /* 进入语句块 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 总线故障，停住。 */
void BusFault_Handler(void) /* 定义函数 BusFault_Handler */
{ /* 进入语句块 */
    while (1) /* 无限循环 */
    { /* 进入语句块 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 用法故障，停住。 */
void UsageFault_Handler(void) /* 定义函数 UsageFault_Handler */
{ /* 进入语句块 */
    while (1) /* 无限循环 */
    { /* 进入语句块 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 系统服务调用，未使用。 */
void SVC_Handler(void) /* 定义函数 SVC_Handler */
{ /* 进入语句块 */
} /* 语句块结束 */

/* 调试监视，未使用。 */
void DebugMon_Handler(void) /* 定义函数 DebugMon_Handler */
{ /* 进入语句块 */
} /* 语句块结束 */

/* 可悬挂请求，未使用。 */
void PendSV_Handler(void) /* 定义函数 PendSV_Handler */
{ /* 进入语句块 */
} /* 语句块结束 */

/* 1us 节拍，只给 Busy_Us 倒计时。 */
void SysTick_Handler(void) /* 定义函数 SysTick_Handler */
{ /* 进入语句块 */
    if (g_waitTicks != 0) /* 若 微秒剩余计数 不等于 0 成立 */
    { /* 进入语句块 */
        g_waitTicks--; /* 更新 微秒剩余计数 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* RTC 闹钟中断，转到 Rtc_Alarm。 */
void RTC_IRQHandler(void) /* 定义函数 RTC_IRQHandler */
{ /* 进入语句块 */
    Rtc_Alarm(); /* 处理闹钟中断 */
} /* 语句块结束 */

/* 串口 1 空闲中断，一帧结束后统计长度。 */
void USART1_IRQHandler(void) /* 定义函数 USART1_IRQHandler */
{ /* 进入语句块 */
    Com_Idle(); /* 空闲中断里结算本帧长度 */
} /* 语句块结束 */

/* 串口 2 空闲中断，一帧结束后统计长度。 */
void USART2_IRQHandler(void) /* 定义函数 USART2_IRQHandler */
{ /* 进入语句块 */
    Com_Idle(); /* 空闲中断里结算本帧长度 */
} /* 语句块结束 */

/* 串口 3 未接外设，入口仍转到同一处理函数。 */
void USART3_IRQHandler(void) /* 定义函数 USART3_IRQHandler */
{ /* 进入语句块 */
    Com_Idle(); /* 空闲中断里结算本帧长度 */
} /* 语句块结束 */

/* 10ms 定时中断，推进任务节拍。 */
void TIM3_IRQHandler(void) /* 定义函数 TIM3_IRQHandler */
{ /* 进入语句块 */
    Sch_Tick(); /* 节拍加一 */
} /* 语句块结束 */
