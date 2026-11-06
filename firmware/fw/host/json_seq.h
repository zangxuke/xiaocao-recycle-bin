/*
 * 主机动作状态、称重任务和两条运动槽。
 */
#ifndef _JSON_SEQ_H_ /* 头文件保护：尚未包含时才继续 */
#define _JSON_SEQ_H_ /* 定义头文件保护宏 */

#include <math.h> /* 包含 math.h */
#include <string.h> /* 包含 string.h */
#include "cJSON.h" /* 包含 cJSON.h */
#include "com_dma.h" /* 包含 com_dma.h */
#include "profile_def.h" /* 包含 profile_def.h */
#include "bkp_time.h" /* 包含 bkp_time.h */
#include "din_shift.h" /* 包含 din_shift.h */
#include "coil_drv.h" /* 包含 coil_drv.h */
#include "hx_bit.h" /* 包含 hx_bit.h */
#include "nvm_page.h" /* 包含 nvm_page.h */
#include "dec_scan.h" /* 包含 dec_scan.h */

typedef enum { /* 开始定义一个枚举类型 */
    KIND_NUMBER, /* 计算 数字应答, */
    KIND_TEXT /* 执行 文本应答 */
}HostKind_t; /* 计算 HostKind_t */

typedef enum /* 开始定义一个枚举类型 */
{ /* 进入语句块 */
	HOST_STOP = 0, /* 计算 停止状态 = 0, */
	HOST_START, /* 计算 启动状态, */
	HOST_MOVING, /* 计算 运动中, */
  HOST_DONE, /* 计算 动作完成, */
  HOST_HOLD, /* 计算 防夹保持, */
  HOST_MANUAL, /* 计算 需人工处理, */
}HostMotion_t; /* 计算 HostMotion_t */

typedef struct /* 开始定义一个结构体类型 */
{ /* 进入语句块 */
	uint8_t armed; /* 定义 armed */
	uint8_t command; /* 定义 command */
  uint16_t elapsed; /* 定义 elapsed */
}MotionSlot_t; /* 计算 MotionSlot_t */
extern MotionSlot_t g_doorMotion; /* 声明外部对象 舱门动作槽 */
extern MotionSlot_t g_pressMotion; /* 声明外部对象 压机动作槽 */

typedef enum /* 开始定义一个枚举类型 */
{ /* 进入语句块 */
  JOB_IDLE = 0, /* 计算 称重空闲 = 0, */
	JOB_ZERO, /* 计算 校准零点, */
	JOB_SPAN, /* 计算 校准量程, */
	JOB_DROP, /* 计算 投放称重, */
  JOB_QUERY, /* 计算 查询重量, */
  JOB_TARE, /* 计算 去皮, */
  JOB_BASE, /* 计算 记录开门重量, */
}ScaleJob_t; /* 计算 ScaleJob_t */

extern float g_openLoad; /* 声明外部对象 开门时重量 */
extern float g_spanLoad; /* 声明外部对象 标定砝码重量 */
extern uint8_t g_scaleJob; /* 声明外部对象 当前称重任务 */

/* 解析一帧 JSON。不是 JSON 时，readflash 用来打印参数。 */
void Pkt_Consume(void); /* 声明函数 Pkt_Consume */
/* 舱门时序。防夹会反向；过流或到位也会停机。 */
void Seq_DoorCycle(void); /* 声明函数 Seq_DoorCycle */
/* 压机时序。到位、过流或回收键松开都会停机。 */
void Seq_PressCycle(void); /* 声明函数 Seq_PressCycle */
/* 执行零点、标定、去皮或读数。一次只做一个任务。 */
void Seq_Weigh(void); /* 声明函数 Seq_Weigh */

#endif /* 编译条件结束 */
