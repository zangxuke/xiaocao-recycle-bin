/*
 * 本工程用到的中断服务函数声明。
 */
#ifndef IRQ_BIND_H /* 头文件保护：尚未包含时才继续 */
#define IRQ_BIND_H /* 定义头文件保护宏 */

#ifdef __cplusplus /* 若该宏已定义则编译后续代码 */
  extern "C" { /* 计算 extern "C" { */
#endif /* 编译条件结束 */

#include "app_boot.h" /* 包含 app_boot.h */

/* 不可屏蔽中断，本工程不处理。 */
void NMI_Handler(void); /* 声明函数 NMI_Handler */
/* 硬件故障后停住，便于调试器停在这里。 */
void HardFault_Handler(void); /* 声明函数 HardFault_Handler */
/* 存储器管理故障，停住。 */
void MemManage_Handler(void); /* 声明函数 MemManage_Handler */
/* 总线故障，停住。 */
void BusFault_Handler(void); /* 声明函数 BusFault_Handler */
/* 用法故障，停住。 */
void UsageFault_Handler(void); /* 声明函数 UsageFault_Handler */
/* 系统服务调用，未使用。 */
void SVC_Handler(void); /* 声明函数 SVC_Handler */
/* 调试监视，未使用。 */
void DebugMon_Handler(void); /* 声明函数 DebugMon_Handler */
/* 可悬挂请求，未使用。 */
void PendSV_Handler(void); /* 声明函数 PendSV_Handler */
/* 1us 节拍，只给 Busy_Us 倒计时。 */
void SysTick_Handler(void); /* 声明函数 SysTick_Handler */
/* RTC 闹钟中断，转到 Rtc_Alarm。 */
void RTC_IRQHandler(void); /* 声明函数 RTC_IRQHandler */
/* 串口 1 空闲中断，一帧结束后统计长度。 */
void USART1_IRQHandler(void); /* 声明函数 USART1_IRQHandler */
/* 串口 2 空闲中断，一帧结束后统计长度。 */
void USART2_IRQHandler(void); /* 声明函数 USART2_IRQHandler */
/* 串口 3 未接外设，入口仍转到同一处理函数。 */
void USART3_IRQHandler(void); /* 声明函数 USART3_IRQHandler */
/* 10ms 定时中断，推进任务节拍。 */
void TIM3_IRQHandler(void); /* 声明函数 TIM3_IRQHandler */

#ifdef __cplusplus /* 若该宏已定义则编译后续代码 */
} /* 语句块结束 */
#endif /* 编译条件结束 */

#endif /* 编译条件结束 */
