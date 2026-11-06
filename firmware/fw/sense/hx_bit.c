/*
 * HX711 位带读取。数据脚为高表示还在转换，返回负的圆周率表示这次还没读完。
 */
#include "hx_bit.h" /* 包含 hx_bit.h */

/* HX711 引脚：PA12 时钟，PA11 数据。 */
void Hx_Pins(void) /* 定义函数 Hx_Pins */
{ /* 进入语句块 */
    GPIO_InitTypeDef GPIO_InitStructure; /* 定义 GPIO_InitStructure */

    RCC_APB2PeriphClockCmd(SCALE_CLK_RCC | SCALE_DAT_RCC, ENABLE); /* 打开或关闭APB2外设时钟 */

    GPIO_InitStructure.GPIO_Pin = SCALE_CLK_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 称重时钟引脚PA12 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; /* GPIO_InitStructure.GPIO_Mode 执行 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; /* GPIO_InitStructure.GPIO_Speed 执行 50MHz */
    GPIO_Init(SCALE_CLK_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */

    GPIO_InitStructure.GPIO_Pin = SCALE_DAT_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 称重数据引脚PA11 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; /* GPIO_InitStructure.GPIO_Mode 执行 上拉输入 */
    GPIO_Init(SCALE_DAT_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
} /* 语句块结束 */

/* 数据脚变低后读 24 位补码，再用额外脉冲选择增益。 */
static int32_t Hx_Code(uint8_t gain) /* 定义函数 Hx_Code */
{ /* 进入语句块 */
    int32_t data = 0; /* 定义 data，初值为 0 */
    uint8_t i = 0; /* 定义 i，初值为 0 */

    while (GPIO_ReadInputDataBit(SCALE_DAT_PORT, SCALE_DAT_PIN) == SET); /* 当 GPIO_ReadInputDataBit(称重数据端口, 称重数据引脚PA11) 等于 有效 时重复 */

    for (i = 0; i < 24; i++) { /* 按括号中的初值、条件和步进循环 */
      ScaleClk_High; /* 执行 称重时钟拉高 */
      Busy_Us(1); /* 忙等指定微秒 */
      data |= (GPIO_ReadInputDataBit(SCALE_DAT_PORT, SCALE_DAT_PIN) << (23 - i)); /* data | 设为 (GPIO_ReadInputDataBit(称重数据端口, 称重数据引脚PA11) 左移 (23 - i)) */
      ScaleClk_Low; /* 执行 称重时钟拉低 */
      Busy_Us(1); /* 忙等指定微秒 */
    } /* 语句块结束 */

    for (i = 0; i < gain; i++) { /* 按括号中的初值、条件和步进循环 */
      ScaleClk_High; /* 执行 称重时钟拉高 */
      Busy_Us(1); /* 忙等指定微秒 */
      ScaleClk_Low; /* 执行 称重时钟拉低 */
      Busy_Us(1); /* 忙等指定微秒 */
    } /* 语句块结束 */

    if (data & 0x800000) { /* 若 data & 0x800000 成立 */
      data |= ~0xFFFFFF; /* data | 设为 ~0xFFFFFF */
    } /* 语句块结束 */

    return data; /* 返回 data */
} /* 语句块结束 */

/* 空秤平均 10 次作为零点。没准备好时返回 0。 */
uint8_t Hx_Zero(void) /* 定义函数 Hx_Zero */
{ /* 进入语句块 */
    static uint8_t i = 0; /* 定义 i，初值为 0 */
    static int32_t temp = 0; /* 定义 temp，初值为 0 */

    if(GPIO_ReadInputDataBit(SCALE_DAT_PORT, SCALE_DAT_PIN) == SET) /* 若 GPIO_ReadInputDataBit(称重数据端口, 称重数据引脚PA11) 等于 有效 成立 */
        return 0; /* 返回 0 */

    if (i < 10) { /* 若 i 小于 10 成立 */
        i ++; /* 更新 i */
        temp += Hx_Code(SCALE_GAIN_HI); /* temp + 取 读一次称重原始码 */
    } /* 语句块结束 */
    if (i == 10) { /* 若 i 等于 10 成立 */
        g_profile.scaleZero = temp / 10; /* 称重零点 设为 temp / 10 */

        i = 0; /* i 设为 0 */
        temp = 0; /* temp 设为 0 */
        return 1; /* 返回 1 */
    } /* 语句块结束 */
    else /* 上述条件不成立时 */
        return 0; /* 返回 0 */
} /* 语句块结束 */

/* 用已知重量平均 10 次，计算码值到重量的比例。 */
uint8_t Hx_Span(float weight) /* 定义函数 Hx_Span */
{ /* 进入语句块 */
    int32_t ad_diff = 0; /* 定义 ad_diff，初值为 0 */
    static uint8_t i = 0; /* 定义 i，初值为 0 */
    static int32_t temp = 0; /* 定义 temp，初值为 0 */

    if(GPIO_ReadInputDataBit(SCALE_DAT_PORT, SCALE_DAT_PIN) == SET) /* 若 GPIO_ReadInputDataBit(称重数据端口, 称重数据引脚PA11) 等于 有效 成立 */
        return 0; /* 返回 0 */

    if (i < 10) { /* 若 i 小于 10 成立 */
        i ++; /* 更新 i */
        temp += Hx_Code(SCALE_GAIN_HI); /* temp + 取 读一次称重原始码 */
    } /* 语句块结束 */
    if (i == 10) { /* 若 i 等于 10 成立 */
        temp = temp / 10; /* temp 设为 temp / 10 */

        ad_diff = temp - g_profile.scaleZero; /* ad_diff 设为 temp - 称重零点 */
        if (ad_diff <= 0) /* 若 ad_diff 不大于 0 成立 */
            g_profile.scaleSpan = 1.0f; /* 称重比例 设为 1.0f */

        g_profile.scaleSpan = weight / (float)ad_diff; /* 称重比例 设为 weight / (float)ad_diff */

        i = 0; /* i 设为 0 */
        temp = 0; /* temp 设为 0 */
        return 1; /* 返回 1 */
    } /* 语句块结束 */
    else /* 上述条件不成立时 */
        return 0; /* 返回 0 */
} /* 语句块结束 */

/* 按零点和比例换算克重。传感器忙时返回负数，表示这次无效。 */
float Hx_Grams(uint8_t sample_num) /* 定义函数 Hx_Grams */
{ /* 进入语句块 */
    float weight = 0.0f; /* 定义 weight，初值为 0.0f */
    static uint8_t i = 0; /* 定义 i，初值为 0 */
    static int32_t temp = 0; /* 定义 temp，初值为 0 */

    if(GPIO_ReadInputDataBit(SCALE_DAT_PORT, SCALE_DAT_PIN) == SET) /* 若 GPIO_ReadInputDataBit(称重数据端口, 称重数据引脚PA11) 等于 有效 成立 */
        return -3.1415926f; /* 返回 -3.1415926f */

    if (sample_num == 0) sample_num = 1; /* 若 sample_num 等于 0 成立 */

    if (i < sample_num) { /* 若 i 小于 sample_num 成立 */
        i ++; /* 更新 i */
        temp += Hx_Code(SCALE_GAIN_HI); /* temp + 取 读一次称重原始码 */
    } /* 语句块结束 */
    if (i == sample_num) { /* 若 i 等于 sample_num 成立 */
        temp = temp / sample_num; /* temp 设为 temp / sample_num */
        weight = (temp - g_profile.scaleZero) * g_profile.scaleSpan; /* weight 设为 (temp - 称重零点) * 称重比例 */

        i = 0; /* i 设为 0 */
        temp = 0; /* temp 设为 0 */
        return weight; /* 返回 weight */
    } /* 语句块结束 */
    else /* 上述条件不成立时 */
        return -3.1415926f; /* 返回 -3.1415926f */
} /* 语句块结束 */
