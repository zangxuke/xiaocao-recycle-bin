/*
 * 应用层公共入口。这里只引出芯片头文件和中断配置函数。
 */
#ifndef APP_BOOT_H /* 头文件保护：尚未包含时才继续 */
#define APP_BOOT_H /* 定义头文件保护宏 */

#ifdef __cplusplus /* 若该宏已定义则编译后续代码 */
  extern "C" { /* 计算 extern "C" { */
#endif /* 编译条件结束 */

#include "stm32f10x.h" /* 包含 stm32f10x.h */

/* 打开一条中断，并设置抢占优先级和子优先级。 */
void Nvic_Hook(uint8_t irq, uint8_t pre, uint8_t sub); /* 声明函数 Nvic_Hook */

#ifdef __cplusplus /* 若该宏已定义则编译后续代码 */
} /* 语句块结束 */
#endif /* 编译条件结束 */

#endif /* 编译条件结束 */
