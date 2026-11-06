/*
 * 输出驱动。上电先关掉 JTAG、保留 SWD，继电器默认断开。
 */
#include "coil_drv.h" /* 包含 coil_drv.h */

uint8_t g_doorLatchedDir = 0; /* 定义 舱门已锁存方向，初值为 0 */
uint8_t g_pressDirection = 0; /* 定义 压机当前方向，初值为 0 */
uint8_t g_doorDirection = 0; /* 定义 舱门当前方向，初值为 0 */

/* 初始化全部输出。关闭 JTAG、保留 SWD，默认处于安全状态。 */
void Drv_Pins(void) /* 定义函数 Drv_Pins */
{ /* 进入语句块 */
    GPIO_InitTypeDef GPIO_InitStructure; /* 定义 GPIO_InitStructure */

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOC, ENABLE); /* 打开或关闭APB2外设时钟 */


    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE); /* 重映射调试口或外设引脚 */

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; /* GPIO_InitStructure.GPIO_Mode 执行 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; /* GPIO_InitStructure.GPIO_Speed 执行 2MHz */

    GPIO_InitStructure.GPIO_Pin = BEAT_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 运行灯引脚PB13 */
    GPIO_Init(BEAT_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = FAULT_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 故障灯引脚PB4 */
    GPIO_Init(FAULT_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = RAIL_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 12V控制引脚PB1 */
    GPIO_Init(RAIL_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = MAINS_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 市电控制引脚PB2 */
    GPIO_Init(MAINS_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = PRESS_A_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 压机A引脚PB6 */
    GPIO_Init(PRESS_A_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = PRESS_B_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 压机B引脚PB5 */
    GPIO_Init(PRESS_B_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = DOOR_RLY_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 门继电器引脚PB10 */
    GPIO_Init(DOOR_RLY_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = DOOR_PWR_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 门电源引脚PB11 */
    GPIO_Init(DOOR_PWR_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = LOCK_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 电锁引脚PC13 */
    GPIO_Init(LOCK_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = LAMP_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 照明引脚PB14 */
    GPIO_Init(LAMP_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = SPARE1_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 备用输出1引脚PA8 */
    GPIO_Init(SPARE1_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = SPARE2_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 备用输出2引脚PB15 */
    GPIO_Init(SPARE2_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */

    BeatLed_Dark; /* 执行 运行灯熄灭 */
    FaultLed_Dark; /* 执行 故障灯熄灭 */
    Rail_Feed; /* 执行 送上12V */
    Mains_Cut; /* 执行 切断市电 */
    PressA_Open; /* 执行 压机A继电器断开 */
    PressB_Open; /* 执行 压机B继电器断开 */
    DoorRly_Open; /* 执行 门继电器断开 */
    DoorPwr_Open; /* 执行 门电源关闭 */
    Lock_Open; /* 执行 电锁松开 */
    Lamp_Open; /* 执行 灯关闭 */
    Spare1_Open; /* 执行 备用1关闭 */
    Spare2_Open; /* 执行 备用2关闭 */
} /* 语句块结束 */

uint8_t g_pressAtHome = 0; /* 定义 压机停在终点，初值为 0 */
uint32_t g_pressReturnTick = 0; /* 定义 压机回位倒计时，初值为 0 */
extern uint8_t g_fullDetectArm; /* 声明外部对象 满箱检测允许 */
/* 驱动压机：停、前进、后退。前进时重新装载自动回位时间。 */
void Drv_Press(DriveDir_t ctrl_state) /* 定义函数 Drv_Press */
{ /* 进入语句块 */
    /* 门动作期间市电是保持的，闸门电机和压缩电机共用这路 24V。
       柜门打开时压机一律不许启动，靠这条联锁兜住人身安全。 */
    if (ctrl_state != DIR_STOP && g_inputs.cabinetOpen) /* 若 非停止命令 并且 柜门打开 成立 */
        ctrl_state = DIR_STOP; /* ctrl_state 设为 停止 */

    g_pressDirection = ctrl_state; /* 压机当前方向 设为 ctrl_state */

    if (ctrl_state == DIR_STOP) { /* 若 ctrl_state 等于 停止 成立 */
        PressA_Open; /* 执行 压机A继电器断开 */
        PressB_Open; /* 执行 压机B继电器断开 */
    } /* 语句块结束 */
    else if (ctrl_state == DIR_FORWARD && !g_inputs.pressHome) { /* 否则若 ctrl_state 等于 正转 并且 !压机原点 成立 */
        Mains_Feed; /* 执行 送上市电 */
        PressA_Close; /* 执行 压机A继电器吸合 */
        PressB_Open; /* 执行 压机B继电器断开 */
        g_pressAtHome = 0; /* 压机停在终点 设为 0 */
        g_fullDetectArm = 0; /* 满箱检测允许 设为 0 */
        g_pressReturnTick = g_profile.pressReturnSec*6000; /* 压机回位倒计时 设为 压机回位秒数*6000 */
    } /* 语句块结束 */
    else if (ctrl_state == DIR_REVERSE && !g_inputs.pressEnd) { /* 否则若 ctrl_state 等于 反转 并且 !压机终点 成立 */
        Mains_Feed; /* 执行 送上市电 */
        PressA_Open; /* 执行 压机A继电器断开 */
        PressB_Close; /* 执行 压机B继电器吸合 */
        g_pressReturnTick = g_profile.pressReturnSec*6000; /* 压机回位倒计时 设为 压机回位秒数*6000 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 回位倒计时结束且停在终点时，自动再压一次。 */
void Drv_PressHome(void) /* 定义函数 Drv_PressHome */
{ /* 进入语句块 */
    if(!g_profile.pressReturnEn) /* 若 !压机回位开关 成立 */
        return; /* 从当前函数返回 */

    if(g_pressReturnTick) /* 若 压机回位倒计时 成立 */
      g_pressReturnTick --; /* 更新 压机回位倒计时 */

    if(!g_pressReturnTick && g_pressAtHome && !g_pressMotion.armed && !g_doorMotion.armed) { /* 若 !压机回位倒计时 并且 压机停在终点 并且 !压机动作已受理 并且 !舱门动作已受理 成立 */
        Drv_Press(DIR_REVERSE); /* 驱动压机电机 */
        g_pressReturnTick = g_profile.pressReturnSec*6000; /* 压机回位倒计时 设为 压机回位秒数*6000 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 驱动舱门。方向变化才改继电器，避免重复吸合。 */
void Drv_Door(DriveDir_t ctrl_state) /* 定义函数 Drv_Door */
{ /* 进入语句块 */
    g_doorDirection = ctrl_state; /* 舱门当前方向 设为 ctrl_state */

    if (ctrl_state == DIR_STOP) { /* 若 ctrl_state 等于 停止 成立 */
        DoorPwr_Open; /* 执行 门电源关闭 */
        DoorRly_Open; /* 执行 门继电器断开 */
    } /* 语句块结束 */
    else if (ctrl_state == DIR_FORWARD && g_doorLatchedDir != DIR_FORWARD) { /* 否则若 ctrl_state 等于 正转 并且 舱门已锁存方向 不等于 正转 成立 */
        DoorPwr_Close; /* 执行 门电源打开 */
        DoorRly_Open; /* 执行 门继电器断开 */
        g_doorLatchedDir = DIR_FORWARD; /* 舱门已锁存方向 执行 正转 */
    } /* 语句块结束 */
    else if (ctrl_state == DIR_REVERSE && g_doorLatchedDir != DIR_REVERSE) { /* 否则若 ctrl_state 等于 反转 并且 舱门已锁存方向 不等于 反转 成立 */
        DoorPwr_Close; /* 执行 门电源打开 */
        DoorRly_Close; /* 执行 门继电器吸合 */
        g_doorLatchedDir = DIR_REVERSE; /* 舱门已锁存方向 执行 反转 */
    } /* 语句块结束 */
} /* 语句块结束 */

uint8_t g_lockPulseAsk = 0; /* 定义 请求开锁，初值为 0 */
uint16_t g_lockGapTick = 0; /* 定义 开锁间隔计数，初值为 0 */
/* 电锁吸合约 300ms 后松开。返回 1 表示这一次已经松开。 */
uint8_t Drv_Lock(void) /* 定义函数 Drv_Lock */
{ /* 进入语句块 */
    static uint16_t lockPulseTicks = 0; /* 定义 lockPulseTicks，初值为 0 */

    if(lockPulseTicks < 30 && !g_lockGapTick) { /* 若 lockPulseTicks 小于 30 并且 !开锁间隔计数 成立 */
        Lock_Close; /* 执行 电锁吸合 */
        lockPulseTicks ++; /* 更新 lockPulseTicks */
    } /* 语句块结束 */
    if(lockPulseTicks >= 30) { /* 若 lockPulseTicks 不小于 30 成立 */
        Lock_Open; /* 执行 电锁松开 */
        lockPulseTicks = 0; /* lockPulseTicks 设为 0 */
        g_lockGapTick = 1; /* 开锁间隔计数 设为 1 */
        return 1; /* 返回 1 */
    } /* 语句块结束 */
    else /* 上述条件不成立时 */
        return 0; /* 返回 0 */
} /* 语句块结束 */

/* 两次开锁至少间隔 3 秒。 */
void Drv_LockGap(void) /* 定义函数 Drv_LockGap */
{ /* 进入语句块 */
    if(g_lockGapTick && g_lockGapTick < 300) { /* 若 开锁间隔计数 并且 开锁间隔计数 小于 300 成立 */
        g_lockGapTick ++; /* 更新 开锁间隔计数 */
    } /* 语句块结束 */
    if(g_lockGapTick >= 300) /* 若 开锁间隔计数 不小于 300 成立 */
        g_lockGapTick = 0; /* 开锁间隔计数 设为 0 */
} /* 语句块结束 */
