/*
 * 协议层：帧收发、命令分发、升级会话。
 */
#ifndef _BL_PROTO_H_
#define _BL_PROTO_H_

#include "stm32f10x.h"

/* 命令字。应答统一是命令字 | 0x80。 */
#define BL_CMD_PING    0x01 /* 握手，空负载 */
#define BL_CMD_BEGIN   0x02 /* 开始：size(4) crc32(4) version(4) */
#define BL_CMD_DATA    0x03 /* 数据：offset(4) + 数据（4 字节对齐） */
#define BL_CMD_END     0x04 /* 结束：size(4) crc32(4) */
#define BL_CMD_JUMP    0x05 /* 立即跳转到应用 */

/* 应答状态码，放在应答负载第一个字节。 */
#define BL_ST_OK        0x00 /* 成功 */
#define BL_ST_UNKNOWN   0x01 /* 不认识的命令 */
#define BL_ST_PARAM     0x02 /* 参数不合法 */
#define BL_ST_FLASH     0x03 /* Flash 擦写失败 */
#define BL_ST_CRC       0x04 /* CRC 校验不通过 */
#define BL_ST_NOSTART   0x05 /* 还没收到 BEGIN */
#define BL_ST_OFFSET    0x06 /* 偏移不合法 */

/*
 * 开一个升级会话。
 * firstWaitMs：等第一帧的时间，0 表示一直等（没有可用固件时）。
 * idleMs：进入会话后多久没有有效帧就结束，0 表示一直等。
 * 返回值：0 表示从头到尾没收到过有效帧，1 表示会话正常结束。
 * 收到 JUMP 或升级成功后跳转，函数不返回。
 */
uint8_t Bl_Session(uint32_t firstWaitMs, uint32_t idleMs);

#endif
