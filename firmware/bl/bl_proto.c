/*
 * 协议层实现。
 *
 * 帧格式（小端）：
 *   AA 55 | CMD | SEQ | LEN_L LEN_H | PAYLOAD[LEN] | CRC_L CRC_H
 * CRC16 用 CCITT-FALSE：多项式 0x1021，初值 0xFFFF，覆盖 CMD 到负载末尾。
 */
#include "bl_proto.h"
#include "bl_cfg.h"
#include "bl_hw.h"
#include "bl_flash.h"

/* 升级会话状态。DATA 帧自带偏移，所以主机重发哪一块都能接住。 */
typedef struct
{
    uint8_t active;      /* 是否已经收到 BEGIN */
    uint32_t size;       /* 本包总长度 */
    uint32_t crc32;      /* 主机声明的整包 CRC32 */
    uint32_t version;    /* 主机声明的版本号 */
    uint32_t erasedUpto; /* 已经擦到哪个地址，按需向后擦 */
    uint32_t lastOffset; /* 上一次写成功的数据块偏移 */
    uint32_t lastLen;    /* 上一次写成功的数据块长度 */
} Bl_Session_t;

static Bl_Session_t g_session;
static uint8_t g_txFrame[BL_FRAME_MAX + 8];
static uint8_t g_rxBody[BL_FRAME_MAX + 4]; /* CMD SEQ LEN_L LEN_H + 负载，算 CRC 用 */

static uint16_t Crc16(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    uint16_t i;
    uint8_t bit;

    for (i = 0; i < len; i++)
    {
        crc ^= (uint16_t)data[i] << 8;
        for (bit = 0; bit < 8; bit++)
        {
            if (crc & 0x8000)
                crc = (uint16_t)((crc << 1) ^ 0x1021);
            else
                crc = (uint16_t)(crc << 1);
        }
    }

    return crc;
}

static uint32_t Le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void Put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/* 两路串口一起轮询，谁先来用谁，所以手机接 USART1 还是 USART2 都能升级。 */
static uint8_t RxAny(uint8_t *port, uint8_t *byte, uint32_t timeoutMs)
{
    uint32_t start = Bl_Ms();

    for (;;)
    {
        Bl_WdgFeed(); /* 等帧的时间可能很长，这里顺手喂狗 */
        if (Bl_PortRecv(1, byte, 0))
        {
            *port = 1;
            return 1;
        }
        if (Bl_PortRecv(2, byte, 0))
        {
            *port = 2;
            return 1;
        }
        if ((Bl_Ms() - start) >= timeoutMs)
            return 0;
    }
}

static void FrameSend(uint8_t port, uint8_t cmd, uint8_t seq, const uint8_t *payload, uint16_t len)
{
    uint16_t crc;
    uint16_t i;

    g_txFrame[0] = BL_HEAD0;
    g_txFrame[1] = BL_HEAD1;
    g_txFrame[2] = cmd;
    g_txFrame[3] = seq;
    g_txFrame[4] = (uint8_t)len;
    g_txFrame[5] = (uint8_t)(len >> 8);

    for (i = 0; i < len; i++)
        g_txFrame[6 + i] = payload[i];

    crc = Crc16(&g_txFrame[2], (uint16_t)(4 + len));
    g_txFrame[6 + len] = (uint8_t)crc;
    g_txFrame[7 + len] = (uint8_t)(crc >> 8);

    Bl_PortSend(port, g_txFrame, (uint16_t)(len + 8));
}

/*
 * 收一帧。返回 1 收到有效帧，0 超时，2 收到帧但校验不过（丢弃后继续等）。
 */
