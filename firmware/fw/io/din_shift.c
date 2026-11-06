/*
 * 输入。74HC165 提供烟感、满箱、压机位和回收键，PA15 是防夹、PB3 是柜门。
 */
#include "din_shift.h" /* 包含 din_shift.h */

InputImage_t g_inputs; /* 定义 输入映像 */
ShiftBits_t  g_shiftImage; /* 定义 移位寄存器位 */

/* 初始化移位寄存器时钟、锁存，以及防夹、柜门输入。 */
void Din_Pins(void) /* 定义函数 Din_Pins */
{ /* 进入语句块 */
    GPIO_InitTypeDef GPIO_InitStructure; /* 定义 GPIO_InitStructure */

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOC, ENABLE); /* 打开或关闭APB2外设时钟 */

    /* PA15(JTDI)、PB3(JTDO)、PB4(NJTRST) 默认为 JTAG 引脚，必须先关 JTAG 才能真正当普通 IO 用。
       本函数在 Drv_Pins() 之前调用，若等到 Drv_Pins() 再关就晚了，这里提前关一次。 */
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE); /* 关闭JTAG，保留SWD */

    GPIO_InitStructure.GPIO_Pin = SHIFT_LOAD_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 移位锁存引脚PB9 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; /* GPIO_InitStructure.GPIO_Mode 执行 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; /* GPIO_InitStructure.GPIO_Speed 执行 2MHz */
    GPIO_Init(SHIFT_LOAD_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = SHIFT_CLOCK_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 移位时钟引脚PB8 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; /* GPIO_InitStructure.GPIO_Mode 执行 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; /* GPIO_InitStructure.GPIO_Speed 执行 2MHz */
    GPIO_Init(SHIFT_CLOCK_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */

    ShiftLoad_High; /* 执行 移位锁存拉高 */
    ShiftClock_High; /* 执行 移位时钟拉高 */

    GPIO_InitStructure.GPIO_Pin = SHIFT_DATA_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 移位数据引脚PB7 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD; /* GPIO_InitStructure.GPIO_Mode 执行 下拉输入 */
    GPIO_Init(SHIFT_DATA_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = PINCH_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 防夹引脚PA15 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD; /* GPIO_InitStructure.GPIO_Mode 执行 下拉输入 */
    GPIO_Init(PINCH_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
    GPIO_InitStructure.GPIO_Pin = CABINET_PIN; /* GPIO_InitStructure.GPIO_Pin 执行 柜门引脚PB3 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD; /* GPIO_InitStructure.GPIO_Mode 执行 下拉输入 */
    GPIO_Init(CABINET_PORT, &GPIO_InitStructure); /* 按上面的配置初始化引脚 */
} /* 语句块结束 */

/* 锁存后逐位读出 74HC165。 */
static void Din_Shift(uint8_t* databuf) /* 定义函数 Din_Shift */
{ /* 进入语句块 */
	uint8_t i = 8; /* 定义 i，初值为 8 */
	uint8_t databuf_temp = 0; /* 定义 databuf_temp，初值为 0 */

	ShiftLoad_Low; /* 执行 移位锁存拉低 */
	__NOP(); /* 空操作，用来拉开电平时间 */
	__NOP(); /* 空操作，用来拉开电平时间 */

	ShiftLoad_High; /* 执行 移位锁存拉高 */

	for(uint8_t j=0; j<SHIFT_CHIP_COUNT; j++) /* 按括号中的初值、条件和步进循环 */
	{ /* 进入语句块 */
		while(i--) /* 当 i-- 时重复 */
		{ /* 进入语句块 */
			databuf_temp |= (uint8_t)GPIO_ReadInputDataBit(SHIFT_DATA_PORT, SHIFT_DATA_PIN) << i; /* databuf_temp | 取 读取引脚电平 */
			ShiftClock_Low; /* 执行 移位时钟拉低 */
			__NOP(); /* 空操作，用来拉开电平时间 */
			__NOP(); /* 空操作，用来拉开电平时间 */
			ShiftClock_High; /* 执行 移位时钟拉高 */
		} /* 语句块结束 */
		*(databuf+j) = databuf_temp; /* *(databuf+j) 设为 databuf_temp */
		databuf_temp = 0; /* databuf_temp 设为 0 */
		i = 8; /* i 设为 8 */
	} /* 语句块结束 */
} /* 语句块结束 */

uint8_t g_shiftRaw[SHIFT_CHIP_COUNT] = {0}; /* 定义 移位原始字节，初值为 {0} */
/* 读一次移位数据，拆成烟感、满箱、原点和终点等标志。 */
void Din_Latch(void) /* 定义函数 Din_Latch */
{ /* 进入语句块 */
    Din_Shift(g_shiftRaw); /* 从74HC165移入一位组 */

    g_shiftImage.bitSmoke = (g_shiftRaw[0] & 0x01) >> 0; /* 移位寄存器位.bitSmoke 设为 (移位原始字节[0] & 0x01) 右移 0 */
    g_shiftImage.bitFull = (g_shiftRaw[0] & 0x02) >> 1; /* 移位寄存器位.bitFull 设为 (移位原始字节[0] & 0x02) 右移 1 */
    g_shiftImage.bitHome = (g_shiftRaw[0] & 0x04) >> 2; /* 移位寄存器位.bitHome 设为 (移位原始字节[0] & 0x04) 右移 2 */
    g_shiftImage.bitEnd = (g_shiftRaw[0] & 0x08) >> 3; /* 移位寄存器位.bitEnd 设为 (移位原始字节[0] & 0x08) 右移 3 */
    g_shiftImage.bitSpare1 = (g_shiftRaw[0] & 0x10) >> 4; /* 移位寄存器位.bitSpare1 设为 (移位原始字节[0] & 0x10) 右移 4 */
    g_shiftImage.bitSpare2 = (g_shiftRaw[0] & 0x20) >> 5; /* 移位寄存器位.bitSpare2 设为 (移位原始字节[0] & 0x20) 右移 5 */
    g_shiftImage.bitSpare3 = (g_shiftRaw[0] & 0x40) >> 6; /* 移位寄存器位.bitSpare3 设为 (移位原始字节[0] & 0x40) 右移 6 */
    g_shiftImage.bitRecycle = (g_shiftRaw[0] & 0x80) >> 7; /* 移位寄存器位.bitRecycle 设为 (移位原始字节[0] & 0x80) 右移 7 */

    g_inputs.smoke = g_shiftImage.bitSmoke; /* 烟感 设为 移位寄存器位.bitSmoke */
    g_inputs.pressHome = g_shiftImage.bitHome; /* 压机原点 设为 移位寄存器位.bitHome */
    g_inputs.pressEnd = g_shiftImage.bitEnd; /* 压机终点 设为 移位寄存器位.bitEnd */
    g_inputs.recycleHeld = g_shiftImage.bitRecycle; /* 回收键 设为 移位寄存器位.bitRecycle */
    g_inputs.spare1 = g_shiftImage.bitSpare1; /* 输入映像.spare1 设为 移位寄存器位.bitSpare1 */
    g_inputs.spare2 = g_shiftImage.bitSpare2; /* 输入映像.spare2 设为 移位寄存器位.bitSpare2 */
    g_inputs.spare3 = g_shiftImage.bitSpare3; /* 输入映像.spare3 设为 移位寄存器位.bitSpare3 */
} /* 语句块结束 */

uint8_t g_fullDetectArm = 1; /* 定义 满箱检测允许，初值为 1 */
/* 压机停止后，满箱信号连续约 8 秒才认为满箱。 */
void Din_WatchFull(void) /* 定义函数 Din_WatchFull */
{ /* 进入语句块 */
    static uint16_t fullHoldTicks = 0; /* 定义 fullHoldTicks，初值为 0 */

    if(g_pressDirection != DIR_STOP || !g_fullDetectArm) /* 若 压机当前方向 不等于 停止 或者 !满箱检测允许 成立 */
        return; /* 从当前函数返回 */

    if(g_shiftImage.bitFull && fullHoldTicks < 2000) /* 若 移位寄存器位.bitFull 并且 fullHoldTicks 小于 2000 成立 */
        fullHoldTicks ++; /* 更新 fullHoldTicks */
    else if(!g_shiftImage.bitFull) /* 否则若 !移位寄存器位.bitFull 成立 */
        fullHoldTicks = 0; /* fullHoldTicks 设为 0 */

    if(fullHoldTicks > 800) /* 若 fullHoldTicks 大于 800 成立 */
        g_inputs.full = 1; /* 满箱 设为 1 */
    else /* 上述条件不成立时 */
        g_inputs.full = 0; /* 满箱 设为 0 */
} /* 语句块结束 */

/* 柜门打开时切断市电，并停止压机。门动作期间例外。 */
void Din_WatchCabinet(void) /* 定义函数 Din_WatchCabinet */
{ /* 进入语句块 */
    uint8_t doorBusy = 0; /* 定义 门电机正在动作，初值为 0 */

    /* 门检测改用常开型(NO)传感器：门关时触点断开、光耦不导通，PB3 被内部下拉读到低电平；
       门开时触点闭合，PB3 读到高电平。所以引脚电平本身就是门的状态，不再取反。
       cabinetOpen=1 表示门处于打开状态。 */
    g_inputs.cabinetOpen = (uint8_t)GPIO_ReadInputDataBit(CABINET_PORT, CABINET_PIN); /* 柜门打开 取 读取引脚电平(常开型不取反) */

    /* PB2 控制的那路 220V 是 600W 24V 电源的输入，闸门电机和压缩电机共用这路 24V。
       门一动就会检测到"门开"，若此时切市电，闸门电机立刻失电、门卡在半途再也关不回去。
       所以门命令在跑（已受理或电机正在转）时一律保持市电，只有门停住却仍检测到开
       ——也就是被人为掰开——才切断。 */
    doorBusy = (uint8_t)((g_doorMotion.armed || g_doorDirection != DIR_STOP) ? 1 : 0);

    if(!g_inputs.cabinetOpen) /* 若 !柜门打开 成立 */
        Mains_Feed; /* 执行 送上市电 */
    else if(doorBusy) { /* 否则若 门正在动作 成立 */
        Mains_Feed; /* 执行 送上市电，门电机离不开这路 24V */
        Drv_Press(DIR_STOP); /* 驱动压机电机，门开着压机一律停 */
        g_pressMotion.armed = 0; /* 压机动作已受理 设为 0 */
        g_pressMotion.elapsed = 0; /* 压机已走步数 设为 0 */
    } /* 语句块结束 */
    else { /* 上述条件不成立时 */
        Mains_Cut; /* 执行 切断市电 */
        Drv_Press(DIR_STOP); /* 驱动压机电机 */
        g_pressMotion.armed = 0; /* 压机动作已受理 设为 0 */
        g_pressMotion.elapsed = 0; /* 压机已走步数 设为 0 */
    } /* 语句块结束 */
} /* 语句块结束 */
