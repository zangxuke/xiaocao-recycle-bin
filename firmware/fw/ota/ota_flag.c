/*
 * 升级标志读写。放在备份寄存器里，软复位后仍然有效，断电即失效——
 * 正好符合"请求一次升级"的语义，不用担心标志永久粘住。
 */
#include "ota_flag.h"

/* 备份域要先用 PWR/BKP 时钟，再开写保护，否则写不进去。 */
static void Ota_BackupOpen(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    PWR_BackupAccessCmd(ENABLE);
}

void Ota_FlagSet(void)
{
    Ota_BackupOpen();
    BKP_WriteBackupRegister(OTA_FLAG_REG, OTA_FLAG_MAGIC);
}

void Ota_FlagClear(void)
{
    Ota_BackupOpen();
    BKP_WriteBackupRegister(OTA_FLAG_REG, 0x0000);
}

uint8_t Ota_FlagRead(void)
{
    Ota_BackupOpen();
    return (BKP_ReadBackupRegister(OTA_FLAG_REG) == OTA_FLAG_MAGIC) ? 1 : 0;
}
