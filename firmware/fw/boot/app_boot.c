/*
 * 上电入口。先把时钟、中断和各外设准备好，再在主循环里跑 10ms 调度。
 * Busy_Us 依赖 SysTick 的 1us 倒计时。
 */
#include "app_boot.h" /* 包含 app_boot.h */
#include "profile_def.h" /* 包含 profile_def.h */
#include "bkp_time.h" /* 包含 bkp_time.h */
#include "din_shift.h" /* 包含 din_shift.h */
#include "coil_drv.h" /* 包含 coil_drv.h */
#include "com_dma.h" /* 包含 com_dma.h */
#include "json_seq.h" /* 包含 json_seq.h */
#include "nvm_page.h" /* 包含 nvm_page.h */
#include "hx_bit.h" /* 包含 hx_bit.h */
#include "adc_scan.h" /* 包含 adc_scan.h */
#include "sch_table.h" /* 包含 sch_table.h */
#include "ota_flag.h" /* 包含 ota_flag.h：应用起来了就说明镜像有效，顺手清掉升级请求 */

volatile uint32_t g_waitTicks = 0; /* 定义 微秒剩余计数，初值为 0 */

/* 上电：更新系统时钟，分组优先级，初始化各模块，打开约 1 秒看门狗后进入调度。 */
int main(void) /* 定义函数 main */
{ /* 进入语句块 */
    SCB->VTOR = 0x08001000; /* 向量表在应用区起点，必须赶在 SysTick 开中断之前设好 */
    SystemCoreClockUpdate(); /* 按当前时钟源刷新系统主频 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); /* 中断优先级分为2位抢占和2位子优先级 */
    SysTick_Config(SystemCoreClock / 1000000); /* 把系统节拍配成1微秒 */

    Cfg_BringUp(); /* 从Flash装入参数，没有则写出厂值 */
    Din_Pins(); /* 初始化输入引脚 */
    Drv_Pins(); /* 初始化输出引脚 */
    Rtc_BringUp(); /* 初始化实时时钟 */
    /* 应用能跑到这里，说明 Bootloader 已经认可了这个镜像并跳转成功。
       把备份寄存器里的升级请求清掉：Bootloader 在会话结束时虽然也会清，
       但应用自己一上手就清更干净，免得之后带电池重上电时又白等一场。
       必须放在 Rtc_BringUp 之后，那里才刚把 PWR/BKP 时钟和备份域写保护打开。 */
    Ota_FlagClear(); /* 清除升级标志 */
    Com1_Pins(); /* 初始化串口1引脚 */
    Com1_Open(); /* 打开串口1 */
    Com1_Dma(); /* 配置串口1的DMA */
    Com2_Pins(); /* 初始化串口2引脚和方向脚 */
    Com2_Open(); /* 打开串口2 */
    Com2_Dma(); /* 配置串口2的DMA */
    Adc_Pins(); /* 初始化模拟采样引脚 */
    Adc_BringUp(); /* 启动ADC扫描 */
    Hx_Pins(); /* 初始化称重传感器引脚 */
    Sch_Arm(); /* 启动10毫秒节拍 */
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable); /* 允许改写看门狗 */
    IWDG_SetPrescaler(IWDG_Prescaler_64); /* 设置看门狗预分频 */

    IWDG_SetReload(625); /* 设置看门狗重载值 */
    IWDG_ReloadCounter(); /* 喂狗 */
    IWDG_Enable(); /* 启动看门狗 */

    Cfg_Trace(); /* 打印当前参数 */
    USART_DMACmd(LINK_A, USART_DMAReq_Rx, ENABLE); /* 打开或关闭串口的DMA请求 */
    USART_DMACmd(LINK_B, USART_DMAReq_Rx, ENABLE); /* 打开或关闭串口的DMA请求 */

    while (1) /* 无限循环 */
    { /* 进入语句块 */
        Sch_Pump(); /* 执行已经到期的任务 */
    } /* 语句块结束 */
} /* 语句块结束 */

/* 忙等若干微秒。计数由 SysTick 中断每 1us 减一。 */
void Busy_Us(uint32_t cnt) /* 定义函数 Busy_Us */
{ /* 进入语句块 */
    g_waitTicks = cnt; /* 微秒剩余计数 设为 cnt */
    while (g_waitTicks) /* 当 微秒剩余计数 时重复 */
        ; /* 空语句，仅用于等待 */
} /* 语句块结束 */
