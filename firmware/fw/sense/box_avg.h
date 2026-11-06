/*
 * 三路独立滤波：压机电流、门电流、热敏电阻。
 */
#ifndef __BOX_AVG_H /* 头文件保护：尚未包含时才继续 */
#define __BOX_AVG_H /* 定义头文件保护宏 */

#ifdef __cplusplus /* 若该宏已定义则编译后续代码 */
extern "C" { /* 计算 extern "C" { */
#endif /* 编译条件结束 */

#include <stdint.h> /* 包含 stdint.h */
#include <string.h> /* 包含 string.h */

/* 压机电流滑动平均。窗口未满时先返回已有平均。 */
uint16_t Mavg_Press(uint16_t value); /* 声明函数 Mavg_Press */
/* 门电机电流滑动平均。 */
uint16_t Mavg_Door(uint16_t value); /* 声明函数 Mavg_Door */
/* 热敏电阻采样滑动平均。 */
uint16_t Mavg_Ntc(uint16_t value); /* 声明函数 Mavg_Ntc */

#ifdef __cplusplus /* 若该宏已定义则编译后续代码 */
} /* 语句块结束 */
#endif /* 编译条件结束 */

#endif /* 编译条件结束 */
