/*
 * 硬件层实现。为了塞进 4KB，这里不使用标准外设库，全部直接写寄存器。
 */
#include "bl_hw.h"
#include "bl_cfg.h"

static volatile uint32_t g_ms = 0; /* 毫秒计数，由 SysTick 中断累加 */
static uint32_t g_clock = 8000000; /* 当前主频，默认按内部 8MHz 算 */

/* SysTick 中断：只做毫秒累加。 */
void SysTick_Handler(void)
{
    g_ms++;
}

/* 启动文件里会调用 SystemInit，这里给个空实现，时钟在 Bl_HwInit 里自己配。 */
void SystemInit(void)
{
    SCB->VTOR = BL_BASE; /* 向量表指回 0x08000000，不依赖启动别名 */
}

/* 按引脚号写 CRL/CRH。cfg 用寄存器原值：0xB=复用推挽, 0x8=上拉输入, 0x3=推挽输出。 */
static void Pin_Cfg(GPIO_TypeDef *port, uint8_t pin, uint8_t cfg)
{
    if (pin < 8)
    {
        volatile uint32_t *reg = &port->CRL;
        uint8_t shift = (uint8_t)(pin * 4);
        *reg = (*reg & ~((uint32_t)0x0F << shift)) | ((uint32_t)cfg << shift);
    }
    else
    {
        volatile uint32_t *reg = &port->CRH;
        uint8_t shift = (uint8_t)((pin - 8) * 4);
        *reg = (*reg & ~((uint32_t)0x0F << shift)) | ((uint32_t)cfg << shift);
    }
}

/* 外部 8MHz 起振并倍频到 72MHz；晶振起不来就退回内部 8MHz，保证串口还能用。 */
static void Clock_Init(void)
{
    uint32_t guard;

    RCC->CR |= RCC_CR_HSEON; /* 打开外部晶振 */
    guard = 0x20000;
    while (((RCC->CR & RCC_CR_HSERDY) == 0) && (--guard))
        ;

    if (RCC->CR & RCC_CR_HSERDY)
    {
        FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2; /* 72MHz 要 2 个等待周期 */

        RCC->CFGR = RCC_CFGR_PLLSRC_HSE | RCC_CFGR_PLLMULL9 /* 8MHz × 9 = 72MHz */
                  | RCC_CFGR_PPRE1_DIV2                     /* APB1 36MHz */
                  | RCC_CFGR_PPRE2_DIV1                     /* APB2 72MHz */
                  | RCC_CFGR_HPRE_DIV1;                     /* AHB 72MHz */

        RCC->CR |= RCC_CR_PLLON;
        while ((RCC->CR & RCC_CR_PLLRDY) == 0)
            ;

        RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
        while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL)
            ;

        g_clock = 72000000;
    }
    else
    {
        FLASH->ACR = FLASH_ACR_PRFTBE;
        g_clock = 8000000; /* 退回内部 RC，波特率虽有一点误差但仍在容差内 */
    }
}

/* 毫秒节拍。不用库里的 SysTick_Config，省一次头文件依赖。 */
static void Tick_Init(void)
{
    SysTick->CTRL = 0;
    SysTick->LOAD = (g_clock / 1000) - 1;
    SysTick->VAL = 0;
    SysTick->CTRL = 0x07; /* 内核时钟、开中断、启动 */
}

/* 波特率分频：BRR = 系统时钟 / 波特率，四舍五入。 */
static void Usart_PortInit(uint8_t port)
{
    uint32_t pclk;
    uint32_t brr;

    if (port == 1)
    {
        RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_USART1EN;
        Pin_Cfg(GPIOA, 9, 0x0B);  /* TX 复用推挽 */
        Pin_Cfg(GPIOA, 10, 0x08); /* RX 上拉输入 */
        GPIOA->ODR |= (1u << 10);

        pclk = (g_clock == 72000000) ? BL_USART1_PCLK : g_clock;
        brr = (pclk + (BL_BAUD / 2)) / BL_BAUD;
        USART1->BRR = brr;
        USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
    }
    else
    {
        RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;
        RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
        Pin_Cfg(GPIOA, 2, 0x0B);  /* TX 复用推挽 */
        Pin_Cfg(GPIOA, 3, 0x08);  /* RX 上拉输入 */
        GPIOA->ODR |= (1u << 3);
        Pin_Cfg(GPIOB, 12, 0x03); /* RS485 方向脚，默认接收 */
        GPIOB->BRR = (1u << 12);

        pclk = (g_clock == 72000000) ? BL_USART2_PCLK : g_clock;
        brr = (pclk + (BL_BAUD / 2)) / BL_BAUD;
        USART2->BRR = brr;
        USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
    }
}

void Bl_HwInit(void)
{
    Clock_Init();
    Tick_Init();
    Usart_PortInit(1);
    Usart_PortInit(2);
}

