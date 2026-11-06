/*
 * 采样通道和电流换算系数。电压减去 1.65V 中点后再乘增益。
 */
#ifndef _ADC_SCAN_H_ /* 头文件保护：尚未包含时才继续 */
#define _ADC_SCAN_H_ /* 定义头文件保护宏 */

#include "app_boot.h" /* 包含 app_boot.h */

#define PRESS_ADC_PORT         GPIOB /* 定义宏 PRESS_ADC_PORT */
#define PRESS_ADC_PIN          GPIO_Pin_0 /* 宏：压机电流采样引脚PB0 */
#define PRESS_ADC_RCC          RCC_APB2Periph_GPIOB /* 定义宏 PRESS_ADC_RCC */
#define DOOR_ADC_PORT         GPIOA /* 定义宏 DOOR_ADC_PORT */
#define DOOR_ADC_PIN          GPIO_Pin_0 /* 宏：门电流采样引脚PA0 */
#define DOOR_ADC_RCC          RCC_APB2Periph_GPIOA /* 定义宏 DOOR_ADC_RCC */
#define THERM_ADC_PORT               GPIOA /* 定义宏 THERM_ADC_PORT */
#define THERM_ADC_PIN                GPIO_Pin_1 /* 宏：温度采样引脚PA1 */
#define THERM_ADC_RCC                RCC_APB2Periph_GPIOA /* 定义宏 THERM_ADC_RCC */

#define SENSE_ADC                     ADC1 /* 定义宏 SENSE_ADC */
#define SENSE_ADC_RCC                    RCC_APB2Periph_ADC1 /* 定义宏 SENSE_ADC_RCC */
#define SENSE_RANK_COUNT                3 /* 宏：采样路数 */
#define SENSE_RANK_DOOR                    ADC_Channel_0 /* 定义宏 SENSE_RANK_DOOR */
#define SENSE_RANK_THERM                    ADC_Channel_1 /* 定义宏 SENSE_RANK_THERM */
#define SENSE_RANK_PRESS                    ADC_Channel_8 /* 定义宏 SENSE_RANK_PRESS */

#define SENSE_DATA_ADDR                ((uint32_t)ADC1_BASE + 0x4C) /* 定义宏 SENSE_DATA_ADDR */
#define SENSE_DMA                  DMA1_Channel1 /* 定义宏 SENSE_DMA */
#define SENSE_DMA_RCC                 RCC_AHBPeriph_DMA1 /* 定义宏 SENSE_DMA_RCC */

#define SENSE_VOLT_PER_COUNT  			 ((float)3.3/(1<<12)) /* 宏：每码对应电压 */
#define SENSE_PRESS_GAIN 	 37.87878 /* 宏：压机电流增益 */
#define SENSE_DOOR_GAIN 	 15.15151 /* 宏：门电流增益 */

typedef struct /* 开始定义一个结构体类型 */
{ /* 进入语句块 */
  uint16_t pressCounts; /* 定义 pressCounts */
  uint16_t doorCounts; /* 定义 doorCounts */
  uint16_t thermCounts; /* 定义 thermCounts */
}SenseRaw_t; /* 计算 SenseRaw_t */
extern SenseRaw_t g_senseRaw; /* 声明外部对象 原始采样 */

typedef struct /* 开始定义一个结构体类型 */
{ /* 进入语句块 */
  float pressAmp; /* 定义 pressAmp */
  float doorAmp; /* 定义 doorAmp */
  float thermC; /* 定义 thermC */
  uint16_t thermCounts; /* 定义 thermCounts */
}SenseValue_t; /* 计算 SenseValue_t */
extern SenseValue_t g_senseInstant; /* 声明外部对象 瞬时采样 */
extern SenseValue_t g_senseFiltered; /* 声明外部对象 滤波后采样 */

/* 模拟输入：门电流 PA0，温度 PA1，压机电流 PB0。 */
void Adc_Pins(void); /* 声明函数 Adc_Pins */
/* ADC1 扫描并连续转换，时钟 PCLK2/6，校准后启动。 */
void Adc_BringUp(void); /* 声明函数 Adc_BringUp */
/* 从 DMA 缓冲取出三路原始值，并换算瞬时电流。 */
void Adc_Grab(void); /* 声明函数 Adc_Grab */

#endif /* 编译条件结束 */
