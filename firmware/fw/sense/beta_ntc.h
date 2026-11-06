/*
 * 由 ADC 计数计算摄氏温度。
 */
#ifndef _BETA_NTC_H_ /* 头文件保护：尚未包含时才继续 */
#define _BETA_NTC_H_ /* 定义头文件保护宏 */

#include "app_boot.h" /* 包含 app_boot.h */

/* 按分压和 B 值公式把 ADC 计数换成摄氏温度。 */
float Ntc_Solve(uint16_t adc_val); /* 声明函数 Ntc_Solve */

#endif /* 编译条件结束 */
