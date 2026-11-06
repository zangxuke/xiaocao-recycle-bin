/*
 * 继电器、灯和电源脚。低电平吸合的脚在宏里已经按有效电平写好。
 */
#ifndef _COIL_DRV_H_ /* 头文件保护：尚未包含时才继续 */
#define _COIL_DRV_H_ /* 定义头文件保护宏 */

#include "app_boot.h" /* 包含 app_boot.h */
#include "profile_def.h" /* 包含 profile_def.h */
#include "json_seq.h" /* 包含 json_seq.h */

#define BEAT_PORT     GPIOB /* 宏：运行灯端口 */
#define BEAT_PIN      GPIO_Pin_13 /* 宏：运行灯引脚PB13 */
#define BEAT_CLK      RCC_APB2Periph_GPIOB /* 宏：运行灯时钟 */
#define FAULT_PORT     GPIOB /* 宏：故障灯端口 */
#define FAULT_PIN      GPIO_Pin_4 /* 宏：故障灯引脚PB4（NJTRST，需先关JTAG） */
#define FAULT_CLK      RCC_APB2Periph_GPIOB /* 宏：故障灯时钟 */

#define BeatLed_Dark      BEAT_PORT->BSRR = BEAT_PIN /* 宏：运行灯熄灭 */
#define BeatLed_Lit       BEAT_PORT->BRR = BEAT_PIN /* 宏：运行灯点亮 */
#define BeatLed_Flip   BEAT_PORT->ODR ^= BEAT_PIN /* 宏：运行灯翻转 */
#define FaultLed_Dark      FAULT_PORT->BSRR = FAULT_PIN /* 宏：故障灯熄灭 */
#define FaultLed_Lit       FAULT_PORT->BRR = FAULT_PIN /* 宏：故障灯点亮 */
#define FaultLed_Flip   FAULT_PORT->ODR ^= FAULT_PIN /* 宏：故障灯翻转 */

#define RAIL_PORT         GPIOB /* 宏：12V控制端口 */
#define RAIL_PIN          GPIO_Pin_1 /* 宏：12V控制引脚PB1 */
#define RAIL_CLK          RCC_APB2Periph_GPIOB /* 宏：12V控制时钟 */
#define MAINS_PORT        GPIOB /* 宏：市电控制端口 */
#define MAINS_PIN         GPIO_Pin_2 /* 宏：市电控制引脚PB2 */
#define MAINS_CLK         RCC_APB2Periph_GPIOB /* 宏：市电控制时钟 */
#define PRESS_A_PORT       GPIOB /* 宏：压机A端口 */
#define PRESS_A_PIN        GPIO_Pin_6 /* 宏：压机A引脚PB6 */
#define PRESS_A_CLK        RCC_APB2Periph_GPIOB /* 宏：压机A时钟 */
#define PRESS_B_PORT       GPIOB /* 宏：压机B端口 */
#define PRESS_B_PIN        GPIO_Pin_5 /* 宏：压机B引脚PB5 */
#define PRESS_B_CLK        RCC_APB2Periph_GPIOB /* 宏：压机B时钟 */
#define DOOR_RLY_PORT        GPIOB /* 宏：门继电器端口 */
#define DOOR_RLY_PIN         GPIO_Pin_10 /* 宏：门继电器引脚PB10 */
#define DOOR_RLY_CLK         RCC_APB2Periph_GPIOB /* 宏：门继电器时钟 */
#define DOOR_PWR_PORT       GPIOB /* 宏：门电源端口 */
#define DOOR_PWR_PIN        GPIO_Pin_11 /* 宏：门电源引脚PB11 */
#define DOOR_PWR_CLK        RCC_APB2Periph_GPIOB /* 宏：门电源时钟 */
#define LOCK_PORT        GPIOC /* 宏：电锁端口 */
#define LOCK_PIN         GPIO_Pin_13 /* 宏：电锁引脚PC13 */
#define LOCK_CLK         RCC_APB2Periph_GPIOC /* 宏：电锁时钟 */
#define LAMP_PORT       GPIOB /* 宏：照明端口 */
#define LAMP_PIN        GPIO_Pin_14 /* 宏：照明引脚PB14 */
#define LAMP_CLK        RCC_APB2Periph_GPIOB /* 宏：照明时钟 */
#define SPARE1_PORT            GPIOA /* 宏：备用输出1端口 */
#define SPARE1_PIN             GPIO_Pin_8 /* 宏：备用输出1引脚PA8 */
#define SPARE1_CLK             RCC_APB2Periph_GPIOA /* 宏：备用输出1时钟 */
#define SPARE2_PORT            GPIOB /* 宏：备用输出2端口 */
#define SPARE2_PIN             GPIO_Pin_15 /* 宏：备用输出2引脚PB15 */
#define SPARE2_CLK             RCC_APB2Periph_GPIOB /* 宏：备用输出2时钟 */

