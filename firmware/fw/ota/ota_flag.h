/*
 * 应用侧的升级标志。应用只负责"告诉 Bootloader 下次上电进升级模式"，
 * 真正的接收和写 Flash 全在 Bootloader 里，应用不掺和。
 */
#ifndef _OTA_FLAG_H_
#define _OTA_FLAG_H_

#include "stm32f10x.h"

/* DR1 已被 RTC 的时钟标志占用，这里用 DR2，与 Bootloader 的 bl_cfg.h 保持一致 */
#define OTA_FLAG_REG        BKP_DR2
#define OTA_FLAG_MAGIC      0x4F54 /* 'OT' */

/* 写入升级标志。复位后 Bootloader 会读它。 */
void Ota_FlagSet(void);
/* 清除升级标志。 */
void Ota_FlagClear(void);
/* 读升级标志，返回 1 表示有升级请求。 */
uint8_t Ota_FlagRead(void);

#endif
