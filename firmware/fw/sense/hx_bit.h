/*
 * 称重传感器引脚。增益脉冲个数决定通道和增益。
 */
#ifndef _HX_BIT_H_ /* 头文件保护：尚未包含时才继续 */
#define _HX_BIT_H_ /* 定义头文件保护宏 */

#include "app_boot.h" /* 包含 app_boot.h */
#include "profile_def.h" /* 包含 profile_def.h */

#define SCALE_CLK_PORT      GPIOA /* 宏：称重时钟端口 */
#define SCALE_CLK_PIN       GPIO_Pin_12 /* 宏：称重时钟引脚PA12 */
#define SCALE_CLK_RCC       RCC_APB2Periph_GPIOA /* 定义宏 SCALE_CLK_RCC */
#define SCALE_DAT_PORT     GPIOA /* 宏：称重数据端口 */
#define SCALE_DAT_PIN      GPIO_Pin_11 /* 宏：称重数据引脚PA11 */
#define SCALE_DAT_RCC      RCC_APB2Periph_GPIOA /* 定义宏 SCALE_DAT_RCC */

#define ScaleClk_High         SCALE_CLK_PORT->BSRR = SCALE_CLK_PIN /* 宏：称重时钟拉高 */
#define ScaleClk_Low         SCALE_CLK_PORT->BRR = SCALE_CLK_PIN /* 宏：称重时钟拉低 */

#define SCALE_GAIN_HI        1 /* 宏：高增益 */
#define SCALE_GAIN_MID         2 /* 定义宏 SCALE_GAIN_MID */
#define SCALE_GAIN_LO         3 /* 定义宏 SCALE_GAIN_LO */

/* 忙等若干微秒。计数由 SysTick 中断每 1us 减一。 */
extern void Busy_Us(uint32_t cnt); /* 声明函数 Busy_Us */

/* HX711 引脚：PA12 时钟，PA11 数据。 */
void Hx_Pins(void); /* 声明函数 Hx_Pins */
/* 空秤平均 10 次作为零点。没准备好时返回 0。 */
uint8_t Hx_Zero(void); /* 声明函数 Hx_Zero */
/* 用已知重量平均 10 次，计算码值到重量的比例。 */
uint8_t Hx_Span(float weight); /* 声明函数 Hx_Span */
/* 按零点和比例换算克重。传感器忙时返回负数，表示这次无效。 */
float Hx_Grams(uint8_t sample_num); /* 声明函数 Hx_Grams */

#endif /* 编译条件结束 */
