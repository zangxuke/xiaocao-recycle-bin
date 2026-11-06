/*
 * Bootloader 的全部可配置项：Flash 分区、帧协议常量、升级标志。
 *
 * 分区（STM32F103C8T6，64KB Flash，1KB 一页）：
 *   0x08000000 - 0x08000FFF  Bootloader   4KB   page 0-3
 *   0x08001000 - 0x0800DBFF  应用区      51KB   page 4-54
 *   0x0800DC00 - 0x0800DFFF  镜像元数据   1KB   page 55
 *   0x0800E000 - 0x0800FFFF  参数区       8KB   page 56-63，应用沿用，不动
 */
#ifndef _BL_CFG_H_
#define _BL_CFG_H_

#define BL_BASE              ((unsigned int)(0x08000000)) /* Bootloader 起始地址 */
#define BL_BYTES             ((unsigned int)(0x00001000)) /* Bootloader 占用 4KB */

#define APP_BASE             ((unsigned int)(0x08001000)) /* 应用区起始，向量表也在这里 */
#define APP_MAX              ((unsigned int)(0x0000CC00)) /* 应用区 51KB */

#define META_BASE            ((unsigned int)(0x0800DC00)) /* 镜像元数据所在页 */
#define PARAM_BASE           ((unsigned int)(0x0800E000)) /* 参数区起始，Bootloader 绝不越界 */

#define FLASH_PAGE_BYTES     ((unsigned int)(1024)) /* 芯片每页 1KB，擦除最小单位 */

#define BL_VERSION           0x0100 /* Bootloader 版本，V1.00 */

/* 串口：两路同时监听，谁先收到帧就用谁，手机接哪一路都能升级 */
#define BL_BAUD              115200 /* 波特率，与主机协议一致 */
#define BL_USART1_PCLK       72000000 /* APB2 时钟，正常 72MHz */
#define BL_USART2_PCLK       36000000 /* APB1 时钟，正常 36MHz */

/* 帧：AA 55 | CMD | SEQ | LEN_L LEN_H | PAYLOAD | CRC16_L CRC16_H */
#define BL_HEAD0             0xAA /* 帧头第一字节 */
#define BL_HEAD1             0x55 /* 帧头第二字节 */
#define BL_FRAME_MAX         128 /* 单帧负载上限 */
#define BL_DATA_MAX          124 /* 数据帧负载上限 = 128 - 4 字节偏移，且能被 4 整除 */
#define BL_RX_BYTE_MS        100 /* 单字节接收超时，超时视为半截帧丢弃 */

#define BL_LISTEN_MS         500 /* 上电无升级标志时只监听这么久，之后直接进应用 */
#define BL_SESSION_IDLE_MS   5000 /* 会话中多久没有有效帧就结束 */
#define BL_OTA_IDLE_MS       180000 /* 有升级标志但主机跑了，最多等 3 分钟再回应用 */

/* 升级标志放在备份寄存器 DR2（DR1 已被 RTC 占用） */
#define BL_FLAG_REG_INDEX    2 /* 使用 BKP->DR2 */
#define BL_FLAG_MAGIC        0x4F54 /* 'OT'，16 位，备份寄存器放得下 */

/* 镜像元数据，32 字节，写在 META_BASE */
#define BL_META_MAGIC        0x474D4649 /* 'FIMG' */
#define BL_META_VALID        0xA5A5A5A5 /* state 等于它才算有效镜像 */

#endif
