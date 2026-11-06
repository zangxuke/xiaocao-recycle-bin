/*
 * 镜像层：Flash 擦写、元数据读写、整包 CRC32 校验。
 */
#ifndef _BL_FLASH_H_
#define _BL_FLASH_H_

#include "stm32f10x.h"

/* 写在 0x0800DC00 那一页的镜像描述，32 字节 */
typedef struct
{
    uint32_t magic;   /* 等于 BL_META_MAGIC 表示本页被写过 */
    uint32_t version; /* 应用版本号，主机下发时带上，原样保存 */
    uint32_t size;    /* 应用区有效字节数 */
    uint32_t crc32;   /* 应用区前 size 字节的 CRC32 */
    uint32_t state;   /* 等于 BL_META_VALID 才是可用镜像 */
    uint32_t spare[3]; /* 预留 */
} Bl_Meta_t;

/* 标准 CRC32（多项式 0xEDB88320，与 zlib/安卓端一致）。 */
uint32_t Bl_Crc32(const uint8_t *data, uint32_t len);

/* 擦一页，地址必须 1KB 对齐且在应用区或元数据页范围内。 */
uint8_t Bl_ErasePage(uint32_t addr);
/* 写一段数据，地址和长度都要求偶数对齐。 */
uint8_t Bl_Program(uint32_t addr, const uint8_t *data, uint32_t len);

/* 读出元数据，内容直接来自 Flash。 */
void Bl_MetaRead(Bl_Meta_t *meta);
/* 清掉元数据（擦除元数据页），收到 BEGIN 时立刻做，旧镜像即作废。 */
uint8_t Bl_MetaErase(void);
/* 写入元数据（会先擦页再写 32 字节）。 */
uint8_t Bl_MetaWrite(uint32_t version, uint32_t size, uint32_t crc32);

/* 判断当前是否有一份完好可跑的应用镜像。 */
uint8_t Bl_ImageValid(void);

#endif
