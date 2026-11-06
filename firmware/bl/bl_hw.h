/*
 * 硬件层：时钟、毫秒计时、两路串口收发、备份寄存器升级标志、跳转到应用。
 */
#ifndef _BL_HW_H_
#define _BL_HW_H_

#include "stm32f10x.h"

/* 时钟、SysTick、两路串口。上电先调用一次。 */
void Bl_HwInit(void);
/* 上电后经过的毫秒数，溢出回绕后仍然可做差比较。 */
uint32_t Bl_Ms(void);
/* 忙等若干毫秒。 */
void Bl_DelayMs(uint32_t ms);
/* 当前实际主频，串口波特率按它算分频。 */
uint32_t Bl_Clock(void);

/* 串口编号：1=USART1(PA9/PA10)，2=USART2(PA2/PA3，PB12 为 485 方向脚)。 */
void Bl_PortSend(uint8_t port, const uint8_t *buf, uint16_t len);
/* 收一个字节，成功返回 1，超时返回 0。 */
uint8_t Bl_PortRecv(uint8_t port, uint8_t *byte, uint32_t timeoutMs);
/* 丢掉接收寄存器里残留的字节。 */
void Bl_PortFlush(uint8_t port);

/* 读升级标志，等于 BL_FLAG_MAGIC 表示应用请求过升级。 */
uint16_t Bl_FlagRead(void);
/* 写升级标志。 */
void Bl_FlagWrite(uint16_t value);

/* 喂狗。应用开过的独立看门狗在软复位后仍可能计数，必须一直喂；
 * 冷启动时狗本来没开，写重载命令没有任何副作用，所以本函数可以无条件调用。 */
void Bl_WdgFeed(void);

/* 校验并跳转到应用区。成功不返回，失败返回 0。 */
uint8_t Bl_JumpToApp(void);

#endif
