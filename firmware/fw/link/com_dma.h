/*
 * 串口引脚、DMA 通道和收发缓冲。单帧最长 256 字节。
 */
#ifndef _COM_DMA_H_ /* 头文件保护：尚未包含时才继续 */
#define _COM_DMA_H_ /* 定义头文件保护宏 */

#include "stdio.h" /* 包含 stdio.h */
#include "string.h" /* 包含 string.h */
#include "app_boot.h" /* 包含 app_boot.h */

#define LINK_A_DEBUG         USART1 /* 宏：调试串口 */
#define LINK_A            USART1 /* 宏：串口1 */
#define LINKA_IRQn        USART1_IRQn /* 定义宏 LINKA_IRQn */
#define LINKA_RCC           RCC_APB2Periph_USART1 /* 定义宏 LINKA_RCC */
#define LINKA_BAUD          115200 /* 定义宏 LINKA_BAUD */
#define LINKA_TX_PORT        GPIOA /* 定义宏 LINKA_TX_PORT */
#define LINKA_TX_PIN         GPIO_Pin_9 /* 宏：串口1发送引脚PA9 */
#define LINKA_TX_RCC         RCC_APB2Periph_GPIOA /* 定义宏 LINKA_TX_RCC */
#define LINKA_RX_PORT        GPIOA /* 定义宏 LINKA_RX_PORT */
#define LINKA_RX_PIN         GPIO_Pin_10 /* 宏：串口1接收引脚PA10 */
#define LINKA_RX_RCC         RCC_APB2Periph_GPIOA /* 定义宏 LINKA_RX_RCC */
#define LINKA_DMA_RCC        RCC_AHBPeriph_DMA1 /* 定义宏 LINKA_DMA_RCC */
#define LINKA_TX_DMA       DMA1_Channel4 /* 定义宏 LINKA_TX_DMA */
#define LINKA_RX_DMA       DMA1_Channel5 /* 定义宏 LINKA_RX_DMA */
#define LINKA_TX_DMA_DONE     DMA1_FLAG_TC4 /* 定义宏 LINKA_TX_DMA_DONE */
#define LINKA_TX_DMA_DONE_IT DMA1_IT_TC4 /* 定义宏 LINKA_TX_DMA_DONE_IT */
#define LINKA_RX_DMA_DONE     DMA1_FLAG_TC5 /* 定义宏 LINKA_RX_DMA_DONE */
#define LINKA_RX_DMA_DONE_IT DMA1_IT_TC5 /* 定义宏 LINKA_RX_DMA_DONE_IT */

#define LINK_B_DBG         USART2 /* 定义宏 LINK_B_DBG */
#define LINK_B            USART2 /* 宏：串口2 */
#define LINKB_IRQn        USART2_IRQn /* 定义宏 LINKB_IRQn */
#define LINKB_RCC           RCC_APB1Periph_USART2 /* 定义宏 LINKB_RCC */
#define LINKB_BAUD          115200 /* 定义宏 LINKB_BAUD */
#define LINKB_TX_PORT        GPIOA /* 定义宏 LINKB_TX_PORT */
#define LINKB_TX_PIN         GPIO_Pin_2 /* 宏：串口2发送引脚PA2 */
#define LINKB_TX_RCC         RCC_APB2Periph_GPIOA /* 定义宏 LINKB_TX_RCC */
#define LINKB_RX_PORT        GPIOA /* 定义宏 LINKB_RX_PORT */
#define LINKB_RX_PIN         GPIO_Pin_3 /* 宏：串口2接收引脚PA3 */
#define LINKB_RX_RCC         RCC_APB2Periph_GPIOA /* 定义宏 LINKB_RX_RCC */
#define LINKB_DMA_RCC        RCC_AHBPeriph_DMA1 /* 定义宏 LINKB_DMA_RCC */
#define LINKB_TX_DMA       DMA1_Channel7 /* 定义宏 LINKB_TX_DMA */
#define LINKB_RX_DMA       DMA1_Channel6 /* 定义宏 LINKB_RX_DMA */
#define LINKB_TX_DMA_DONE     DMA1_FLAG_TC7 /* 定义宏 LINKB_TX_DMA_DONE */
#define LINKB_TX_DMA_DONE_IT DMA1_IT_TC7 /* 定义宏 LINKB_TX_DMA_DONE_IT */
#define LINKB_RX_DMA_DONE     DMA1_FLAG_TC6 /* 定义宏 LINKB_RX_DMA_DONE */
#define LINKB_RX_DMA_DONE_IT DMA1_IT_TC6 /* 定义宏 LINKB_RX_DMA_DONE_IT */
#define LINKB_DIR_PORT      GPIOB /* 定义宏 LINKB_DIR_PORT */
#define LINKB_DIR_PIN       GPIO_Pin_12 /* 宏：串口2方向引脚PB12 */
#define LINKB_DIR_RCC       RCC_APB2Periph_GPIOB /* 定义宏 LINKB_DIR_RCC */
#define LinkBDir_Tx        LINKB_DIR_PORT->BSRR = LINKB_DIR_PIN /* 宏：串口2切到发送 */
#define LinkBDir_Rx       LINKB_DIR_PORT->BRR = LINKB_DIR_PIN /* 宏：串口2切到接收 */

#define LINK_FRAME_BYTES       (256) /* 宏：一帧最大字节数 */

extern uint16_t g_linkARxCount; /* 声明外部对象 串口1已收字节数 */
extern char g_linkARx[LINK_FRAME_BYTES]; /* 声明外部对象 串口1接收缓冲 */
extern uint16_t g_linkBRxCount; /* 声明外部对象 串口2已收字节数 */
extern char g_linkBRx[LINK_FRAME_BYTES]; /* 声明外部对象 串口2接收缓冲 */

/* 串口 1 引脚：PA9 发送，PA10 接收。 */
void Com1_Pins(void); /* 声明函数 Com1_Pins */
/* 串口 1：115200 8N1，打开空闲中断。 */
void Com1_Open(void); /* 声明函数 Com1_Open */
/* 串口 1 DMA：通道 4 发送，通道 5 接收。 */
void Com1_Dma(void); /* 声明函数 Com1_Dma */
/* 串口 2 引脚：PA2/PA3，PB12 为方向脚，默认接收。 */
void Com2_Pins(void); /* 声明函数 Com2_Pins */
/* 串口 2：115200 8N1，时钟来自 APB1。 */
void Com2_Open(void); /* 声明函数 Com2_Open */
/* 串口 2 DMA：通道 7 发送，通道 6 接收。 */
void Com2_Dma(void); /* 声明函数 Com2_Dma */
/* 空闲中断里用 DMA 剩余计数得到帧长，然后重新打开接收。 */
void Com_Idle(void); /* 声明函数 Com_Idle */
/* 串口 1 通过 DMA 发送一帧。 */
void Com1_Push(char *DataBuf, uint16_t txDataLen); /* 声明函数 Com1_Push */
/* 串口 2 发送。发送前切到发送方向，完成后再切回接收。 */
void Com2_Push(char *DataBuf2, uint16_t txDataLen2); /* 声明函数 Com2_Push */
/* 串口 2 发送，不改变方向脚。 */
void Com2_PushBare(char *DataBuf2, uint16_t txDataLen2); /* 声明函数 Com2_PushBare */

#endif /* 编译条件结束 */
