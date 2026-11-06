/*
 * 公历与 Unix 秒互转，内部按东八区计算。
 */
#include "civil_time.h" /* 包含 civil_time.h */

const unsigned char g_day_per_mon[CAL_MONTHS] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}; /* 定义 每月天数表，初值为 {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31} */

Calendar_t	 g_calendar; /* 定义 当前日历 */

/* 日历转 Unix 秒，结果再减去 8 小时回到 UTC。 */
unsigned int Epoch_Join(Calendar_t *currTime, bool daylightSaving) /* 定义函数 Epoch_Join */
{ /* 进入语句块 */
    unsigned short i; /* 定义 i */
    unsigned int no_of_days = 0; /* 定义 no_of_days，初值为 0 */
    int utc_time; /* 定义 utc_time */
    unsigned char dst; /* 定义 dst */

    if (currTime->year < CAL_EPOCH_YEAR) { /* 若 currTime 的 year 小于 纪元年份 成立 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */

    for (i = CAL_EPOCH_YEAR; i < currTime->year; i++) { /* 按括号中的初值、条件和步进循环 */
        no_of_days += (CAL_DAYS_COMMON + Epoch_Leap(i)); /* no_of_days + 设为 (CAL_DAYS_COMMON + Epoch_Leap(i)) */
    } /* 语句块结束 */

    for (i = 1; i < currTime->month; i++) { /* 按括号中的初值、条件和步进循环 */
        no_of_days += Epoch_MonLen((unsigned char) i, currTime->year); /* no_of_days + 取 求这个月有多少天 */
    } /* 语句块结束 */

    no_of_days += (currTime->day - 1); /* no_of_days + 设为 (currTime 的 day - 1) */

    utc_time = (unsigned int) no_of_days * CAL_SEC_DAY + (unsigned int) (currTime->hour * CAL_SEC_HOUR + /* 计算 utc_time = (unsigned int) no_of_days * 一天的秒数 + (unsigned int) (currTime 的 hour * 一小时的秒数 + */
                                                                currTime->minute * CAL_SEC_MIN + currTime->second); /* 计算 currTime 的 minute * 一分钟的秒数 + currTime 的 second) */

    if (dst && daylightSaving) { /* 若 dst 并且 daylightSaving 成立 */
        utc_time -= CAL_SEC_HOUR; /* utc_time - 执行 一小时的秒数 */
    } /* 语句块结束 */

    return utc_time - 8*CAL_SEC_HOUR; /* 返回 utc_time - 8*一小时的秒数 */
} /* 语句块结束 */

/* Unix 秒转东八区日历，并计算星期。 */
void Epoch_Split(unsigned int utc_sec, Calendar_t *result, bool daylightSaving) /* 定义函数 Epoch_Split */
{ /* 进入语句块 */
   int sec, day; /* 计算 int sec, day */
   unsigned short y; /* 定义 y */
   unsigned char m; /* 定义 m */
   unsigned short d; /* 定义 d */

   if (daylightSaving) { /* 若 daylightSaving 成立 */
       utc_sec += CAL_SEC_HOUR; /* utc_sec + 执行 一小时的秒数 */
   } /* 语句块结束 */

   utc_sec += ZONE_OFFSET_HOURS * CAL_SEC_HOUR; /* utc_sec + 设为 东八区小时偏移 * 一小时的秒数 */

   sec = utc_sec % CAL_SEC_DAY; /* sec 设为 utc_sec % 一天的秒数 */
   result->hour = sec / CAL_SEC_HOUR; /* result 的 hour 设为 sec / 一小时的秒数 */

   sec %= CAL_SEC_HOUR; /* sec % 执行 一小时的秒数 */
   result->minute = sec / CAL_SEC_MIN; /* result 的 minute 设为 sec / 一分钟的秒数 */

   result->second = sec % CAL_SEC_MIN; /* result 的 second 设为 sec % 一分钟的秒数 */

   day = utc_sec / CAL_SEC_DAY; /* day 设为 utc_sec / 一天的秒数 */
   for (y = CAL_EPOCH_YEAR; day > 0; y++) { /* 按括号中的初值、条件和步进循环 */
       d = (CAL_DAYS_COMMON + Epoch_Leap(y)); /* d 设为 (CAL_DAYS_COMMON + Epoch_Leap(y)) */
       if (day >= d) /* 若 day 不小于 d 成立 */
       { /* 进入语句块 */
           day -= d; /* day - 设为 d */
       } /* 语句块结束 */
       else /* 上述条件不成立时 */
       { /* 进入语句块 */
           break; /* 离开当前分支或循环 */
       } /* 语句块结束 */
   } /* 语句块结束 */

   result->year = y; /* result 的 year 设为 y */

   for (m = 1; m < CAL_MONTHS; m++) { /* 按括号中的初值、条件和步进循环 */
       d = Epoch_MonLen(m, y); /* d 取 求这个月有多少天 */
       if (day >= d) { /* 若 day 不小于 d 成立 */
           day -= d; /* day - 设为 d */
       } else { /* 本支结束，上述条件不成立时 */
           break; /* 离开当前分支或循环 */
       } /* 语句块结束 */
   } /* 语句块结束 */

   result->month = m; /* result 的 month 设为 m */
   result->day = (unsigned char) (day + 1); /* result 的 day 设为 (unsigned char) (day + 1) */
   result->weekday = Epoch_Wday(result->year, result->month, result->day); /* result 的 weekday 取 计算星期 */
} /* 语句块结束 */

/* 判断公历闰年。 */
unsigned char Epoch_Leap(unsigned short year) /* 定义函数 Epoch_Leap */
{ /* 进入语句块 */

    if ((year % 400) == 0) { /* 若 (year % 400) 等于 0 成立 */
        return 1; /* 返回 1 */
    } else if ((year % 100) == 0) { /* 本支结束，否则若 (year % 100) 等于 0 成立 */
        return 0; /* 返回 0 */
    } else if ((year % 4) == 0) { /* 本支结束，否则若 (year % 4) 等于 0 成立 */
        return 1; /* 返回 1 */
    } else { /* 本支结束，上述条件不成立时 */
        return 0; /* 返回 0 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 返回该月天数，二月考虑闰日。 */
unsigned char Epoch_MonLen(unsigned char month, unsigned short year) /* 定义函数 Epoch_MonLen */
{ /* 进入语句块 */

    if ((month == 0) || (month > 12)) { /* 若 (month 等于 0) 或者 (month 大于 12) 成立 */
        return g_day_per_mon[1] + Epoch_Leap(year); /* 返回 每月天数表[1] + Epoch_Leap(year) */
    } /* 语句块结束 */

    if (month != 2) { /* 若 month 不等于 2 成立 */
        return g_day_per_mon[month - 1]; /* 返回 每月天数表[month - 1] */
    } else { /* 本支结束，上述条件不成立时 */
        return g_day_per_mon[1] + Epoch_Leap(year); /* 返回 每月天数表[1] + Epoch_Leap(year) */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 用蔡勒公式求星期，0 表示星期日。 */
unsigned char Epoch_Wday(unsigned short year, unsigned char month, unsigned char day) /* 定义函数 Epoch_Wday */
{ /* 进入语句块 */
   char century_code, year_code, month_code, day_code; /* 计算 char century_code, year_code, month_code, day_code */
   int week = 0; /* 定义 week，初值为 0 */

   century_code = year_code = month_code = day_code = 0; /* century_code 设为 year_code = month_code = day_code = 0 */

   if (month == 1 || month == 2) { /* 若 month 等于 1 或者 month 等于 2 成立 */
       century_code = (year - 1) / 100; /* century_code 设为 (year - 1) / 100 */
       year_code = (year - 1) % 100; /* year_code 设为 (year - 1) % 100 */
       month_code = month + 12; /* month_code 设为 month + 12 */
       day_code = day; /* day_code 设为 day */
   } else { /* 本支结束，上述条件不成立时 */
       century_code = year / 100; /* century_code 设为 year / 100 */
       year_code = year % 100; /* year_code 设为 year % 100 */
       month_code = month; /* month_code 设为 month */
       day_code = day; /* day_code 设为 day */
   } /* 语句块结束 */

   week = year_code + year_code / 4 + century_code / 4 - 2 * century_code + 26 * ( month_code + 1 ) / 10 + day_code - 1; /* week 设为 year_code + year_code / 4 + century_code / 4 - 2 * century_code + 26 * ( month_code + 1 ) / 10 + day_code - 1 */
   week = week > 0 ? (week % 7) : ((week % 7) + 7); /* week 设为 week 大于 0 ? (week % 7) : ((week % 7) + 7) */

   return week; /* 返回 week */
} /* 语句块结束 */