static uint8_t FrameRecv(uint8_t *port, uint8_t *cmd, uint8_t *seq, uint8_t *payload, uint16_t *len)
{
    uint8_t byte;
    uint8_t prev = 0;
    uint8_t p = 0;
    uint16_t i;
    uint16_t crcRx;
    uint16_t crcCalc;

    /* 找 AA 55 帧头 */
    for (;;)
    {
        if (!RxAny(&p, &byte, BL_RX_BYTE_MS))
            return 0;

        if ((prev == BL_HEAD0) && (byte == BL_HEAD1))
            break;

        prev = byte;
    }

    if (!RxAny(&p, cmd, BL_RX_BYTE_MS))
        return 0;
    if (!RxAny(&p, seq, BL_RX_BYTE_MS))
        return 0;
    if (!RxAny(&p, &byte, BL_RX_BYTE_MS))
        return 0;
    *len = byte;
    if (!RxAny(&p, &byte, BL_RX_BYTE_MS))
        return 0;
    *len |= (uint16_t)byte << 8;

    if (*len > BL_FRAME_MAX)
        return 2; /* 长度离谱，丢掉重新找帧头 */

    for (i = 0; i < *len; i++)
    {
        if (!RxAny(&p, &payload[i], BL_RX_BYTE_MS))
            return 0;
    }

    if (!RxAny(&p, &byte, BL_RX_BYTE_MS))
        return 0;
    crcRx = byte;
    if (!RxAny(&p, &byte, BL_RX_BYTE_MS))
        return 0;
    crcRx |= (uint16_t)byte << 8;

    /* 校验覆盖 CMD、SEQ、LEN 和负载，拼成一段连续内存一次算完 */
    g_rxBody[0] = *cmd;
    g_rxBody[1] = *seq;
    g_rxBody[2] = (uint8_t)*len;
    g_rxBody[3] = (uint8_t)(*len >> 8);
    for (i = 0; i < *len; i++)
        g_rxBody[4 + i] = payload[i];

    crcCalc = Crc16(g_rxBody, (uint16_t)(4 + *len));

    if (crcCalc != crcRx)
        return 2;

    *port = p;
    return 1;
}

/* 按需往后擦页，一次只擦 1KB，避免长时间阻塞导致主机超时。 */
static uint8_t EnsureErased(uint32_t endAddr)
{
    uint32_t page = g_session.erasedUpto;

    while (page < endAddr)
    {
        if (!Bl_ErasePage(page))
            return 0;
        page += FLASH_PAGE_BYTES;
    }

    g_session.erasedUpto = page;
    return 1;
}

static void Reply(uint8_t port, uint8_t cmd, uint8_t seq, const uint8_t *payload, uint16_t len)
{
    FrameSend(port, (uint8_t)(cmd | 0x80), seq, payload, len);
}

