/*
 * 周期任务声明，以及这些任务需要的模块头文件。
 */
#ifndef __SCH_SLOT_H /* 头文件保护：尚未包含时才继续 */
#define __SCH_SLOT_H /* 定义头文件保护宏 */

#include "bkp_time.h" /* 包含 bkp_time.h */
#include "din_shift.h" /* 包含 din_shift.h */
#include "coil_drv.h" /* 包含 coil_drv.h */
#include "com_dma.h" /* 包含 com_dma.h */
#include "json_seq.h" /* 包含 json_seq.h */
#include "adc_scan.h" /* 包含 adc_scan.h */
#include "box_avg.h" /* 包含 box_avg.h */
#include "beta_ntc.h" /* 包含 beta_ntc.h */
#include "app_boot.h" /* 包含 app_boot.h */

/* 500ms：喂狗、翻转运行灯、按请求写 RTC，并恢复被闹钟切断的 12V。 */
void Sch_Blink(void); /* 声明函数 Sch_Blink */
/* 每个节拍：先解析串口帧，再推进门、压机和称重。 */
void Sch_Motion(void); /* 声明函数 Sch_Motion */
/* 每个节拍：采样电流和温度，刷新输入，并走电锁时序。 */
void Sch_Meter(void); /* 声明函数 Sch_Meter */

#endif /* 编译条件结束 */
