/*
 * 备份域魔数和时钟操作。魔数在 BKP_DR1，值为 0x5A5A。
 */
#ifndef _BKP_TIME_H_ /* 头文件保护：尚未包含时才继续 */
#define _BKP_TIME_H_ /* 定义头文件保护宏 */

#include "app_boot.h" /* 包含 app_boot.h */
#include "profile_def.h" /* 包含 profile_def.h */
#include "coil_drv.h" /* 包含 coil_drv.h */
#include "civil_time.h" /* 包含 civil_time.h */

#define CLOCK_MAGIC           0x5A5A /* 宏：时钟已初始化魔数 */
#define CLOCK_CRYSTAL_WAIT         ((uint32_t)0x1000) /* 定义宏 CLOCK_CRYSTAL_WAIT */
#define CLOCK_SYNC_WAIT        ((uint32_t)0x2000) /* 定义宏 CLOCK_SYNC_WAIT */

extern uint8_t g_clockOnInternal; /* 声明外部对象 时钟改用内部源 */
extern uint8_t g_clockWriteAsk; /* 声明外部对象 请求写入时钟 */
extern uint32_t g_clockWriteValue; /* 声明外部对象 待写入的Unix秒 */

/* 备份域没有魔数时启动 LSE，超时则改用 LSI。 */
void Rtc_BringUp(void); /* 声明函数 Rtc_BringUp */
/* 把 RTC 计数器写成指定的 Unix 秒。 */
void Rtc_Stamp(uint32_t UnixTime); /* 声明函数 Rtc_Stamp */
/* 按参数中的时分，把下一次闹钟设到今天或明天。 */
void Rtc_Daily(void); /* 声明函数 Rtc_Daily */
/* 闹钟到达时切断 12V，并记下待恢复标志。 */
void Rtc_Alarm(void); /* 声明函数 Rtc_Alarm */
/* 切断几个节拍后重新送上 12V，再把闹钟推到约 24 小时后。 */
void Rtc_RailBack(void); /* 声明函数 Rtc_RailBack */

#endif /* 编译条件结束 */
