/*
 * 本工程启用的标准外设头文件。文件名不能改，stm32f10x.h 按这个名字包含它。
 */
#ifndef __STM32F10x_CONF_H /* 头文件保护：尚未包含时才继续 */
#define __STM32F10x_CONF_H /* 定义头文件保护宏 */

#include "stm32f10x_adc.h" /* 包含 stm32f10x_adc.h */
#include "stm32f10x_bkp.h" /* 包含 stm32f10x_bkp.h */
#include "stm32f10x_dma.h" /* 包含 stm32f10x_dma.h */
#include "stm32f10x_flash.h" /* 包含 stm32f10x_flash.h */
#include "stm32f10x_gpio.h" /* 包含 stm32f10x_gpio.h */
#include "stm32f10x_iwdg.h" /* 包含 stm32f10x_iwdg.h */
#include "stm32f10x_pwr.h" /* 包含 stm32f10x_pwr.h */
#include "stm32f10x_rcc.h" /* 包含 stm32f10x_rcc.h */
#include "stm32f10x_rtc.h" /* 包含 stm32f10x_rtc.h */
#include "stm32f10x_tim.h" /* 包含 stm32f10x_tim.h */
#include "stm32f10x_usart.h" /* 包含 stm32f10x_usart.h */
#include "misc.h" /* 包含 misc.h */

#ifdef  USE_FULL_ASSERT /* 若该宏已定义则编译后续代码 */
  #define assert_param(expr) ((expr) ? (void)0 : assert_failed((uint8_t *)__FILE__, __LINE__)) /* 定义宏 assert_param */
  void assert_failed(uint8_t* file, uint32_t line); /* 声明函数 assert_failed */
#else /* 编译条件的另一支 */
  #define assert_param(expr) ((void)0) /* 定义宏 assert_param */
#endif /* 编译条件结束 */

#endif /* 编译条件结束 */
