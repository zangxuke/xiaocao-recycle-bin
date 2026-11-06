/*
 * 三路 ADC：门电流、热敏电阻、压机电流。DMA 循环填充。
 */
#include "adc_scan.h" /* 包含 adc_scan.h */

uint16_t g_senseDma[SENSE_RANK_COUNT] = {0}; /* 定义 ADC的DMA缓冲，初值为 {0} */

SenseRaw_t g_senseRaw; /* 定义 原始采样 */
SenseValue_t g_senseInstant; /* 定义 瞬时采样 */
SenseValue_t g_senseFiltered; /* 定义 滤波后采样 */

/* 模拟输入：门电流 PA0，温度 PA1，压机电流 PB0。 */
void Adc_Pins(void) /* 定义函数 Adc_Pins */
{ /* 进入语句块 */
    GPIO_InitTypeDef GPIO_InitStructure; /* 定义 GPIO_InitStructure */

    RCC_APB2PeriphClockCmd(PRESS_ADC_RCC | DOOR_ADC_RCC | THERM_ADC_RCC, ENABLE); /* 打开或关闭APB2外设时钟 */

    GPIO_StructInit(&GPIO_InitStructure); /* 先把引脚配置恢复成默认值 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN; /* GPIO_InitStructure.GPIO_Mode 执行 模拟输入 */
    GPIO_InitStructure.GPIO_Pin = PRESS_ADC_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 压机电流采样引脚PB0 */
    GPIO_Init(PRESS_ADC_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_StructInit(&GPIO_InitStructure); /* 先把引脚配置恢复成默认值 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN; /* GPIO_InitStructure.GPIO_Mode 执行 模拟输入 */
    GPIO_InitStructure.GPIO_Pin = DOOR_ADC_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 门电流采样引脚PA0 */
    GPIO_Init(DOOR_ADC_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_StructInit(&GPIO_InitStructure); /* 先把引脚配置恢复成默认值 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN; /* GPIO_InitStructure.GPIO_Mode 执行 模拟输入 */
    GPIO_InitStructure.GPIO_Pin = THERM_ADC_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 温度采样引脚PA1 */
    GPIO_Init(THERM_ADC_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
} /* 语句块结束 */

/* ADC DMA 循环搬运 3 个半字。 */
static void Adc_DmaArm(void) /* 定义函数 Adc_DmaArm */
{ /* 进入语句块 */
    DMA_InitTypeDef DMA_InitStructure; /* 定义 DMA_InitStructure */

    RCC_AHBPeriphClockCmd(SENSE_DMA_RCC, ENABLE); /* 打开或关闭AHB外设时钟 */

    DMA_StructInit(&DMA_InitStructure); /* 先把DMA配置恢复成默认值 */
    DMA_InitStructure.DMA_PeripheralBaseAddr = SENSE_DATA_ADDR; /* DMA_InitStructure.DMA_PeripheralBaseAddr 设为 SENSE_DATA_ADDR */
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)&g_senseDma; /* DMA_InitStructure.DMA_MemoryBaseAddr 设为 (uint32_t)&ADC的DMA缓冲 */
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC; /* DMA_InitStructure.DMA_DIR 设为 DMA_DIR_PeripheralSRC */
    DMA_InitStructure.DMA_BufferSize = SENSE_RANK_COUNT; /* DMA_InitStructure.DMA_BufferSize 执行 采样路数 */
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable; /* DMA_InitStructure.DMA_PeripheralInc 设为 DMA_PeripheralInc_Disable */
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable; /* DMA_InitStructure.DMA_MemoryInc 设为 DMA_MemoryInc_Enable */
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord; /* DMA_InitStructure.DMA_PeripheralDataSize 设为 DMA_PeripheralDataSize_HalfWord */
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord; /* DMA_InitStructure.DMA_MemoryDataSize 设为 DMA_MemoryDataSize_HalfWord */
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular; /* DMA_InitStructure.DMA_Mode 设为 DMA_Mode_Circular */
    DMA_InitStructure.DMA_Priority = DMA_Priority_High; /* DMA_InitStructure.DMA_Priority 设为 DMA_Priority_High */
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable; /* DMA_InitStructure.DMA_M2M 设为 DMA_M2M_Disable */

    DMA_Init(SENSE_DMA, &DMA_InitStructure); /* 按上面的配置初始化DMA通道 */

    DMA_Cmd(SENSE_DMA, ENABLE); /* 使能或关闭DMA通道 */
} /* 语句块结束 */

/* ADC1 扫描并连续转换，时钟 PCLK2/6，校准后启动。 */
void Adc_BringUp(void) /* 定义函数 Adc_BringUp */
{ /* 进入语句块 */
    ADC_InitTypeDef ADC_InitStructure; /* 定义 ADC_InitStructure */

    RCC_APB2PeriphClockCmd(SENSE_ADC_RCC, ENABLE); /* 打开或关闭APB2外设时钟 */

    ADC_DeInit(SENSE_ADC); /* 把ADC寄存器恢复复位值 */

    ADC_StructInit(&ADC_InitStructure); /* 先把ADC配置恢复成默认值 */
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent; /* ADC_InitStructure.ADC_Mode 设为 ADC_Mode_Independent */
    ADC_InitStructure.ADC_ScanConvMode = ENABLE; /* ADC_InitStructure.ADC_ScanConvMode 执行 使能 */
    ADC_InitStructure.ADC_ContinuousConvMode = ENABLE; /* ADC_InitStructure.ADC_ContinuousConvMode 执行 使能 */
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; /* ADC_InitStructure.ADC_ExternalTrigConv 设为 ADC_ExternalTrigConv_None */
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right; /* ADC_InitStructure.ADC_DataAlign 设为 ADC_DataAlign_Right */
    ADC_InitStructure.ADC_NbrOfChannel = SENSE_RANK_COUNT; /* ADC_InitStructure.ADC_NbrOfChannel 执行 采样路数 */
    ADC_Init(SENSE_ADC, &ADC_InitStructure); /* 按扫描方式初始化ADC */

    RCC_ADCCLKConfig(RCC_PCLK2_Div6); /* 设置ADC时钟分频 */

    ADC_RegularChannelConfig(SENSE_ADC, SENSE_RANK_DOOR, 1, ADC_SampleTime_28Cycles5); /* 配置一个常规转换序列 */
    ADC_RegularChannelConfig(SENSE_ADC, SENSE_RANK_THERM, 2, ADC_SampleTime_28Cycles5); /* 配置一个常规转换序列 */
    ADC_RegularChannelConfig(SENSE_ADC, SENSE_RANK_PRESS, 3, ADC_SampleTime_28Cycles5); /* 配置一个常规转换序列 */

    Adc_DmaArm(); /* 打开ADC的循环DMA */

    ADC_DMACmd(SENSE_ADC, ENABLE); /* 允许ADC请求DMA */

    ADC_Cmd(SENSE_ADC, ENABLE); /* 使能ADC */

    ADC_ResetCalibration(SENSE_ADC); /* 开始复位ADC校准 */
    while (ADC_GetResetCalibrationStatus(SENSE_ADC)); /* 当 ADC_GetResetCalibrationStatus(SENSE_ADC) 时重复 */

    ADC_StartCalibration(SENSE_ADC); /* 开始ADC校准 */
    while (ADC_GetCalibrationStatus(SENSE_ADC)); /* 当 ADC_GetCalibrationStatus(SENSE_ADC) 时重复 */

    ADC_SoftwareStartConvCmd(SENSE_ADC, ENABLE); /* 软件触发ADC开始转换 */
} /* 语句块结束 */

/* 从 DMA 缓冲取出三路原始值，并换算瞬时电流。 */
void Adc_Grab(void) /* 定义函数 Adc_Grab */
{ /* 进入语句块 */
    for(uint8_t i = 0; i < SENSE_RANK_COUNT; i++) /* 按括号中的初值、条件和步进循环 */
    { /* 进入语句块 */
        if(i == SENSE_RANK_DOOR) /* 若 i 等于 SENSE_RANK_DOOR 成立 */
            g_senseRaw.doorCounts = g_senseDma[i]; /* 门电流原始值 设为 ADC的DMA缓冲[i] */
        else if(i == SENSE_RANK_THERM) /* 否则若 i 等于 SENSE_RANK_THERM 成立 */
            g_senseRaw.thermCounts = g_senseDma[i]; /* 热敏原始值 设为 ADC的DMA缓冲[i] */
        else /* 上述条件不成立时 */
            g_senseRaw.pressCounts = g_senseDma[i]; /* 压机电流原始值 设为 ADC的DMA缓冲[i] */
    } /* 语句块结束 */
    g_senseInstant.pressAmp = (g_senseRaw.pressCounts * SENSE_VOLT_PER_COUNT - 1.65) * SENSE_PRESS_GAIN; /* 瞬时采样.pressAmp 设为 (压机电流原始值 * 每码对应电压 - 1.65) * 压机电流增益 */
    g_senseInstant.doorAmp = (g_senseRaw.doorCounts * SENSE_VOLT_PER_COUNT - 1.65) * SENSE_DOOR_GAIN; /* 瞬时采样.doorAmp 设为 (门电流原始值 * 每码对应电压 - 1.65) * 门电流增益 */
} /* 语句块结束 */
