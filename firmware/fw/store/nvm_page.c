/*
 * 参数存在 Flash 末尾 8KB。写入按页读改擦再编程，比例系数以 1e8 倍整数保存。
 */
#include "nvm_page.h" /* 包含 nvm_page.h */

static uint8_t g_pageMirror[STORE_PAGE_BYTES]; /* 定义 Flash页镜像 */

/* 先读出整页，改动目标字节，再擦除并按字写回。 */
static int Cfg_BurnPage(uint32_t writeAddr, const uint8_t *pData, uint32_t len) /* 定义函数 Cfg_BurnPage */
{ /* 进入语句块 */
    uint32_t startAddr; /* 定义 startAddr */
    uint32_t offsetAddr; /* 定义 offsetAddr */
    uint32_t i = 0; /* 定义 i，初值为 0 */
    uint8_t *pTemp = g_pageMirror; /* 定义 pTemp，初值为 Flash页镜像 */
    FLASH_Status flashStatus = FLASH_COMPLETE; /* 定义 flashStatus，初值为 FLASH_COMPLETE */

    startAddr = writeAddr / STORE_PAGE_BYTES * STORE_PAGE_BYTES; /* startAddr 设为 writeAddr / 一页字节数 * 一页字节数 */
    offsetAddr = writeAddr % STORE_PAGE_BYTES; /* offsetAddr 设为 writeAddr % 一页字节数 */

    if ((len == 0)) /* 若 (len 等于 0) 成立 */
        return FLASH_COMPLETE; /* 返回 FLASH_COMPLETE */

    if ((writeAddr < STORE_AREA_BASE) || ((writeAddr + len) > STORE_AREA_END)) /* 若 (writeAddr 小于 参数区起始地址) 或者 ((writeAddr + len) 大于 参数区结束地址) 成立 */
        return -1; /* 返回 -1 */

    if (pData == NULL) /* 若 pData 等于 空指针 成立 */
        return -1; /* 返回 -1 */

    FLASH_Unlock(); /* 解锁Flash编程 */

    Cfg_Read(startAddr, g_pageMirror, STORE_PAGE_BYTES); /* 从参数区读出数据 */

    for (i = 0; i < len; i++) /* 按括号中的初值、条件和步进循环 */
    { /* 进入语句块 */
        g_pageMirror[offsetAddr + i] = pData[i]; /* Flash页镜像[offsetAddr + i] 设为 pData[i] */
    } /* 语句块结束 */

    if ((flashStatus = FLASH_ErasePage(startAddr)) != FLASH_COMPLETE) /* 若 (flashStatus = FLASH_ErasePage(startAddr)) 不等于 FLASH_COMPLETE 成立 */
    { /* 进入语句块 */
        return flashStatus; /* 返回 flashStatus */
    } /* 语句块结束 */

    for (i = 0; i < STORE_PAGE_BYTES / 4; i++) /* 按括号中的初值、条件和步进循环 */
    { /* 进入语句块 */
        if ((flashStatus = FLASH_ProgramWord(startAddr, *(uint32_t *)pTemp)) != FLASH_COMPLETE) /* 若 (flashStatus = FLASH_ProgramWord(startAddr, *(uint32_t *)pTemp)) 不等于 FLASH_COMPLETE 成立 */
        { /* 进入语句块 */
            return flashStatus; /* 返回 flashStatus */
        } /* 语句块结束 */
        startAddr += 4; /* startAddr + 设为 4 */
        pTemp += 4; /* pTemp + 设为 4 */
    } /* 语句块结束 */

    FLASH_Lock(); /* 重新锁上Flash */

    return FLASH_COMPLETE; /* 返回 FLASH_COMPLETE */
} /* 语句块结束 */

