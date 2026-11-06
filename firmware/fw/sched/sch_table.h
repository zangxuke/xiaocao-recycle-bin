/*
 * 任务槽：函数指针、下次执行拍、周期拍数。
 */
#ifndef __SCH_TABLE_H /* 头文件保护：尚未包含时才继续 */
#define __SCH_TABLE_H /* 定义头文件保护宏 */

#include "app_boot.h" /* 包含 app_boot.h */
#include "sch_slot.h" /* 包含 sch_slot.h */

#define COUNT_OF(a) (sizeof(a) / sizeof((a)[0])) /* 宏：数组元素个数 */

typedef struct { /* 开始定义一个结构体类型 */

    void (*fTask)(void); /* 调用 void */

    uint64_t uNextTick; /* 定义 uNextTick */

    uint64_t uLenTick; /* 定义 uLenTick */

}JobSlot_t; /* 计算 JobSlot_t */

/* 把 TIM3 配成 100Hz。APB1 为 36MHz 时定时器时钟是 72MHz。 */
void Sch_Arm(void); /* 声明函数 Sch_Arm */
/* 更新中断有效时把节拍加一。 */
void Sch_Tick(void); /* 声明函数 Sch_Tick */
/* 主循环调用。到期任务执行一次，并预约下一次。 */
void Sch_Pump(void); /* 声明函数 Sch_Pump */

#endif /* 编译条件结束 */
