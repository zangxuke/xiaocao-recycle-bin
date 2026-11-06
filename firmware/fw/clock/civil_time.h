/*
 * 日历结构。年份从 1970 起算。
 */
#ifndef __CIVIL_TIME_H__ /* 头文件保护：尚未包含时才继续 */
#define __CIVIL_TIME_H__ /* 定义头文件保护宏 */

#include <stdio.h> /* 包含 stdio.h */
#include <stdbool.h> /* 包含 stdbool.h */
#include <stdint.h> /* 包含 stdint.h */

#define CAL_EPOCH_YEAR 1970 /* 宏：纪元年份 */
#define CAL_MONTHS 12 /* 定义宏 CAL_MONTHS */
#define CAL_DAYS_COMMON 365 /* 定义宏 CAL_DAYS_COMMON */
#define CAL_SEC_DAY 86400 /* 宏：一天的秒数 */
#define CAL_SEC_HOUR 3600 /* 宏：一小时的秒数 */
#define CAL_SEC_MIN 60 /* 宏：一分钟的秒数 */

#define ZONE_OFFSET_HOURS 8 /* 宏：东八区小时偏移 */

typedef struct /* 开始定义一个结构体类型 */
{ /* 进入语句块 */
    unsigned int   year; /* 定义 year */
    unsigned char  month; /* 定义 month */
    unsigned char  day; /* 定义 day */
    unsigned char  hour; /* 定义 hour */
    unsigned char  minute; /* 定义 minute */
    unsigned char  second; /* 定义 second */
    unsigned char  weekday; /* 定义 weekday */
} Calendar_t; /* 计算 Calendar_t */
extern Calendar_t	 g_calendar; /* 声明外部对象 当前日历 */

/* 日历转 Unix 秒，结果再减去 8 小时回到 UTC。 */
unsigned int Epoch_Join(Calendar_t *currTime, bool daylightSaving); /* 声明函数 Epoch_Join */
/* Unix 秒转东八区日历，并计算星期。 */
void Epoch_Split(unsigned int utc_sec, Calendar_t *result, bool daylightSaving); /* 声明函数 Epoch_Split */
/* 判断公历闰年。 */
unsigned char Epoch_Leap(unsigned short year); /* 声明函数 Epoch_Leap */
/* 返回该月天数，二月考虑闰日。 */
unsigned char Epoch_MonLen(unsigned char month, unsigned short year); /* 声明函数 Epoch_MonLen */
/* 用蔡勒公式求星期，0 表示星期日。 */
unsigned char Epoch_Wday(unsigned short year, unsigned char month, unsigned char day); /* 声明函数 Epoch_Wday */

#endif /* 编译条件结束 */