/* 地址和长度都要 4 字节对齐。跨页时拆成多次页编程。 */
int Cfg_Burn(uint32_t writeAddr, uint8_t *pData, uint32_t len) /* 定义函数 Cfg_Burn */
{ /* 进入语句块 */
    uint32_t numOfPage = 0, numOfByte = 0, offsetAddr = 0; /* 定义 numOfPage，初值为 0, numOfByte = 0, offsetAddr = 0 */
    uint32_t count = 0, temp = 0; /* 定义 count，初值为 0, temp = 0 */
    int writeStatus = 0; /* 定义 writeStatus，初值为 0 */

    if ((len == 0)) /* 若 (len 等于 0) 成立 */
        return FLASH_COMPLETE; /* 返回 FLASH_COMPLETE */

    if ((writeAddr % 4 != 0) || (len % 4 != 0)) /* 若 (writeAddr % 4 不等于 0) 或者 (len % 4 不等于 0) 成立 */
        return -1; /* 返回 -1 */

    offsetAddr = writeAddr % STORE_PAGE_BYTES; /* offsetAddr 设为 writeAddr % 一页字节数 */

    count = STORE_PAGE_BYTES - offsetAddr; /* count 设为 一页字节数 - offsetAddr */

    numOfPage = len / STORE_PAGE_BYTES; /* numOfPage 设为 len / 一页字节数 */

    numOfByte = len % STORE_PAGE_BYTES; /* numOfByte 设为 len % 一页字节数 */

    if (offsetAddr == 0) /* 若 offsetAddr 等于 0 成立 */
    { /* 进入语句块 */
        if(numOfPage == 0) /* 若 numOfPage 等于 0 成立 */
        { /* 进入语句块 */
            numOfPage = 1; /* numOfPage 设为 1 */
        } /* 语句块结束 */

        while(numOfPage--) /* 当 numOfPage-- 时重复 */
        { /* 进入语句块 */
            if ((writeStatus = Cfg_BurnPage(writeAddr, pData, len)) != FLASH_COMPLETE) /* 若 (writeStatus = Cfg_BurnPage(writeAddr, pData, len)) 不等于 FLASH_COMPLETE 成立 */
            { /* 进入语句块 */
                return writeStatus; /* 返回 writeStatus */
            } /* 语句块结束 */

            writeAddr +=  STORE_PAGE_BYTES; /* writeAddr + 执行 一页字节数 */
            pData += STORE_PAGE_BYTES; /* pData + 执行 一页字节数 */
        } /* 语句块结束 */

        if ((writeStatus = Cfg_BurnPage(writeAddr, pData, numOfByte)) != FLASH_COMPLETE) /* 若 (writeStatus = Cfg_BurnPage(writeAddr, pData, numOfByte)) 不等于 FLASH_COMPLETE 成立 */
        { /* 进入语句块 */
            return writeStatus; /* 返回 writeStatus */
        } /* 语句块结束 */
    } /* 语句块结束 */
    else /* 上述条件不成立时 */
    { /* 进入语句块 */
        if (numOfPage == 0) /* 若 numOfPage 等于 0 成立 */
        { /* 进入语句块 */
            if (numOfByte > count) /* 若 numOfByte 大于 count 成立 */
            { /* 进入语句块 */
                temp = numOfByte - count; /* temp 设为 numOfByte - count */
                if ((writeStatus = Cfg_BurnPage(writeAddr, pData, count)) != FLASH_COMPLETE) /* 若 (writeStatus = Cfg_BurnPage(writeAddr, pData, count)) 不等于 FLASH_COMPLETE 成立 */
                { /* 进入语句块 */
                    return writeStatus; /* 返回 writeStatus */
                } /* 语句块结束 */

                writeAddr +=  count; /* writeAddr + 设为 count */
                pData += count; /* pData + 设为 count */
                if ((writeStatus = Cfg_BurnPage(writeAddr, pData, temp)) != FLASH_COMPLETE) /* 若 (writeStatus = Cfg_BurnPage(writeAddr, pData, temp)) 不等于 FLASH_COMPLETE 成立 */
                { /* 进入语句块 */
                    return writeStatus; /* 返回 writeStatus */
                } /* 语句块结束 */
            } /* 语句块结束 */
            else /* 上述条件不成立时 */
            { /* 进入语句块 */
                if ((writeStatus = Cfg_BurnPage(writeAddr, pData, len)) != FLASH_COMPLETE) /* 若 (writeStatus = Cfg_BurnPage(writeAddr, pData, len)) 不等于 FLASH_COMPLETE 成立 */
                { /* 进入语句块 */
                    return writeStatus; /* 返回 writeStatus */
                } /* 语句块结束 */
            } /* 语句块结束 */
        } /* 语句块结束 */
        else /* 上述条件不成立时 */
        { /* 进入语句块 */
            len -= count; /* len - 设为 count */
            numOfPage = len / STORE_PAGE_BYTES; /* numOfPage 设为 len / 一页字节数 */
            numOfByte = len % STORE_PAGE_BYTES; /* numOfByte 设为 len % 一页字节数 */

            if ((writeStatus = Cfg_BurnPage(writeAddr, pData, count)) != FLASH_COMPLETE) /* 若 (writeStatus = Cfg_BurnPage(writeAddr, pData, count)) 不等于 FLASH_COMPLETE 成立 */
            { /* 进入语句块 */
                return writeStatus; /* 返回 writeStatus */
            } /* 语句块结束 */

            writeAddr +=  count; /* writeAddr + 设为 count */
            pData += count; /* pData + 设为 count */

            while (numOfPage--) /* 当 numOfPage-- 时重复 */
            { /* 进入语句块 */
                if ((writeStatus = Cfg_BurnPage(writeAddr, pData, STORE_PAGE_BYTES)) != FLASH_COMPLETE) /* 若 (writeStatus = Cfg_BurnPage(writeAddr, pData, 一页字节数)) 不等于 FLASH_COMPLETE 成立 */
                { /* 进入语句块 */
                    return writeStatus; /* 返回 writeStatus */
                } /* 语句块结束 */
                writeAddr +=  STORE_PAGE_BYTES; /* writeAddr + 执行 一页字节数 */
                pData += STORE_PAGE_BYTES; /* pData + 执行 一页字节数 */
            } /* 语句块结束 */

            if (numOfByte != 0) /* 若 numOfByte 不等于 0 成立 */
            { /* 进入语句块 */
                if ((writeStatus = Cfg_BurnPage(writeAddr, pData, numOfByte)) != FLASH_COMPLETE) /* 若 (writeStatus = Cfg_BurnPage(writeAddr, pData, numOfByte)) 不等于 FLASH_COMPLETE 成立 */
                { /* 进入语句块 */
                    return writeStatus; /* 返回 writeStatus */
                } /* 语句块结束 */
            } /* 语句块结束 */
        } /* 语句块结束 */
    } /* 语句块结束 */

    return FLASH_COMPLETE; /* 返回 FLASH_COMPLETE */
} /* 语句块结束 */

