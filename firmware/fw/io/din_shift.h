/*
 * 移位输入和直连输入的引脚、位定义。
 */
#ifndef _DIN_SHIFT_H_ /* 头文件保护：尚未包含时才继续 */
#define _DIN_SHIFT_H_ /* 定义头文件保护宏 */

#include "app_boot.h" /* 包含 app_boot.h */
#include "profile_def.h" /* 包含 profile_def.h */
#include "coil_drv.h" /* 包含 coil_drv.h */
#include "json_seq.h" /* 包含 json_seq.h */
#include "adc_scan.h" /* 包含 adc_scan.h */

#define SHIFT_CHIP_COUNT 					            1 /* 定义宏 SHIFT_CHIP_COUNT */
#define SHIFT_BIT_COUNT			              8*SHIFT_CHIP_COUNT /* 定义宏 SHIFT_BIT_COUNT */

#define SHIFT_LOAD_PORT                   GPIOB /* 宏：移位锁存端口 */
#define SHIFT_LOAD_PIN                    GPIO_Pin_9 /* 宏：移位锁存引脚PB9 */
#define SHIFT_LOAD_RCC                    RCC_APB2Periph_GPIOB /* 定义宏 SHIFT_LOAD_RCC */
#define SHIFT_CLOCK_PORT                   GPIOB /* 宏：移位时钟端口 */
#define SHIFT_CLOCK_PIN                    GPIO_Pin_8 /* 宏：移位时钟引脚PB8 */
#define SHIFT_CLOCK_RCC                    RCC_APB2Periph_GPIOB /* 定义宏 SHIFT_CLOCK_RCC */
#define SHIFT_DATA_PORT                   GPIOB /* 宏：移位数据端口 */
#define SHIFT_DATA_PIN                    GPIO_Pin_7 /* 宏：移位数据引脚PB7 */
#define SHIFT_DATA_RCC                    RCC_APB2Periph_GPIOB /* 定义宏 SHIFT_DATA_RCC */

#define ShiftLoad_High                      SHIFT_LOAD_PORT->BSRR = SHIFT_LOAD_PIN /* 宏：移位锁存拉高 */
#define ShiftLoad_Low                      SHIFT_LOAD_PORT->BRR = SHIFT_LOAD_PIN /* 宏：移位锁存拉低 */
#define ShiftClock_High                      SHIFT_CLOCK_PORT->BSRR = SHIFT_CLOCK_PIN /* 宏：移位时钟拉高 */
#define ShiftClock_Low                      SHIFT_CLOCK_PORT->BRR = SHIFT_CLOCK_PIN /* 宏：移位时钟拉低 */

#define PINCH_PORT            GPIOA /* 宏：防夹端口 */
#define PINCH_PIN             GPIO_Pin_15 /* 宏：防夹引脚PA15（JTDI，需先关JTAG） */
#define PINCH_CLK             RCC_APB2Periph_GPIOA /* 定义宏 PINCH_CLK */
#define CABINET_PORT            GPIOB /* 宏：柜门端口 */
#define CABINET_PIN             GPIO_Pin_3 /* 宏：柜门引脚PB3（JTDO，需先关JTAG） */
#define CABINET_CLK             RCC_APB2Periph_GPIOB /* 定义宏 CABINET_CLK */

typedef struct /* 开始定义一个结构体类型 */
{ /* 进入语句块 */
	uint8_t bitSmoke; /* 定义 bitSmoke */
	uint8_t bitFull; /* 定义 bitFull */
	uint8_t bitHome; /* 定义 bitHome */
	uint8_t bitEnd; /* 定义 bitEnd */
	uint8_t bitSpare1; /* 定义 bitSpare1 */
	uint8_t bitSpare2; /* 定义 bitSpare2 */
	uint8_t bitSpare3; /* 定义 bitSpare3 */
	uint8_t bitRecycle; /* 定义 bitRecycle */
}ShiftBits_t; /* 计算 ShiftBits_t */
extern ShiftBits_t g_shiftImage; /* 声明外部对象 移位寄存器位 */

typedef struct /* 开始定义一个结构体类型 */
{ /* 进入语句块 */
	uint8_t smoke; /* 定义 smoke */
	uint8_t full; /* 定义 full */
	uint8_t pressHome; /* 定义 pressHome */
	uint8_t pressEnd; /* 定义 pressEnd */
  uint8_t recycleHeld; /* 定义 recycleHeld */
  uint8_t pinch; /* 定义 pinch */
  uint8_t cabinetOpen; /* 定义 cabinetOpen */
	uint8_t spare1; /* 定义 spare1 */
	uint8_t spare2; /* 定义 spare2 */
	uint8_t spare3; /* 定义 spare3 */
}InputImage_t; /* 计算 InputImage_t */
extern InputImage_t g_inputs; /* 声明外部对象 输入映像 */

extern uint8_t g_fullDetectArm; /* 声明外部对象 满箱检测允许 */
/* 忙等若干微秒。计数由 SysTick 中断每 1us 减一。 */
extern void Busy_Us(uint32_t cnt); /* 声明函数 Busy_Us */

/* 初始化移位寄存器时钟、锁存，以及防夹、柜门输入。 */
void Din_Pins(void); /* 声明函数 Din_Pins */
/* 读一次移位数据，拆成烟感、满箱、原点和终点等标志。 */
void Din_Latch(void); /* 声明函数 Din_Latch */
/* 压机停止后，满箱信号连续约 8 秒才认为满箱。 */
void Din_WatchFull(void); /* 声明函数 Din_WatchFull */
/* 柜门打开时切断市电，并停止压机。 */
void Din_WatchCabinet(void); /* 声明函数 Din_WatchCabinet */

#endif /* 编译条件结束 */