#define Rail_Cut          RAIL_PORT->BSRR = RAIL_PIN /* 宏：切断12V */
#define Rail_Feed           RAIL_PORT->BRR = RAIL_PIN /* 宏：送上12V */
#define Mains_Feed          MAINS_PORT->BSRR = MAINS_PIN /* 宏：送上市电 */
#define Mains_Cut         MAINS_PORT->BRR = MAINS_PIN /* 宏：切断市电 */
#define PressA_Close         PRESS_A_PORT->BSRR = PRESS_A_PIN /* 宏：压机A继电器吸合 */
#define PressA_Open        PRESS_A_PORT->BRR = PRESS_A_PIN /* 宏：压机A继电器断开 */
#define PressB_Close         PRESS_B_PORT->BSRR = PRESS_B_PIN /* 宏：压机B继电器吸合 */
#define PressB_Open        PRESS_B_PORT->BRR = PRESS_B_PIN /* 宏：压机B继电器断开 */
#define DoorRly_Close          DOOR_RLY_PORT->BSRR = DOOR_RLY_PIN /* 宏：门继电器吸合 */
#define DoorRly_Open         DOOR_RLY_PORT->BRR = DOOR_RLY_PIN /* 宏：门继电器断开 */
#define DoorPwr_Close         DOOR_PWR_PORT->BSRR = DOOR_PWR_PIN /* 宏：门电源打开 */
#define DoorPwr_Open        DOOR_PWR_PORT->BRR = DOOR_PWR_PIN /* 宏：门电源关闭 */
#define Lock_Close          LOCK_PORT->BSRR = LOCK_PIN /* 宏：电锁吸合 */
#define Lock_Open         LOCK_PORT->BRR = LOCK_PIN /* 宏：电锁松开 */
#define Lamp_Close         LAMP_PORT->BSRR = LAMP_PIN /* 宏：灯打开 */
#define Lamp_Open        LAMP_PORT->BRR = LAMP_PIN /* 宏：灯关闭 */
#define Spare1_Close              SPARE1_PORT->BSRR = SPARE1_PIN /* 宏：备用1打开 */
#define Spare1_Open             SPARE1_PORT->BRR = SPARE1_PIN /* 宏：备用1关闭 */
#define Spare2_Close              SPARE2_PORT->BSRR = SPARE2_PIN /* 宏：备用2打开 */
#define Spare2_Open             SPARE2_PORT->BRR = SPARE2_PIN /* 宏：备用2关闭 */

typedef enum /* 开始定义一个枚举类型 */
{ /* 进入语句块 */
	DIR_STOP = 0, /* 计算 停止 = 0, */
	DIR_FORWARD, /* 计算 正转, */
	DIR_REVERSE, /* 计算 反转, */
}DriveDir_t; /* 计算 DriveDir_t */

extern uint8_t g_doorLatchedDir; /* 声明外部对象 舱门已锁存方向 */
extern uint8_t g_pressAtHome; /* 声明外部对象 压机停在终点 */
extern uint8_t g_pressDirection; /* 声明外部对象 压机当前方向 */
extern uint8_t g_doorDirection; /* 声明外部对象 舱门当前方向 */
extern uint8_t g_lockPulseAsk; /* 声明外部对象 请求开锁 */

/* 初始化全部输出。关闭 JTAG、保留 SWD，默认处于安全状态。 */
void Drv_Pins(void); /* 声明函数 Drv_Pins */
/* 驱动压机：停、前进、后退。前进时重新装载自动回位时间。 */
void Drv_Press(DriveDir_t ctrl_state); /* 声明函数 Drv_Press */
/* 回位倒计时结束且停在终点时，自动再压一次。 */
void Drv_PressHome(void); /* 声明函数 Drv_PressHome */
/* 驱动舱门。方向变化才改继电器，避免重复吸合。 */
void Drv_Door(DriveDir_t ctrl_state); /* 声明函数 Drv_Door */
/* 电锁吸合约 300ms 后松开。返回 1 表示这一次已经松开。 */
uint8_t Drv_Lock(void); /* 声明函数 Drv_Lock */
/* 两次开锁至少间隔 3 秒。 */
void Drv_LockGap(void); /* 声明函数 Drv_LockGap */

#endif /* 编译条件结束 */
