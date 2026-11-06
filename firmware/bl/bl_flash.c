/*
 * 镜像层实现。Flash 操作全部按半字写，擦除以 1KB 页为单位。
 */
#include "bl_flash.h"
#include "bl_cfg.h"

/* CRC32 半字节查表，16 项只占 64 字节，比 256 项的表省 Flash。 */
static const uint32_t g_crcTable[16] =
{
    0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC,
    0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
    0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C,
    0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C
};

uint32_t Bl_Crc32(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFF;
    uint32_t i;

    for (i = 0; i < len; i++)
    {
        crc ^= data[i];
        crc = (crc >> 4) ^ g_crcTable[crc & 0x0F];
        crc = (crc >> 4) ^ g_crcTable[crc & 0x0F];
    }

    return crc ^ 0xFFFFFFFF;
}

static void Flash_WaitBusy(void)
{
    while (FLASH->SR & FLASH_SR_BSY)
        ;
}

static void Flash_Unlock(void)
{
    if (FLASH->CR & FLASH_CR_LOCK)
    {
        FLASH->KEYR = 0x45670123;
        FLASH->KEYR = 0xCDEF89AB;
    }
}

static void Flash_Lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

/* 只允许擦应用区和元数据页，Bootloader 自身与参数区一律拒绝。 */
static uint8_t Flash_AddrAllowed(uint32_t addr)
{
    if (addr < APP_BASE)
        return 0;
    if (addr >= PARAM_BASE)
        return 0;
    return 1;
}

uint8_t Bl_ErasePage(uint32_t addr)
{
    if ((addr % FLASH_PAGE_BYTES) != 0)
        return 0;
    if (!Flash_AddrAllowed(addr))
        return 0;

    Flash_Unlock();
    Flash_WaitBusy();
    FLASH->SR = FLASH_SR_EOP | FLASH_SR_PGERR | FLASH_SR_WRPRTERR;

    FLASH->CR |= FLASH_CR_PER;
    FLASH->AR = addr;
    FLASH->CR |= FLASH_CR_STRT;
    Flash_WaitBusy();

    FLASH->CR &= ~FLASH_CR_PER;
    Flash_Lock();

    /* 擦完回读，非 0xFF 说明这一页有问题 */
    return (*(volatile uint32_t *)addr == 0xFFFFFFFF) ? 1 : 0;
}

uint8_t Bl_Program(uint32_t addr, const uint8_t *data, uint32_t len)
{
    uint32_t i;
    uint16_t half;

    if ((addr & 1) || (len & 1))
        return 0;
    if (!Flash_AddrAllowed(addr) || !Flash_AddrAllowed(addr + len - 1))
        return 0;

    Flash_Unlock();
    Flash_WaitBusy();
    FLASH->SR = FLASH_SR_EOP | FLASH_SR_PGERR | FLASH_SR_WRPRTERR;
    FLASH->CR |= FLASH_CR_PG;

    for (i = 0; i < len; i += 2)
    {
        half = (uint16_t)data[i] | ((uint16_t)data[i + 1] << 8);
        *(volatile uint16_t *)(addr + i) = half;
        Flash_WaitBusy();

        if (FLASH->SR & (FLASH_SR_PGERR | FLASH_SR_WRPRTERR))
        {
            FLASH->CR &= ~FLASH_CR_PG;
            FLASH->SR = FLASH_SR_PGERR | FLASH_SR_WRPRTERR;
            Flash_Lock();
            return 0;
        }
    }

    FLASH->CR &= ~FLASH_CR_PG;
    Flash_Lock();
    FLASH->SR = FLASH_SR_EOP;

    return 1;
}

void Bl_MetaRead(Bl_Meta_t *meta)
{
    const uint32_t *src = (const uint32_t *)META_BASE;
    uint32_t *dst = (uint32_t *)meta;
    uint8_t i;

    for (i = 0; i < (sizeof(Bl_Meta_t) / 4); i++)
        dst[i] = src[i];
}

uint8_t Bl_MetaErase(void)
{
    return Bl_ErasePage(META_BASE);
}

uint8_t Bl_MetaWrite(uint32_t version, uint32_t size, uint32_t crc32)
{
    Bl_Meta_t meta;
    uint8_t i;

    meta.magic = BL_META_MAGIC;
    meta.version = version;
    meta.size = size;
    meta.crc32 = crc32;
    meta.state = BL_META_VALID;
    for (i = 0; i < 3; i++)
        meta.spare[i] = 0xFFFFFFFF;

    if (!Bl_MetaErase())
        return 0;

    return Bl_Program(META_BASE, (const uint8_t *)&meta, sizeof(meta));
}

/* 元数据还没写过时（第一次用 SWD 烧应用就是这种情况），退一步看应用区开头的
   向量表是否像个正常镜像：初始 SP 要落在 20KB SRAM 内，复位向量要落在应用区内
   且是 Thumb 地址。Flash 擦干净后全是 0xFF，三个条件都不满足，不会误判。
   注意只在元数据页完全空白时用这个降级判断：升级传到一半断电时元数据的 magic
   还在、只是 state 无效，那种情况必须坚持判无效，否则会跳到半截固件上跑飞。 */
static uint8_t Bl_VectorLooksValid(void)
{
    uint32_t sp = *(volatile uint32_t *)APP_BASE;
    uint32_t pc = *(volatile uint32_t *)(APP_BASE + 4);

    if ((sp < 0x20000000u) || (sp > 0x20005000u))
        return 0;
    if ((pc < (APP_BASE + 0x100u)) || (pc >= (APP_BASE + APP_MAX)))
        return 0;
    if ((pc & 1u) == 0)
        return 0;

    return 1;
}

uint8_t Bl_ImageValid(void)
{
    Bl_Meta_t meta;

    Bl_MetaRead(&meta);

    /* 元数据页空白：从来没通过 OTA 升过级，认可 SWD 烧进去的镜像 */
    if (meta.magic != BL_META_MAGIC)
        return Bl_VectorLooksValid();
    if (meta.state != BL_META_VALID)
        return 0;
    if ((meta.size == 0) || (meta.size > APP_MAX))
        return 0;
    if (Bl_Crc32((const uint8_t *)APP_BASE, meta.size) != meta.crc32)
        return 0;

    return 1;
}
