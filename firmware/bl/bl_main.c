/*
 * Bootloader 入口。
 *
 * 上电顺序：
 *   1. 初始化时钟和两路串口（不开独立看门狗，原因见 bl_hw.c 的跳转说明）；
 *   2. 校验应用区镜像，校验不过就一直停在升级模式等主机；
 *   3. 应用请求过升级（BKP->DR2 有标志）就长等，否则只监听 500ms；
 *   4. 没有升级动作就跳回应用。
 */
#include "bl_cfg.h"
#include "bl_hw.h"
#include "bl_flash.h"
#include "bl_proto.h"

int main(void)
{
    uint16_t flag;

    Bl_HwInit();

    flag = Bl_FlagRead();
    if (flag != BL_FLAG_MAGIC)
        flag = 0;

    /* 没有可用镜像：不跳了，一直等手机下发，灯都不亮也无所谓，至少能救回来 */
    if (!Bl_ImageValid())
    {
        for (;;)
            Bl_Session(0, 0);
    }

    if (flag)
    {
        /* 应用主动请求过升级：等主机连上来，最多 3 分钟，超时回应用 */
        Bl_Session(0, BL_OTA_IDLE_MS);
        Bl_FlagWrite(0);
    }
    else
    {
        /* 正常上电：只留 500ms 窗口给现场手机抢刷，然后立刻进应用 */
        Bl_Session(BL_LISTEN_MS, BL_SESSION_IDLE_MS);
    }

    for (;;)
    {
        Bl_JumpToApp(); /* 成功不返回 */

        /* 跳不过去说明镜像虽然校验过但向量表不对，退回升级模式保命 */
        Bl_Session(0, 0);
    }
}
