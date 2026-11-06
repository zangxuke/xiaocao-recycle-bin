/*
 * 两路串口。USART1 在 PA9/PA10，USART2 在 PA2/PA3。
 * 接收用 DMA 加空闲中断组帧，USART2 的 PB12 是 RS485 方向。
 */
#include "com_dma.h" /* 包含 com_dma.h */

uint16_t g_linkARxCount = 0; /* 定义 串口1已收字节数，初值为 0 */
char g_linkARx[LINK_FRAME_BYTES] = {0}; /* 定义 串口1接收缓冲，初值为 {0} */
char g_linkATx[LINK_FRAME_BYTES] = {0}; /* 定义 串口1发送缓冲，初值为 {0} */
uint16_t g_linkBRxCount = 0; /* 定义 串口2已收字节数，初值为 0 */
char g_linkBRx[LINK_FRAME_BYTES] = {0}; /* 定义 串口2接收缓冲，初值为 {0} */
char g_linkBTx[LINK_FRAME_BYTES] = {0}; /* 定义 串口2发送缓冲，初值为 {0} */

/* 串口 1 引脚：PA9 发送，PA10 接收。 */
void Com1_Pins(void) /* 定义函数 Com1_Pins */
{ /* 进入语句块 */
    GPIO_InitTypeDef GPIO_InitStructure; /* 定义 GPIO_InitStructure */

    RCC_APB2PeriphClockCmd(LINKA_TX_RCC | LINKA_RX_RCC, ENABLE); /* 打开或关闭APB2外设时钟 */

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; /* GPIO_InitStructure.GPIO_Mode 执行 复用推挽 */
    GPIO_InitStructure.GPIO_Pin = LINKA_TX_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 串口1发送引脚PA9 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; /* GPIO_InitStructure.GPIO_Speed 执行 50MHz */
    GPIO_Init(LINKA_TX_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; /* GPIO_InitStructure.GPIO_Mode 执行 上拉输入 */
    GPIO_InitStructure.GPIO_Pin = LINKA_RX_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 串口1接收引脚PA10 */
    GPIO_Init(LINKA_RX_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
} /* 语句块结束 */

/* 串口 1：115200 8N1，打开空闲中断。 */
void Com1_Open(void) /* 定义函数 Com1_Open */
{ /* 进入语句块 */
    USART_InitTypeDef usartConfigStruct; /* 定义 usartConfigStruct */

    RCC_APB2PeriphClockCmd(LINKA_RCC, ENABLE); /* 打开或关闭APB2外设时钟 */

    usartConfigStruct.USART_BaudRate = LINKA_BAUD; /* usartConfigStruct.USART_BaudRate 设为 LINKA_BAUD */
    usartConfigStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None; /* usartConfigStruct.USART_HardwareFlowControl 设为 USART_HardwareFlowControl_None */
    usartConfigStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx; /* usartConfigStruct.USART_Mode 设为 USART_Mode_Rx | USART_Mode_Tx */
    usartConfigStruct.USART_Parity = USART_Parity_No; /* usartConfigStruct.USART_Parity 设为 USART_Parity_No */
    usartConfigStruct.USART_StopBits = USART_StopBits_1; /* usartConfigStruct.USART_StopBits 设为 USART_StopBits_1 */
    usartConfigStruct.USART_WordLength = USART_WordLength_8b; /* usartConfigStruct.USART_WordLength 设为 USART_WordLength_8b */
    USART_Init(LINK_A, &usartConfigStruct); /* 按波特率和帧格式初始化串口 */

    USART_ITConfig(LINK_A, USART_IT_IDLE, ENABLE); /* 打开串口中断 */
    Nvic_Hook(LINKA_IRQn, 2, 0); /* 按优先级打开这条中断 */

    USART_ClearFlag(LINK_A, USART_FLAG_RXNE | USART_FLAG_TC | USART_FLAG_IDLE); /* 清除串口标志 */
    USART_Cmd(LINK_A, ENABLE); /* 使能串口 */
} /* 语句块结束 */

/* 串口 1 DMA：通道 4 发送，通道 5 接收。 */
void Com1_Dma(void) /* 定义函数 Com1_Dma */
{ /* 进入语句块 */
    DMA_InitTypeDef dmaConfigStruct; /* 定义 dmaConfigStruct */

    RCC_AHBPeriphClockCmd(LINKA_DMA_RCC, ENABLE); /* 打开或关闭AHB外设时钟 */

    DMA_StructInit(&dmaConfigStruct); /* 先把DMA配置恢复成默认值 */
    dmaConfigStruct.DMA_BufferSize = LINK_FRAME_BYTES; /* dmaConfigStruct.DMA_BufferSize 执行 一帧最大字节数 */
    dmaConfigStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; /* dmaConfigStruct.DMA_MemoryDataSize 设为 DMA_MemoryDataSize_Byte */
    dmaConfigStruct.DMA_MemoryInc = DMA_MemoryInc_Enable; /* dmaConfigStruct.DMA_MemoryInc 设为 DMA_MemoryInc_Enable */
    dmaConfigStruct.DMA_Mode = DMA_Mode_Normal; /* dmaConfigStruct.DMA_Mode 设为 DMA_Mode_Normal */
    dmaConfigStruct.DMA_PeripheralBaseAddr = (uint32_t)(&(LINK_A->DR)); /* dmaConfigStruct.DMA_PeripheralBaseAddr 设为 (uint32_t)(&(串口1 的 DR)) */
    dmaConfigStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte; /* dmaConfigStruct.DMA_PeripheralDataSize 设为 DMA_PeripheralDataSize_Byte */
    dmaConfigStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable; /* dmaConfigStruct.DMA_PeripheralInc 设为 DMA_PeripheralInc_Disable */
    dmaConfigStruct.DMA_Priority = DMA_Priority_High; /* dmaConfigStruct.DMA_Priority 设为 DMA_Priority_High */
    dmaConfigStruct.DMA_DIR = DMA_DIR_PeripheralDST; /* dmaConfigStruct.DMA_DIR 设为 DMA_DIR_PeripheralDST */
    dmaConfigStruct.DMA_MemoryBaseAddr = (uint32_t)g_linkATx; /* dmaConfigStruct.DMA_MemoryBaseAddr 设为 (uint32_t)串口1发送缓冲 */
    dmaConfigStruct.DMA_M2M = DMA_M2M_Disable; /* dmaConfigStruct.DMA_M2M 设为 DMA_M2M_Disable */
    DMA_Init(LINKA_TX_DMA, &dmaConfigStruct); /* 按上面的配置初始化DMA通道 */

    DMA_ClearFlag(LINKA_TX_DMA_DONE); /* 清除DMA完成标志 */
    DMA_ClearITPendingBit(LINKA_TX_DMA_DONE_IT); /* 清除DMA中断挂起 */
    DMA_Cmd(LINKA_TX_DMA, ENABLE); /* 使能或关闭DMA通道 */

    dmaConfigStruct.DMA_DIR = DMA_DIR_PeripheralSRC; /* dmaConfigStruct.DMA_DIR 设为 DMA_DIR_PeripheralSRC */
    dmaConfigStruct.DMA_MemoryBaseAddr = (uint32_t)g_linkARx; /* dmaConfigStruct.DMA_MemoryBaseAddr 设为 (uint32_t)串口1接收缓冲 */
    dmaConfigStruct.DMA_M2M = DMA_M2M_Disable; /* dmaConfigStruct.DMA_M2M 设为 DMA_M2M_Disable */
    DMA_Init(LINKA_RX_DMA, &dmaConfigStruct); /* 按上面的配置初始化DMA通道 */

    DMA_ClearFlag(LINKA_RX_DMA_DONE); /* 清除DMA完成标志 */
    DMA_ClearITPendingBit(LINKA_RX_DMA_DONE_IT); /* 清除DMA中断挂起 */
    DMA_Cmd(LINKA_RX_DMA, ENABLE); /* 使能或关闭DMA通道 */
} /* 语句块结束 */

/* 串口 2 引脚：PA2/PA3，PB12 为方向脚，默认接收。 */
void Com2_Pins(void) /* 定义函数 Com2_Pins */
{ /* 进入语句块 */
    GPIO_InitTypeDef GPIO_InitStructure; /* 定义 GPIO_InitStructure */

    RCC_APB2PeriphClockCmd(LINKB_TX_RCC | LINKB_RX_RCC, ENABLE); /* 打开或关闭APB2外设时钟 */

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; /* GPIO_InitStructure.GPIO_Mode 执行 复用推挽 */
    GPIO_InitStructure.GPIO_Pin = LINKB_TX_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 串口2发送引脚PA2 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; /* GPIO_InitStructure.GPIO_Speed 执行 50MHz */
    GPIO_Init(LINKB_TX_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; /* GPIO_InitStructure.GPIO_Mode 执行 上拉输入 */
    GPIO_InitStructure.GPIO_Pin = LINKB_RX_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 串口2接收引脚PA3 */
    GPIO_Init(LINKB_RX_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */

    RCC_APB2PeriphClockCmd(LINKB_DIR_RCC, ENABLE); /* 打开或关闭APB2外设时钟 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; /* GPIO_InitStructure.GPIO_Mode 执行 推挽输出 */
    GPIO_InitStructure.GPIO_Pin = LINKB_DIR_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 串口2方向引脚PB12 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; /* GPIO_InitStructure.GPIO_Speed 执行 50MHz */
    GPIO_Init(LINKB_DIR_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    LinkBDir_Rx; /* 执行 串口2切到接收 */
} /* 语句块结束 */

/* 串口 2：115200 8N1，时钟来自 APB1。 */
void Com2_Open(void) /* 定义函数 Com2_Open */
{ /* 进入语句块 */
    USART_InitTypeDef usartConfigStruct; /* 定义 usartConfigStruct */

    RCC_APB1PeriphClockCmd(LINKB_RCC, ENABLE); /* 打开或关闭APB1外设时钟 */

    usartConfigStruct.USART_BaudRate = LINKB_BAUD; /* usartConfigStruct.USART_BaudRate 设为 LINKB_BAUD */
    usartConfigStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None; /* usartConfigStruct.USART_HardwareFlowControl 设为 USART_HardwareFlowControl_None */
    usartConfigStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx; /* usartConfigStruct.USART_Mode 设为 USART_Mode_Rx | USART_Mode_Tx */
    usartConfigStruct.USART_Parity = USART_Parity_No; /* usartConfigStruct.USART_Parity 设为 USART_Parity_No */
    usartConfigStruct.USART_StopBits = USART_StopBits_1; /* usartConfigStruct.USART_StopBits 设为 USART_StopBits_1 */
    usartConfigStruct.USART_WordLength = USART_WordLength_8b; /* usartConfigStruct.USART_WordLength 设为 USART_WordLength_8b */
    USART_Init(LINK_B, &usartConfigStruct); /* 按波特率和帧格式初始化串口 */

    USART_ITConfig(LINK_B, USART_IT_IDLE, ENABLE); /* 打开串口中断 */
    Nvic_Hook(LINKB_IRQn, 2, 0); /* 按优先级打开这条中断 */

    USART_ClearFlag(LINK_B, USART_FLAG_RXNE | USART_FLAG_TC | USART_FLAG_IDLE); /* 清除串口标志 */
    USART_Cmd(LINK_B, ENABLE); /* 使能串口 */
} /* 语句块结束 */

/* 串口 2 DMA：通道 7 发送，通道 6 接收。 */
void Com2_Dma(void) /* 定义函数 Com2_Dma */
{ /* 进入语句块 */
    DMA_InitTypeDef dmaConfigStruct; /* 定义 dmaConfigStruct */

    RCC_AHBPeriphClockCmd(LINKB_DMA_RCC, ENABLE); /* 打开或关闭AHB外设时钟 */

    DMA_StructInit(&dmaConfigStruct); /* 先把DMA配置恢复成默认值 */
    dmaConfigStruct.DMA_BufferSize = LINK_FRAME_BYTES; /* dmaConfigStruct.DMA_BufferSize 执行 一帧最大字节数 */
    dmaConfigStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; /* dmaConfigStruct.DMA_MemoryDataSize 设为 DMA_MemoryDataSize_Byte */
    dmaConfigStruct.DMA_MemoryInc = DMA_MemoryInc_Enable; /* dmaConfigStruct.DMA_MemoryInc 设为 DMA_MemoryInc_Enable */
    dmaConfigStruct.DMA_Mode = DMA_Mode_Normal; /* dmaConfigStruct.DMA_Mode 设为 DMA_Mode_Normal */
    dmaConfigStruct.DMA_PeripheralBaseAddr = (uint32_t)(&(LINK_B->DR)); /* dmaConfigStruct.DMA_PeripheralBaseAddr 设为 (uint32_t)(&(串口2 的 DR)) */
    dmaConfigStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte; /* dmaConfigStruct.DMA_PeripheralDataSize 设为 DMA_PeripheralDataSize_Byte */
    dmaConfigStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable; /* dmaConfigStruct.DMA_PeripheralInc 设为 DMA_PeripheralInc_Disable */
    dmaConfigStruct.DMA_Priority = DMA_Priority_High; /* dmaConfigStruct.DMA_Priority 设为 DMA_Priority_High */
    dmaConfigStruct.DMA_DIR = DMA_DIR_PeripheralDST; /* dmaConfigStruct.DMA_DIR 设为 DMA_DIR_PeripheralDST */
    dmaConfigStruct.DMA_MemoryBaseAddr = (uint32_t)g_linkBTx; /* dmaConfigStruct.DMA_MemoryBaseAddr 设为 (uint32_t)串口2发送缓冲 */
    dmaConfigStruct.DMA_M2M = DMA_M2M_Disable; /* dmaConfigStruct.DMA_M2M 设为 DMA_M2M_Disable */
    DMA_Init(LINKB_TX_DMA, &dmaConfigStruct); /* 按上面的配置初始化DMA通道 */

    DMA_ClearFlag(LINKB_TX_DMA_DONE); /* 清除DMA完成标志 */
    DMA_ClearITPendingBit(LINKB_TX_DMA_DONE_IT); /* 清除DMA中断挂起 */
    DMA_Cmd(LINKB_TX_DMA, ENABLE); /* 使能或关闭DMA通道 */

    dmaConfigStruct.DMA_DIR = DMA_DIR_PeripheralSRC; /* dmaConfigStruct.DMA_DIR 设为 DMA_DIR_PeripheralSRC */
    dmaConfigStruct.DMA_MemoryBaseAddr = (uint32_t)g_linkBRx; /* dmaConfigStruct.DMA_MemoryBaseAddr 设为 (uint32_t)串口2接收缓冲 */
    dmaConfigStruct.DMA_M2M = DMA_M2M_Disable; /* dmaConfigStruct.DMA_M2M 设为 DMA_M2M_Disable */
    DMA_Init(LINKB_RX_DMA, &dmaConfigStruct); /* 按上面的配置初始化DMA通道 */

    DMA_ClearFlag(LINKB_RX_DMA_DONE); /* 清除DMA完成标志 */
    DMA_ClearITPendingBit(LINKB_RX_DMA_DONE_IT); /* 清除DMA中断挂起 */
    DMA_Cmd(LINKB_RX_DMA, ENABLE); /* 使能或关闭DMA通道 */
} /* 语句块结束 */

/* 空闲中断里用 DMA 剩余计数得到帧长，然后重新打开接收。 */
void Com_Idle(void) /* 定义函数 Com_Idle */
{ /* 进入语句块 */
    uint8_t data = 0; /* 定义 data，初值为 0 */
    if ((USART_GetITStatus(LINK_A, USART_IT_IDLE) == SET) && /* 若 (USART_GetITStatus(串口1, USART_IT_IDLE) 等于 有效) 并且 成立 */
        (USART_GetFlagStatus(LINK_A, USART_FLAG_IDLE) == SET)) /* 计算 (USART_GetFlagStatus(串口1, USART_FLAG_IDLE) 等于 有效)) */
    { /* 进入语句块 */
        data = (uint8_t)LINK_A->DR; /* data 设为 (uint8_t)串口1 的 DR */
        USART_ClearITPendingBit(LINK_A, USART_IT_IDLE); /* 清除串口中断挂起 */

        g_linkARxCount = sizeof(g_linkARx) - DMA_GetCurrDataCounter(LINKA_RX_DMA); /* 串口1已收字节数 设为 sizeof(串口1接收缓冲) - DMA_GetCurrDataCounter(LINKA_RX_DMA) */

        DMA_ClearITPendingBit(LINKA_TX_DMA_DONE_IT); /* 清除DMA中断挂起 */
        DMA_Cmd(LINKA_RX_DMA, DISABLE); /* 使能或关闭DMA通道 */
        DMA_SetCurrDataCounter(LINKA_RX_DMA, sizeof(g_linkARx)); /* 重设DMA剩余传输个数 */
        DMA_Cmd(LINKA_RX_DMA, ENABLE); /* 使能或关闭DMA通道 */
    } /* 语句块结束 */
    if ((USART_GetITStatus(LINK_B, USART_IT_IDLE) == SET) && /* 若 (USART_GetITStatus(串口2, USART_IT_IDLE) 等于 有效) 并且 成立 */
        (USART_GetFlagStatus(LINK_B, USART_FLAG_IDLE) == SET)) /* 计算 (USART_GetFlagStatus(串口2, USART_FLAG_IDLE) 等于 有效)) */
    { /* 进入语句块 */
        data = (uint8_t)LINK_B->DR; /* data 设为 (uint8_t)串口2 的 DR */
        USART_ClearITPendingBit(LINK_B, USART_IT_IDLE); /* 清除串口中断挂起 */

        g_linkBRxCount = sizeof(g_linkBRx) - DMA_GetCurrDataCounter(LINKB_RX_DMA); /* 串口2已收字节数 设为 sizeof(串口2接收缓冲) - DMA_GetCurrDataCounter(LINKB_RX_DMA) */

        DMA_ClearITPendingBit(LINKB_TX_DMA_DONE_IT); /* 清除DMA中断挂起 */
        DMA_Cmd(LINKB_RX_DMA, DISABLE); /* 使能或关闭DMA通道 */
        DMA_SetCurrDataCounter(LINKB_RX_DMA, sizeof(g_linkBRx)); /* 重设DMA剩余传输个数 */
        DMA_Cmd(LINKB_RX_DMA, ENABLE); /* 使能或关闭DMA通道 */
    } /* 语句块结束 */
    (void)data; /* 计算 (void)data */
} /* 语句块结束 */

/* 串口 1 通过 DMA 发送一帧。 */
void Com1_Push(char *DataBuf, uint16_t txDataLen) /* 定义函数 Com1_Push */
{ /* 进入语句块 */
    #ifdef USE_USART2 /* 若该宏已定义则编译后续代码 */
        LinkBDir_Tx; /* 执行 串口2切到发送 */
    #endif /* 编译条件结束 */

    memcpy((uint8_t*)g_linkATx, DataBuf, txDataLen); /* 复制一段内存 */

    USART_DMACmd(LINK_A, USART_DMAReq_Tx, DISABLE); /* 打开或关闭串口的DMA请求 */
    DMA_Cmd(LINKA_TX_DMA, DISABLE); /* 使能或关闭DMA通道 */

    DMA_ClearFlag(LINKA_RX_DMA_DONE); /* 清除DMA完成标志 */
    DMA_SetCurrDataCounter(LINKA_TX_DMA, txDataLen); /* 重设DMA剩余传输个数 */

    DMA_Cmd(LINKA_TX_DMA, ENABLE); /* 使能或关闭DMA通道 */
    USART_DMACmd(LINK_A, USART_DMAReq_Tx, ENABLE); /* 打开或关闭串口的DMA请求 */

    #ifdef USE_USART2 /* 若该宏已定义则编译后续代码 */
        while(USART_GetFlagStatus(LINK_A, USART_FLAG_TC) == RESET); /* 当 USART_GetFlagStatus(串口1, USART_FLAG_TC) 等于 无效 时重复 */
        USART_ClearFlag(LINK_A, USART_FLAG_TC); /* 清除串口标志 */
        LinkBDir_Rx; /* 执行 串口2切到接收 */
    #endif /* 编译条件结束 */
} /* 语句块结束 */

/* 串口 2 发送。发送前切到发送方向，完成后再切回接收。 */
void Com2_Push(char *DataBuf2, uint16_t txDataLen2) /* 定义函数 Com2_Push */
{ /* 进入语句块 */
    LinkBDir_Tx; /* 执行 串口2切到发送 */
    memcpy((uint8_t*)g_linkBTx, DataBuf2, txDataLen2); /* 复制一段内存 */

    USART_DMACmd(LINK_B, USART_DMAReq_Tx, DISABLE); /* 打开或关闭串口的DMA请求 */
    DMA_Cmd(LINKB_TX_DMA, DISABLE); /* 使能或关闭DMA通道 */

    DMA_ClearFlag(LINKB_RX_DMA_DONE); /* 清除DMA完成标志 */
    DMA_SetCurrDataCounter(LINKB_TX_DMA, txDataLen2); /* 重设DMA剩余传输个数 */

    DMA_Cmd(LINKB_TX_DMA, ENABLE); /* 使能或关闭DMA通道 */
    USART_DMACmd(LINK_B, USART_DMAReq_Tx, ENABLE); /* 打开或关闭串口的DMA请求 */

    while(USART_GetFlagStatus(LINK_B, USART_FLAG_TC) == RESET); /* 当 USART_GetFlagStatus(串口2, USART_FLAG_TC) 等于 无效 时重复 */
    USART_ClearFlag(LINK_B, USART_FLAG_TC); /* 清除串口标志 */
    LinkBDir_Rx; /* 执行 串口2切到接收 */
} /* 语句块结束 */

/* 串口 2 发送，不改变方向脚。 */
void Com2_PushBare(char *DataBuf2, uint16_t txDataLen2) /* 定义函数 Com2_PushBare */
{ /* 进入语句块 */
    memcpy((uint8_t*)g_linkBTx, DataBuf2, txDataLen2); /* 复制一段内存 */

    USART_DMACmd(LINK_B, USART_DMAReq_Tx, DISABLE); /* 打开或关闭串口的DMA请求 */
    DMA_Cmd(LINKB_TX_DMA, DISABLE); /* 使能或关闭DMA通道 */

    DMA_ClearFlag(LINKB_RX_DMA_DONE); /* 清除DMA完成标志 */
    DMA_SetCurrDataCounter(LINKB_TX_DMA, txDataLen2); /* 重设DMA剩余传输个数 */

    DMA_Cmd(LINKB_TX_DMA, ENABLE); /* 使能或关闭DMA通道 */
    USART_DMACmd(LINK_B, USART_DMAReq_Tx, ENABLE); /* 打开或关闭串口的DMA请求 */

    while(USART_GetFlagStatus(LINK_B, USART_FLAG_TC) == RESET); /* 当 USART_GetFlagStatus(串口2, USART_FLAG_TC) 等于 无效 时重复 */
    USART_ClearFlag(LINK_B, USART_FLAG_TC); /* 清除串口标志 */
} /* 语句块结束 */

#if defined (__CC_ARM) || defined (__ICCARM__) || (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)) /* 按编译条件选择后续代码 */

/* printf 重定向到串口 1。 */
int fputc(int ch, FILE *f) /* 定义函数 fputc */
{ /* 进入语句块 */
    (void)f; /* 计算 (void)f */
    USART_SendData(LINK_A_DEBUG, (uint8_t)ch); /* 发送一个字节 */

    while (USART_GetFlagStatus(LINK_A_DEBUG, USART_FLAG_TXE) == RESET); /* 当 USART_GetFlagStatus(调试串口, USART_FLAG_TXE) 等于 无效 时重复 */

    return (ch); /* 返回 (ch) */
} /* 语句块结束 */

#elif defined (__GNUC__) /* 否则按下一个编译条件 */

/* GCC 下 printf 的单字符出口。 */
int __io_putchar(int ch) /* 定义函数 __io_putchar */
{ /* 进入语句块 */
    USART_SendData(LINK_A_DEBUG, (uint16_t)ch); /* 发送一个字节 */

    while (USART_GetFlagStatus(LINK_A_DEBUG, USART_FLAG_TXE) == RESET); /* 当 USART_GetFlagStatus(调试串口, USART_FLAG_TXE) 等于 无效 时重复 */

    return ch; /* 返回 ch */
} /* 语句块结束 */

/* GCC 下 printf 的缓冲区出口。 */
int _write(int file, char *ptr, int len) /* 定义函数 _write */
{ /* 进入语句块 */
    int i; /* 定义 i */
    (void)file; /* 计算 (void)file */
    for (i = 0; i < len; i++) /* 按括号中的初值、条件和步进循环 */
    { /* 进入语句块 */
        __io_putchar(*ptr++); /* 更新 __io_putchar(*ptr */
    } /* 语句块结束 */

    return len; /* 返回 len */
} /* 语句块结束 */

#else /* 编译条件的另一支 */
#warning Not supported compiler type /* 给编译器一条提示 */
#endif /* 编译条件结束 */