/* 从参数区逐字节读出。越界返回失败。 */
int Cfg_Read(uint32_t readAddr, uint8_t *pData, uint32_t len) /* 定义函数 Cfg_Read */
{ /* 进入语句块 */
    if ((readAddr < STORE_AREA_BASE) || ((readAddr + len) > STORE_AREA_END)) /* 若 (readAddr 小于 参数区起始地址) 或者 ((readAddr + len) 大于 参数区结束地址) 成立 */
        return -1; /* 返回 -1 */

    if (pData == NULL) /* 若 pData 等于 空指针 成立 */
        return -1; /* 返回 -1 */

    for (uint32_t i = 0; i < len; i++) /* 按括号中的初值、条件和步进循环 */
    { /* 进入语句块 */
        pData[i] = (*(__IO uint8_t *)readAddr); /* pData[i] 设为 (*(__IO uint8_t *)readAddr) */
        readAddr += 1; /* readAddr + 设为 1 */
    } /* 语句块结束 */

    return 0; /* 返回 0 */
} /* 语句块结束 */

Profile_t g_profile; /* 定义 整机参数 */
extern uint32_t g_pressReturnTick; /* 声明外部对象 压机回位倒计时 */
uint8_t g_profileMirror[PROFILE_BYTES] = {0}; /* 定义 参数读出镜像，初值为 {0} */
uint8_t g_profileImage[PROFILE_BYTES] = {0}; /* 定义 参数写入镜像，初值为 {0} */
/* 首字节为 1 则装入已存参数，否则写入出厂值。 */
void Cfg_BringUp(void) /* 定义函数 Cfg_BringUp */
{ /* 进入语句块 */
    uint8_t num = 0, i = 0; /* 定义 num，初值为 0, i = 0 */

    if(Cfg_Read(STORE_AREA_BASE, g_profileMirror, 1) == 0) /* 若 Cfg_Read(参数区起始地址, 参数读出镜像, 1) 等于 0 成立 */
        g_profile.profileValid = (int8_t)g_profileMirror[0]; /* 从参数字节装入 参数有效标志 */
    if(g_profile.profileValid == 1) { /* 若 参数有效标志 等于 1 成立 */
        Cfg_Read(STORE_AREA_BASE, g_profileMirror, PROFILE_BYTES); /* 从参数区读出数据 */
        g_profile.pressLimitPos = (int8_t)g_profileMirror[1]; /* 从参数字节装入 压机正向电流上限 */
        g_profile.pressLimitNeg = (int8_t)g_profileMirror[2]; /* 从参数字节装入 压机反向电流上限 */
        g_profile.pressRunSec = g_profileMirror[3]; /* 从参数字节装入 压机运行秒数 */
        g_profile.doorLimitPos = (int8_t)g_profileMirror[4]; /* 从参数字节装入 舱门正向电流上限 */
        g_profile.doorLimitNeg = (int8_t)g_profileMirror[5]; /* 从参数字节装入 舱门反向电流上限 */
        g_profile.doorRunSec = g_profileMirror[6]; /* 从参数字节装入 舱门运行秒数 */
        g_profile.doorHoldSec = g_profileMirror[7]; /* 从参数字节装入 舱门保持秒数 */
        g_profile.railHour = g_profileMirror[8]; /* 从参数字节装入 断电小时 */
        g_profile.railMinute = g_profileMirror[9]; /* 从参数字节装入 断电分钟 */
        g_profile.pressReturnSec = (int16_t)((g_profileMirror[10] << 8) | g_profileMirror[11]); /* 从参数字节装入 压机回位秒数 */
        g_profile.minGrams = (uint16_t)((g_profileMirror[12] << 8) | g_profileMirror[13]); /* 从参数字节装入 最小有效克数 */
        g_profile.tareCounts = (uint32_t)((g_profileMirror[14] << 24) | (g_profileMirror[15] << 16) | (g_profileMirror[16] << 8) | g_profileMirror[17]); /* 从参数字节装入 去皮码值 */
        g_profile.scaleZero = (int32_t)((g_profileMirror[18] << 24) | (g_profileMirror[19] << 16) | (g_profileMirror[20] << 8) | g_profileMirror[21]); /* 从参数字节装入 称重零点 */
        g_profile.scaleSpan = (float)((g_profileMirror[22] << 24) | (g_profileMirror[23] << 16) | (g_profileMirror[24] << 8) | g_profileMirror[25])*0.00000001; /* 从参数字节装入 称重比例 */
        g_profile.railEnable = g_profileMirror[26]; /* 从参数字节装入 定时断电开关 */
        g_profile.pressReturnEn = g_profileMirror[27]; /* 从参数字节装入 压机回位开关 */
        g_profile.fullDetectEn = g_profileMirror[28]; /* 从参数字节装入 满箱检测开关 */
        for(i = 0; i < SERIAL_BYTES+1; i++) { /* 按括号中的初值、条件和步进循环 */
            g_profile.serial[i] = g_profileMirror[29+i]; /* 从参数字节装入 设备序列号[i] */
        } /* 语句块结束 */

        g_pressReturnTick = g_profile.pressReturnSec*6000; /* 压机回位倒计时 设为 压机回位秒数*6000 */
    } /* 语句块结束 */
    else { /* 上述条件不成立时 */
        memset(g_profileImage, 0 ,sizeof(g_profileImage)); /* 把这段内存清成 0 */
        g_profileImage[num++] = 1; /* 参数写入镜像[num++] 设为 1 */
        g_profileImage[num++] = (uint8_t)DEF_PRESS_LIM_POS; /* 参数写入镜像[num++] 设为 (uint8_t)DEF_PRESS_LIM_POS */
        g_profileImage[num++] = (uint8_t)DEF_PRESS_LIM_NEG; /* 参数写入镜像[num++] 设为 (uint8_t)DEF_PRESS_LIM_NEG */
        g_profileImage[num++] = (uint8_t)DEF_PRESS_RUN; /* 参数写入镜像[num++] 设为 (uint8_t)DEF_PRESS_RUN */
        g_profileImage[num++] = (uint8_t)DEF_DOOR_LIM_POS; /* 参数写入镜像[num++] 设为 (uint8_t)DEF_DOOR_LIM_POS */
        g_profileImage[num++] = (uint8_t)DEF_DOOR_LIM_NEG; /* 参数写入镜像[num++] 设为 (uint8_t)DEF_DOOR_LIM_NEG */
        g_profileImage[num++] = (uint8_t)DEF_DOOR_RUN; /* 参数写入镜像[num++] 设为 (uint8_t)DEF_DOOR_RUN */
        g_profileImage[num++] = (uint8_t)DEF_DOOR_HOLD; /* 参数写入镜像[num++] 设为 (uint8_t)DEF_DOOR_HOLD */
        g_profileImage[num++] = (uint8_t)DEF_RAIL_HOUR; /* 参数写入镜像[num++] 设为 (uint8_t)DEF_RAIL_HOUR */
        g_profileImage[num++] = (uint8_t)DEF_RAIL_MINUTE; /* 参数写入镜像[num++] 设为 (uint8_t)DEF_RAIL_MINUTE */
        g_profileImage[num++] = (uint8_t)((DEF_PRESS_RETURN & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((DEF_PRESS_RETURN & 0xFF00) 右移 8) */
        g_profileImage[num++] = (uint8_t)(DEF_PRESS_RETURN & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(DEF_PRESS_RETURN & 0xFF) */
        g_profileImage[num++] = (uint8_t)((DEF_MIN_GRAMS & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((DEF_MIN_GRAMS & 0xFF00) 右移 8) */
        g_profileImage[num++] = (uint8_t)(DEF_MIN_GRAMS & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(DEF_MIN_GRAMS & 0xFF) */
        uint32_t temp = DEF_SCALE_SPAN*100000000; /* 定义 temp，初值为 DEF_SCALE_SPAN*100000000 */
        g_profileImage[num+8] = (uint8_t)((temp & 0xFF000000) >> 24); /* 参数写入镜像[num+8] 设为 (uint8_t)((temp & 0xFF000000) 右移 24) */
        g_profileImage[num+9] = (uint8_t)((temp & 0xFF0000) >> 16); /* 参数写入镜像[num+9] 设为 (uint8_t)((temp & 0xFF0000) 右移 16) */
        g_profileImage[num+10] = (uint8_t)((temp & 0xFF00) >> 8); /* 参数写入镜像[num+10] 设为 (uint8_t)((temp & 0xFF00) 右移 8) */
        g_profileImage[num+11] = (uint8_t)(temp & 0xFF); /* 参数写入镜像[num+11] 设为 (uint8_t)(temp & 0xFF) */
        g_profileImage[num+12] = (uint8_t)DEF_RAIL_ENABLE; /* 参数写入镜像[num+12] 设为 (uint8_t)DEF_RAIL_ENABLE */
        g_profileImage[num+13] = (uint8_t)DEF_PRESS_RETURN_EN; /* 参数写入镜像[num+13] 设为 (uint8_t)DEF_PRESS_RETURN_EN */
        Cfg_Burn(STORE_AREA_BASE, g_profileImage, PROFILE_BYTES); /* 把数据写入参数区 */

        g_profile.pressLimitPos = DEF_PRESS_LIM_POS; /* 压机正向电流上限 设为 DEF_PRESS_LIM_POS */
        g_profile.pressLimitNeg = DEF_PRESS_LIM_NEG; /* 压机反向电流上限 设为 DEF_PRESS_LIM_NEG */
        g_profile.pressRunSec = DEF_PRESS_RUN; /* 压机运行秒数 设为 DEF_PRESS_RUN */
        g_profile.doorLimitPos = DEF_DOOR_LIM_POS; /* 舱门正向电流上限 设为 DEF_DOOR_LIM_POS */
        g_profile.doorLimitNeg = DEF_DOOR_LIM_NEG; /* 舱门反向电流上限 设为 DEF_DOOR_LIM_NEG */
        g_profile.doorRunSec = DEF_DOOR_RUN; /* 舱门运行秒数 设为 DEF_DOOR_RUN */
        g_profile.doorHoldSec = DEF_DOOR_HOLD; /* 舱门保持秒数 设为 DEF_DOOR_HOLD */
        g_profile.railHour = DEF_RAIL_HOUR; /* 断电小时 设为 DEF_RAIL_HOUR */
        g_profile.railMinute = DEF_RAIL_MINUTE; /* 断电分钟 设为 DEF_RAIL_MINUTE */
        g_profile.pressReturnSec = DEF_PRESS_RETURN; /* 压机回位秒数 设为 DEF_PRESS_RETURN */
        g_profile.minGrams = DEF_MIN_GRAMS; /* 最小有效克数 设为 DEF_MIN_GRAMS */
        g_profile.scaleSpan = DEF_SCALE_SPAN; /* 称重比例 设为 DEF_SCALE_SPAN */
        g_profile.railEnable = DEF_RAIL_ENABLE; /* 定时断电开关 设为 DEF_RAIL_ENABLE */
        g_profile.pressReturnEn = DEF_PRESS_RETURN_EN; /* 压机回位开关 设为 DEF_PRESS_RETURN_EN */
        g_profile.fullDetectEn = DEF_FULL_ENABLE; /* 满箱检测开关 设为 DEF_FULL_ENABLE */

        g_pressReturnTick = g_profile.pressReturnSec*6000; /* 压机回位倒计时 设为 压机回位秒数*6000 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 把当前参数打包写回 Flash。 */
void Cfg_Commit(void) /* 定义函数 Cfg_Commit */
{ /* 进入语句块 */
    uint8_t num = 0, i = 0; /* 定义 num，初值为 0, i = 0 */

    memset(g_profileImage, 0 ,sizeof(g_profileImage)); /* 把这段内存清成 0 */

    g_profileImage[num++] = 1; /* 参数写入镜像[num++] 设为 1 */
    g_profileImage[num++] = (uint8_t)g_profile.pressLimitPos; /* 参数写入镜像[num++] 设为 (uint8_t)压机正向电流上限 */
    g_profileImage[num++] = (uint8_t)g_profile.pressLimitNeg; /* 参数写入镜像[num++] 设为 (uint8_t)压机反向电流上限 */
    g_profileImage[num++] = (uint8_t)g_profile.pressRunSec; /* 参数写入镜像[num++] 设为 (uint8_t)压机运行秒数 */
    g_profileImage[num++] = (uint8_t)g_profile.doorLimitPos; /* 参数写入镜像[num++] 设为 (uint8_t)舱门正向电流上限 */
    g_profileImage[num++] = (uint8_t)g_profile.doorLimitNeg; /* 参数写入镜像[num++] 设为 (uint8_t)舱门反向电流上限 */
    g_profileImage[num++] = (uint8_t)g_profile.doorRunSec; /* 参数写入镜像[num++] 设为 (uint8_t)舱门运行秒数 */
    g_profileImage[num++] = (uint8_t)g_profile.doorHoldSec; /* 参数写入镜像[num++] 设为 (uint8_t)舱门保持秒数 */
    g_profileImage[num++] = (uint8_t)g_profile.railHour; /* 参数写入镜像[num++] 设为 (uint8_t)断电小时 */
    g_profileImage[num++] = (uint8_t)g_profile.railMinute; /* 参数写入镜像[num++] 设为 (uint8_t)断电分钟 */
    g_profileImage[num++] = (uint8_t)((g_profile.pressReturnSec & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((压机回位秒数 & 0xFF00) 右移 8) */
    g_profileImage[num++] = (uint8_t)(g_profile.pressReturnSec & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(压机回位秒数 & 0xFF) */
    g_profileImage[num++] = (uint8_t)((g_profile.minGrams & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((最小有效克数 & 0xFF00) 右移 8) */
    g_profileImage[num++] = (uint8_t)(g_profile.minGrams & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(最小有效克数 & 0xFF) */
    g_profileImage[num++] = (uint8_t)((g_profile.tareCounts & 0xFF000000) >> 24); /* 参数写入镜像[num++] 设为 (uint8_t)((去皮码值 & 0xFF000000) 右移 24) */
    g_profileImage[num++] = (uint8_t)((g_profile.tareCounts & 0xFF0000) >> 16); /* 参数写入镜像[num++] 设为 (uint8_t)((去皮码值 & 0xFF0000) 右移 16) */
    g_profileImage[num++] = (uint8_t)((g_profile.tareCounts & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((去皮码值 & 0xFF00) 右移 8) */
    g_profileImage[num++] = (uint8_t)(g_profile.tareCounts & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(去皮码值 & 0xFF) */
    g_profileImage[num++] = (uint8_t)((g_profile.scaleZero & 0xFF000000) >> 24); /* 参数写入镜像[num++] 设为 (uint8_t)((称重零点 & 0xFF000000) 右移 24) */
    g_profileImage[num++] = (uint8_t)((g_profile.scaleZero & 0xFF0000) >> 16); /* 参数写入镜像[num++] 设为 (uint8_t)((称重零点 & 0xFF0000) 右移 16) */
    g_profileImage[num++] = (uint8_t)((g_profile.scaleZero & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((称重零点 & 0xFF00) 右移 8) */
    g_profileImage[num++] = (uint8_t)(g_profile.scaleZero & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(称重零点 & 0xFF) */
    uint32_t temp = (uint32_t)(g_profile.scaleSpan * 100000000); /* 定义 temp，初值为 (uint32_t)(称重比例 * 100000000) */
    g_profileImage[num++] = (uint8_t)((temp & 0xFF000000) >> 24); /* 参数写入镜像[num++] 设为 (uint8_t)((temp & 0xFF000000) 右移 24) */
    g_profileImage[num++] = (uint8_t)((temp & 0xFF0000) >> 16); /* 参数写入镜像[num++] 设为 (uint8_t)((temp & 0xFF0000) 右移 16) */
    g_profileImage[num++] = (uint8_t)((temp & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((temp & 0xFF00) 右移 8) */
    g_profileImage[num++] = (uint8_t)(temp & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(temp & 0xFF) */
    g_profileImage[num++] = (uint8_t)g_profile.railEnable; /* 参数写入镜像[num++] 设为 (uint8_t)定时断电开关 */
    g_profileImage[num++] = (uint8_t)g_profile.pressReturnEn; /* 参数写入镜像[num++] 设为 (uint8_t)压机回位开关 */
    g_profileImage[num++] = (uint8_t)g_profile.fullDetectEn; /* 参数写入镜像[num++] 设为 (uint8_t)满箱检测开关 */
    for(i = 0; i < SERIAL_BYTES+1; i++) { /* 按括号中的初值、条件和步进循环 */
        g_profileImage[num+i] = g_profile.serial[i]; /* 参数写入镜像[num+i] 设为 设备序列号[i] */
    } /* 语句块结束 */
    Cfg_Burn(STORE_AREA_BASE, g_profileImage, PROFILE_BYTES); /* 把数据写入参数区 */
    Cfg_Trace(); /* 打印当前参数 */
} /* 语句块结束 */

/* 恢复出厂参数并写回 Flash。序列号也回到默认值。 */
void Cfg_Factory(void) /* 定义函数 Cfg_Factory */
{ /* 进入语句块 */
    uint8_t num = 0; /* 定义 num，初值为 0, i = 0 */

    g_profile.pressLimitPos = DEF_PRESS_LIM_POS; /* 压机正向电流上限 设为 DEF_PRESS_LIM_POS */
    g_profile.pressLimitNeg = DEF_PRESS_LIM_NEG; /* 压机反向电流上限 设为 DEF_PRESS_LIM_NEG */
    g_profile.pressRunSec = DEF_PRESS_RUN; /* 压机运行秒数 设为 DEF_PRESS_RUN */
    g_profile.doorLimitPos = DEF_DOOR_LIM_POS; /* 舱门正向电流上限 设为 DEF_DOOR_LIM_POS */
    g_profile.doorLimitNeg = DEF_DOOR_LIM_NEG; /* 舱门反向电流上限 设为 DEF_DOOR_LIM_NEG */
    g_profile.doorRunSec = DEF_DOOR_RUN; /* 舱门运行秒数 设为 DEF_DOOR_RUN */
    g_profile.doorHoldSec = DEF_DOOR_HOLD; /* 舱门保持秒数 设为 DEF_DOOR_HOLD */
    g_profile.railHour = DEF_RAIL_HOUR; /* 断电小时 设为 DEF_RAIL_HOUR */
    g_profile.railMinute = DEF_RAIL_MINUTE; /* 断电分钟 设为 DEF_RAIL_MINUTE */
    g_profile.pressReturnSec = DEF_PRESS_RETURN; /* 压机回位秒数 设为 DEF_PRESS_RETURN */
    g_profile.minGrams = DEF_MIN_GRAMS; /* 最小有效克数 设为 DEF_MIN_GRAMS */
    g_profile.tareCounts = 0; /* 去皮码值 设为 0 */
    g_profile.scaleZero = 0; /* 称重零点 设为 0 */
    g_profile.scaleSpan = DEF_SCALE_SPAN; /* 称重比例 设为 DEF_SCALE_SPAN */
    g_profile.railEnable = DEF_RAIL_ENABLE; /* 定时断电开关 设为 DEF_RAIL_ENABLE */
    g_profile.pressReturnEn = DEF_PRESS_RETURN_EN; /* 压机回位开关 设为 DEF_PRESS_RETURN_EN */
    g_profile.fullDetectEn = DEF_FULL_ENABLE; /* 满箱检测开关 设为 DEF_FULL_ENABLE */

    memset(g_profileImage, 0 ,sizeof(g_profileImage)); /* 把这段内存清成 0 */

    g_profileImage[num++] = 1; /* 参数写入镜像[num++] 设为 1 */
    g_profileImage[num++] = (uint8_t)g_profile.pressLimitPos; /* 参数写入镜像[num++] 设为 (uint8_t)压机正向电流上限 */
    g_profileImage[num++] = (uint8_t)g_profile.pressLimitNeg; /* 参数写入镜像[num++] 设为 (uint8_t)压机反向电流上限 */
    g_profileImage[num++] = (uint8_t)g_profile.pressRunSec; /* 参数写入镜像[num++] 设为 (uint8_t)压机运行秒数 */
    g_profileImage[num++] = (uint8_t)g_profile.doorLimitPos; /* 参数写入镜像[num++] 设为 (uint8_t)舱门正向电流上限 */
    g_profileImage[num++] = (uint8_t)g_profile.doorLimitNeg; /* 参数写入镜像[num++] 设为 (uint8_t)舱门反向电流上限 */
    g_profileImage[num++] = (uint8_t)g_profile.doorRunSec; /* 参数写入镜像[num++] 设为 (uint8_t)舱门运行秒数 */
    g_profileImage[num++] = (uint8_t)g_profile.doorHoldSec; /* 参数写入镜像[num++] 设为 (uint8_t)舱门保持秒数 */
    g_profileImage[num++] = (uint8_t)g_profile.railHour; /* 参数写入镜像[num++] 设为 (uint8_t)断电小时 */
    g_profileImage[num++] = (uint8_t)g_profile.railMinute; /* 参数写入镜像[num++] 设为 (uint8_t)断电分钟 */
    g_profileImage[num++] = (uint8_t)((g_profile.pressReturnSec & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((压机回位秒数 & 0xFF00) 右移 8) */
    g_profileImage[num++] = (uint8_t)(g_profile.pressReturnSec & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(压机回位秒数 & 0xFF) */
    g_profileImage[num++] = (uint8_t)((g_profile.minGrams & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((最小有效克数 & 0xFF00) 右移 8) */
    g_profileImage[num++] = (uint8_t)(g_profile.minGrams & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(最小有效克数 & 0xFF) */
    g_profileImage[num++] = (uint8_t)((g_profile.tareCounts & 0xFF000000) >> 24); /* 参数写入镜像[num++] 设为 (uint8_t)((去皮码值 & 0xFF000000) 右移 24) */
    g_profileImage[num++] = (uint8_t)((g_profile.tareCounts & 0xFF0000) >> 16); /* 参数写入镜像[num++] 设为 (uint8_t)((去皮码值 & 0xFF0000) 右移 16) */
    g_profileImage[num++] = (uint8_t)((g_profile.tareCounts & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((去皮码值 & 0xFF00) 右移 8) */
    g_profileImage[num++] = (uint8_t)(g_profile.tareCounts & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(去皮码值 & 0xFF) */
    g_profileImage[num++] = (uint8_t)((g_profile.scaleZero & 0xFF000000) >> 24); /* 参数写入镜像[num++] 设为 (uint8_t)((称重零点 & 0xFF000000) 右移 24) */
    g_profileImage[num++] = (uint8_t)((g_profile.scaleZero & 0xFF0000) >> 16); /* 参数写入镜像[num++] 设为 (uint8_t)((称重零点 & 0xFF0000) 右移 16) */
    g_profileImage[num++] = (uint8_t)((g_profile.scaleZero & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((称重零点 & 0xFF00) 右移 8) */
    g_profileImage[num++] = (uint8_t)(g_profile.scaleZero & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(称重零点 & 0xFF) */
    uint32_t temp = (uint32_t)(g_profile.scaleSpan * 100000000); /* 定义 temp，初值为 (uint32_t)(称重比例 * 100000000) */
    g_profileImage[num++] = (uint8_t)((temp & 0xFF000000) >> 24); /* 参数写入镜像[num++] 设为 (uint8_t)((temp & 0xFF000000) 右移 24) */
    g_profileImage[num++] = (uint8_t)((temp & 0xFF0000) >> 16); /* 参数写入镜像[num++] 设为 (uint8_t)((temp & 0xFF0000) 右移 16) */
    g_profileImage[num++] = (uint8_t)((temp & 0xFF00) >> 8); /* 参数写入镜像[num++] 设为 (uint8_t)((temp & 0xFF00) 右移 8) */
    g_profileImage[num++] = (uint8_t)(temp & 0xFF); /* 参数写入镜像[num++] 设为 (uint8_t)(temp & 0xFF) */
    g_profileImage[num++] = (uint8_t)g_profile.railEnable; /* 参数写入镜像[num++] 设为 (uint8_t)定时断电开关 */
    g_profileImage[num++] = (uint8_t)g_profile.pressReturnEn; /* 参数写入镜像[num++] 设为 (uint8_t)压机回位开关 */
    g_profileImage[num++] = (uint8_t)g_profile.fullDetectEn; /* 参数写入镜像[num++] 设为 (uint8_t)满箱检测开关 */
    Cfg_Burn(STORE_AREA_BASE, g_profileImage, PROFILE_BYTES); /* 把数据写入参数区 */
    Cfg_Trace(); /* 打印当前参数 */
} /* 语句块结束 */

/* 从串口 1 打印当前参数。 */
void Cfg_Trace(void) /* 定义函数 Cfg_Trace */
{ /* 进入语句块 */
    printf("Param Device SN is %s\r\n",g_profile.serial); /* 从调试串口打印 */
    printf("Param pressLimitPos is %d\r\n",g_profile.pressLimitPos); /* 从调试串口打印 */
    printf("Param pressLimitNeg is %d\r\n",g_profile.pressLimitNeg); /* 从调试串口打印 */
    printf("Param pressRunSec is %d\r\n",g_profile.pressRunSec); /* 从调试串口打印 */
    printf("Param doorLimitPos is %d\r\n",g_profile.doorLimitPos); /* 从调试串口打印 */
    printf("Param doorLimitNeg is %d\r\n",g_profile.doorLimitNeg); /* 从调试串口打印 */
    printf("Param doorRunSec is %d\r\n",g_profile.doorRunSec); /* 从调试串口打印 */
    printf("Param doorHoldSec is %d\r\n",g_profile.doorHoldSec); /* 从调试串口打印 */
    printf("Param railHour is %d\r\n",g_profile.railHour); /* 从调试串口打印 */
    printf("Param railMinute is %d\r\n",g_profile.railMinute); /* 从调试串口打印 */
    printf("Param pressReturnSec is %d\r\n",g_profile.pressReturnSec); /* 从调试串口打印 */
    printf("Param minGrams is %d\r\n",g_profile.minGrams); /* 从调试串口打印 */
    printf("Param tareCounts is %d\r\n",g_profile.tareCounts); /* 从调试串口打印 */
    printf("Param scaleZero is %d\r\n",g_profile.scaleZero); /* 从调试串口打印 */
    printf("Param scaleSpan is %d\r\n",(uint32_t)(g_profile.scaleSpan*100000000)); /* 从调试串口打印 */
    printf("Param railEnable is %d\r\n",g_profile.railEnable); /* 从调试串口打印 */
    printf("Param pressReturnEn is %d\r\n",g_profile.pressReturnEn); /* 从调试串口打印 */
    printf("Param fullDetectEn is %d\r\n",g_profile.fullDetectEn); /* 从调试串口打印 */

    LinkBDir_Tx; /* 执行 串口2切到发送 */
    char buf[128]; /* 定义 buf */
    sprintf(buf, "Param Device SN is %s\r\n", g_profile.serial); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param pressLimitPos is %d\r\n", g_profile.pressLimitPos); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param pressLimitNeg is %d\r\n", g_profile.pressLimitNeg); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param pressRunSec is %d\r\n", g_profile.pressRunSec); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param doorLimitPos is %d\r\n", g_profile.doorLimitPos); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param doorLimitNeg is %d\r\n", g_profile.doorLimitNeg); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param doorRunSec is %d\r\n", g_profile.doorRunSec); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param doorHoldSec is %d\r\n", g_profile.doorHoldSec); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param railHour is %d\r\n", g_profile.railHour); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param railMinute is %d\r\n", g_profile.railMinute); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param pressReturnSec is %d\r\n", g_profile.pressReturnSec); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param minGrams is %d\r\n", g_profile.minGrams); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param tareCounts is %d\r\n", g_profile.tareCounts); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param scaleZero is %d\r\n", g_profile.scaleZero); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param scaleSpan is %d\r\n", (uint32_t)(g_profile.scaleSpan * 100000000)); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param railEnable is %d\r\n", g_profile.railEnable); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param pressReturnEn is %d\r\n", g_profile.pressReturnEn); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    sprintf(buf, "Param fullDetectEn is %d\r\n", g_profile.fullDetectEn); /* 调用 sprintf */
    Com2_PushBare(buf, strlen(buf)); /* 从串口2发出一帧，不切换方向 */
    LinkBDir_Rx; /* 执行 串口2切到接收 */
} /* 语句块结束 */
