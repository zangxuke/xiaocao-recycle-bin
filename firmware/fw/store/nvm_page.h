/*
 * STM32F103C8 的参数区：0x0800E000 起，共 8 页。
 */
#ifndef _NVM_PAGE_H_ /* 头文件保护：尚未包含时才继续 */
#define _NVM_PAGE_H_ /* 定义头文件保护宏 */

#include <string.h> /* 包含 string.h */
#include "app_boot.h" /* 包含 app_boot.h */
#include "profile_def.h" /* 包含 profile_def.h */
#include "com_dma.h" /* 包含 com_dma.h */

#define STORE_PAGE_COUNT          8 /* 定义宏 STORE_PAGE_COUNT */

#define STORE_CHIP_BASE                    ((uint32_t)(0x08000000)) /* 定义宏 STORE_CHIP_BASE */
#define STORE_CHIP_BYTES                          (64 * 1024) /* 定义宏 STORE_CHIP_BYTES */
#define STORE_CHIP_END                      ((uint32_t)(STORE_CHIP_BASE + STORE_CHIP_BYTES)) /* 定义宏 STORE_CHIP_END */
#define STORE_PAGE_BYTES                     ((uint32_t)(1024)) /* 宏：一页字节数 */

#define STORE_AREA_BYTES               ((uint32_t)(STORE_PAGE_BYTES * STORE_PAGE_COUNT)) /* 定义宏 STORE_AREA_BYTES */

/* Last 8KB of STM32F103C8T6 (64KB) is reserved for parameters. */
#define STORE_AREA_BASE               ((uint32_t)(STORE_CHIP_END - STORE_AREA_BYTES)) /* 宏：参数区起始地址 */

#define STORE_AREA_END                 (STORE_AREA_BASE + STORE_AREA_BYTES) /* 宏：参数区结束地址 */

/* 从参数区逐字节读出。越界返回失败。 */
int Cfg_Read(uint32_t readAddr, uint8_t *pData, uint32_t len); /* 声明函数 Cfg_Read */
/* 地址和长度都要 4 字节对齐。跨页时拆成多次页编程。 */
int Cfg_Burn(uint32_t writeAddr, uint8_t *pData, uint32_t len); /* 声明函数 Cfg_Burn */

/* 首字节为 1 则装入已存参数，否则写入出厂值。 */
void Cfg_BringUp(void); /* 声明函数 Cfg_BringUp */
/* 把当前参数打包写回 Flash。 */
void Cfg_Commit(void); /* 声明函数 Cfg_Commit */
/* 恢复出厂参数并写回 Flash。序列号也回到默认值。 */
void Cfg_Factory(void); /* 声明函数 Cfg_Factory */
/* 从串口 1 打印当前参数。 */
void Cfg_Trace(void); /* 声明函数 Cfg_Trace */

#endif /* 编译条件结束 */