uint32_t Bl_Ms(void)
{
    return g_ms;
}

uint32_t Bl_Clock(void)
{
    return g_clock;
}

void Bl_DelayMs(uint32_t ms)
{
    uint32_t start = g_ms;

    while ((g_ms - start) < ms)
        Bl_WdgFeed();
}

/*
 * 喂狗，100ms 一次就够（应用的狗是 1 秒超时）。
 * 关键：只重载不启动。写 0xAAAA 在狗没开的时候是空操作，
 * 所以冷启动、软复位两种情况下都可以放心调用；
 * 绝不能写 0xCCCC 去启动它——否则应用里那段 2 秒等晶振会被打断，形成复位循环。
 */
void Bl_WdgFeed(void)
{
    static uint32_t nextFeed = 0;
    uint32_t now = g_ms;

    if ((int32_t)(now - nextFeed) >= 0)
    {
        IWDG->KR = 0xAAAA;
        nextFeed = now + 100;
    }
}

/* 发送：485 那一路要先拉高方向脚，发完等 TC 再放开，否则最后几个字节会被截断。 */
void Bl_PortSend(uint8_t port, const uint8_t *buf, uint16_t len)
{
    uint16_t i;

    if (port == 1)
    {
        for (i = 0; i < len; i++)
        {
            while ((USART1->SR & USART_SR_TXE) == 0)
                ;
            USART1->DR = buf[i];
        }
        while ((USART1->SR & USART_SR_TC) == 0)
            ;
    }
    else
    {
        GPIOB->BSRR = (1u << 12); /* 切到发送 */
        for (i = 0; i < len; i++)
        {
            while ((USART2->SR & USART_SR_TXE) == 0)
                ;
            USART2->DR = buf[i];
        }
        while ((USART2->SR & USART_SR_TC) == 0)
            ;
        GPIOB->BRR = (1u << 12); /* 切回接收 */
    }
}

uint8_t Bl_PortRecv(uint8_t port, uint8_t *byte, uint32_t timeoutMs)
{
    uint32_t start = g_ms;

    for (;;)
    {
        if (port == 1)
        {
            if (USART1->SR & USART_SR_RXNE)
            {
                *byte = (uint8_t)USART1->DR;
                return 1;
            }
        }
        else
        {
            if (USART2->SR & USART_SR_RXNE)
            {
                *byte = (uint8_t)USART2->DR;
                return 1;
            }
        }

        if ((g_ms - start) >= timeoutMs)
            return 0;
    }
}

void Bl_PortFlush(uint8_t port)
{
    uint8_t junk;

    if (port == 1)
    {
        while (USART1->SR & USART_SR_RXNE)
            junk = (uint8_t)USART1->DR;
    }
    else
    {
        while (USART2->SR & USART_SR_RXNE)
            junk = (uint8_t)USART2->DR;
    }
    (void)junk;
}

/* 备份域：写 DR2 前必须先开 PWR/BKP 时钟并允许访问。 */
static void Backup_Open(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;
    PWR->CR |= PWR_CR_DBP;
}

uint16_t Bl_FlagRead(void)
{
    Backup_Open();
    return (uint16_t)(BKP->DR2 & 0xFFFF);
}

void Bl_FlagWrite(uint16_t value)
{
    Backup_Open();
    BKP->DR2 = value;
}

/*
 * 跳转前要做的清理：关中断、关 SysTick、清 NVIC、重定位向量表、恢复栈顶。
 * 注意本函数不喂狗也不关狗——Bootloader 全程不开独立看门狗，
 * 因为应用启动时 Rtc_BringUp 里有一段 2 秒等晶振，狗一旦开着就会被打断。
 */
uint8_t Bl_JumpToApp(void)
{
    uint32_t stackTop = *(volatile uint32_t *)APP_BASE;
    uint32_t entry = *(volatile uint32_t *)(APP_BASE + 4);
    uint8_t i;

    /* 栈顶必须落在 20KB SRAM 内，入口必须在应用区，否则判定镜像不可用 */
    if ((stackTop & 0x2FFE0000) != 0x20000000)
        return 0;
    if ((entry < APP_BASE) || (entry >= (APP_BASE + APP_MAX)))
        return 0;

    Bl_WdgFeed(); /* 跳转前先喂一次，给应用留满一个看门狗周期 */
    __disable_irq();

    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL = 0;

    for (i = 0; i < 8; i++)
    {
        NVIC->ICER[i] = 0xFFFFFFFF;
        NVIC->ICPR[i] = 0xFFFFFFFF;
    }

    SCB->VTOR = APP_BASE;

    __set_MSP(stackTop);
    __enable_irq();

    ((void (*)(void))entry)();

    return 0; /* 正常情况不会走到这里 */
}
