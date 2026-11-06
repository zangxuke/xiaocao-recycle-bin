/*
 * 原芯片中断声明，当前 Keil 工程不编译它。
 */
#ifndef OLD_IRQ_H /* 头文件保护：尚未包含时才继续 */
#define OLD_IRQ_H /* 定义头文件保护宏 */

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
/* 串口 1 空闲中断，一帧结束后统计长度。 */
void USART1_IRQHandler(void); /* 声明函数 USART1_IRQHandler */
/* 串口 3 未接外设，入口仍转到同一处理函数。 */
void USART3_IRQHandler(void); /* 声明函数 USART3_IRQHandler */
void EINT1_IRQHandler(void); /* 声明函数 EINT1_IRQHandler */

#ifdef __cplusplus /* 若该宏已定义则编译后续代码 */
} /* 语句块结束 */
#endif /* 编译条件结束 */

#endif /* 编译条件结束 */