/* 处理一条命令。返回 1 表示要跳转（调用方随后跳）。 */
static uint8_t Dispatch(uint8_t port, uint8_t cmd, uint8_t seq, const uint8_t *payload, uint16_t len)
{
    uint8_t out[8];
    uint32_t offset;
    uint32_t dlen;
    uint32_t size;
    uint32_t crc;

    switch (cmd)
    {
    case BL_CMD_PING:
        out[0] = BL_ST_OK;
        out[1] = (uint8_t)(BL_VERSION & 0xFF);
        out[2] = (uint8_t)(BL_VERSION >> 8);
        out[3] = (uint8_t)(BL_DATA_MAX & 0xFF);
        out[4] = (uint8_t)(BL_DATA_MAX >> 8);
        Reply(port, cmd, seq, out, 5);
        return 0;

    case BL_CMD_BEGIN:
        if (len < 12)
        {
            out[0] = BL_ST_PARAM;
            Reply(port, cmd, seq, out, 1);
            return 0;
        }

        size = Le32(&payload[0]);
        crc = Le32(&payload[4]);

        if ((size == 0) || (size > APP_MAX))
        {
            out[0] = BL_ST_PARAM;
            Reply(port, cmd, seq, out, 1);
            return 0;
        }

        g_session.active = 0;
        for (offset = 0; offset < sizeof(g_session); offset++)
            ((uint8_t *)&g_session)[offset] = 0;

        Bl_MetaErase(); /* 先作废旧镜像，断电也不会跳到半截固件 */

        g_session.active = 1;
        g_session.size = size;
        g_session.crc32 = crc;
        g_session.version = Le32(&payload[8]);
        g_session.erasedUpto = APP_BASE;
        g_session.lastOffset = 0xFFFFFFFF;
        g_session.lastLen = 0;

        out[0] = BL_ST_OK;
        Reply(port, cmd, seq, out, 1);
        return 0;

    case BL_CMD_DATA:
        if (len < 5)
        {
            out[0] = BL_ST_PARAM;
            Reply(port, cmd, seq, out, 1);
            return 0;
        }

        offset = Le32(&payload[0]);
        dlen = (uint32_t)len - 4;

        if (!g_session.active)
        {
            out[0] = BL_ST_NOSTART;
            Reply(port, cmd, seq, out, 1);
            return 0;
        }

        if ((offset % 4) || (dlen % 4) || ((offset + dlen) > g_session.size))
        {
            out[0] = BL_ST_OFFSET;
            Put32(&out[1], offset);
            Reply(port, cmd, seq, out, 5);
            return 0;
        }

        /* 同一块重发：已经写过了，直接回 ACK，不再写第二次（重复写会报 PGERR） */
        if ((offset == g_session.lastOffset) && (dlen == g_session.lastLen))
        {
            out[0] = BL_ST_OK;
            Put32(&out[1], offset + dlen);
            Reply(port, cmd, seq, out, 5);
            return 0;
        }

        if ((offset < g_session.lastOffset) && (g_session.lastOffset != 0xFFFFFFFF))
        {
            out[0] = BL_ST_OFFSET;
            Put32(&out[1], g_session.lastOffset + g_session.lastLen);
            Reply(port, cmd, seq, out, 5);
            return 0;
        }

        if (!EnsureErased(APP_BASE + offset + dlen) ||
            !Bl_Program(APP_BASE + offset, &payload[4], dlen))
        {
            out[0] = BL_ST_FLASH;
            Put32(&out[1], offset);
            Reply(port, cmd, seq, out, 5);
            return 0;
        }

        g_session.lastOffset = offset;
        g_session.lastLen = dlen;

        out[0] = BL_ST_OK;
        Put32(&out[1], offset + dlen);
        Reply(port, cmd, seq, out, 5);
        return 0;

    case BL_CMD_END:
        if (len < 8)
        {
            out[0] = BL_ST_PARAM;
            Reply(port, cmd, seq, out, 1);
            return 0;
        }

        if (!g_session.active)
        {
            out[0] = BL_ST_NOSTART;
            Reply(port, cmd, seq, out, 1);
            return 0;
        }

        size = Le32(&payload[0]);
        crc = Le32(&payload[4]);

        if ((size != g_session.size) || (crc != g_session.crc32))
        {
            out[0] = BL_ST_PARAM;
            Reply(port, cmd, seq, out, 1);
            return 0;
        }

        if (Bl_Crc32((const uint8_t *)APP_BASE, size) != crc)
        {
            out[0] = BL_ST_CRC;
            Reply(port, cmd, seq, out, 1);
            return 0;
        }

        if (!Bl_MetaWrite(g_session.version, size, crc))
        {
            out[0] = BL_ST_FLASH;
            Reply(port, cmd, seq, out, 1);
            return 0;
        }

        g_session.active = 0;
        Bl_FlagWrite(0);

        out[0] = BL_ST_OK;
        Reply(port, cmd, seq, out, 1);
        Bl_DelayMs(200); /* 等应答发完再跳，否则最后一个字节会被复位打断 */
        return 1;

    case BL_CMD_JUMP:
        out[0] = BL_ST_OK;
        Reply(port, cmd, seq, out, 1);
        Bl_DelayMs(200);
        return 1;

    default:
        out[0] = BL_ST_UNKNOWN;
        Reply(port, cmd, seq, out, 1);
        return 0;
    }
}

uint8_t Bl_Session(uint32_t firstWaitMs, uint32_t idleMs)
{
    uint8_t payload[BL_FRAME_MAX];
    uint8_t port = 1;
    uint8_t cmd = 0;
    uint8_t seq = 0;
    uint16_t len = 0;
    uint8_t have = 0;
    uint8_t result;
    uint32_t last = Bl_Ms();

    for (;;)
    {
        result = FrameRecv(&port, &cmd, &seq, payload, &len);

        if (result == 1)
        {
            have = 1;
            last = Bl_Ms();

            if (Dispatch(port, cmd, seq, payload, len))
                return 1; /* 上层负责跳转 */
            continue;
        }

        if (result == 2)
            continue; /* 帧坏了，继续等下一帧 */

        /* 超时判断：没收到过帧看 firstWaitMs，收到过看 idleMs；0 表示无限等 */
        if (!have)
        {
            if ((firstWaitMs != 0) && ((Bl_Ms() - last) >= firstWaitMs))
                return 0;
        }
        else
        {
            if ((idleMs != 0) && ((Bl_Ms() - last) >= idleMs))
                return 1;
        }
    }
}
