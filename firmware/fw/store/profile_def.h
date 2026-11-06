/*
 * 掉电保存的整机参数和出厂默认值。profileValid 为 1 表示 Flash 里的数据有效。
 */
#ifndef _PROFILE_DEF_H_ /* 头文件保护：尚未包含时才继续 */
#define _PROFILE_DEF_H_ /* 定义头文件保护宏 */

#define APP_BUILD_TEXT               "V2.1.2" /* 宏：软件版本文本 */

#define DEF_PRESS_LIM_POS      15 /* 定义宏 DEF_PRESS_LIM_POS */
#define DEF_PRESS_LIM_NEG      -19 /* 定义宏 DEF_PRESS_LIM_NEG */
#define DEF_PRESS_RUN        12 /* 定义宏 DEF_PRESS_RUN */
#define DEF_DOOR_LIM_POS      6 /* 定义宏 DEF_DOOR_LIM_POS */
#define DEF_DOOR_LIM_NEG      -6 /* 定义宏 DEF_DOOR_LIM_NEG */
#define DEF_DOOR_RUN         6 /* 定义宏 DEF_DOOR_RUN */
#define DEF_DOOR_HOLD        140 /* 定义宏 DEF_DOOR_HOLD */
#define DEF_RAIL_HOUR      2 /* 定义宏 DEF_RAIL_HOUR */
#define DEF_RAIL_MINUTE       30 /* 定义宏 DEF_RAIL_MINUTE */
#define DEF_PRESS_RETURN        240 /* 定义宏 DEF_PRESS_RETURN */
#define DEF_MIN_GRAMS         0 /* 定义宏 DEF_MIN_GRAMS */
#define DEF_SCALE_SPAN        1 /* 定义宏 DEF_SCALE_SPAN */
#define DEF_RAIL_ENABLE           1 /* 定义宏 DEF_RAIL_ENABLE */
#define DEF_PRESS_RETURN_EN          1 /* 定义宏 DEF_PRESS_RETURN_EN */
#define DEF_FULL_ENABLE           0 /* 定义宏 DEF_FULL_ENABLE */

#define SERIAL_BYTES                15 /* 宏：序列号长度 */
#define PROFILE_BYTES      60 /* 宏：参数长度 */

typedef struct /* 开始定义一个结构体类型 */
{ /* 进入语句块 */
    int8_t profileValid; /* 定义 profileValid */
    int8_t pressLimitPos; /* 定义 pressLimitPos */
    int8_t pressLimitNeg; /* 定义 pressLimitNeg */
    uint8_t pressRunSec; /* 定义 pressRunSec */
    int8_t doorLimitPos; /* 定义 doorLimitPos */
    int8_t doorLimitNeg; /* 定义 doorLimitNeg */
    uint8_t doorRunSec; /* 定义 doorRunSec */
    uint8_t doorHoldSec; /* 定义 doorHoldSec */
    uint8_t railHour; /* 定义 railHour */
    uint8_t railMinute; /* 定义 railMinute */
    int16_t pressReturnSec; /* 定义 pressReturnSec */
    uint16_t minGrams; /* 定义 minGrams */
    uint32_t tareCounts; /* 定义 tareCounts */
    int32_t scaleZero; /* 定义 scaleZero */
    float   scaleSpan; /* 定义 scaleSpan */
    uint8_t railEnable; /* 定义 railEnable */
    uint8_t pressReturnEn; /* 定义 pressReturnEn */
    uint8_t fullDetectEn; /* 定义 fullDetectEn */
    uint8_t serial[SERIAL_BYTES+1]; /* 定义 serial */
}Profile_t; /* 计算 Profile_t */
extern Profile_t g_profile; /* 声明外部对象 整机参数 */

#endif /* 编译条件结束 */
