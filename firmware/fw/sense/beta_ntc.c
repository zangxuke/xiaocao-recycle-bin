/*
 * NTC 温度。上拉 10k，25 度标称 50k，B 值 3950。短路返回 1，开路返回 2。
 */
#include "beta_ntc.h" /* 包含 beta_ntc.h */

#define THERM_PULLUP_OHM       		10000.0F /* 定义宏 THERM_PULLUP_OHM */

#define THERM_SHORT_COUNT 	20U /* 定义宏 THERM_SHORT_COUNT */
#define THERM_OPEN_COUNT 		4090U /* 定义宏 THERM_OPEN_COUNT */

#define THERM_BETA   			3950U /* 定义宏 THERM_BETA */
#define THERM_RATED_C      25U /* 定义宏 THERM_RATED_C */
#define THERM_RATED_OHM       50000.0F /* 定义宏 THERM_RATED_OHM */
#define THERM_KELVIN_OFFSET		273.15F /* 定义宏 THERM_KELVIN_OFFSET */
#define THERM_RATED_K				THERM_KELVIN_OFFSET + THERM_RATED_C /* 定义宏 THERM_RATED_K */
#define THERM_ERROR_C			0.5F /* 定义宏 THERM_ERROR_C */
#define THERM_ADC_TOP 		  4095.0F /* 定义宏 THERM_ADC_TOP */
#define THERM_VREF 	  3.3F /* 定义宏 THERM_VREF */

/* 用级数计算自然对数。 */
static double Ntc_Ln(double a) /* 定义函数 Ntc_Ln */
{ /* 进入语句块 */
	int N = 15; /* 定义 N，初值为 15 */
	int k , nk; /* 计算 int k , nk */
	double x, xx , y; /* 计算 double x, xx , y */
	x = ( a - 1 ) / ( a + 1 ); /* x 设为 ( a - 1 ) / ( a + 1 ) */
	xx = x * x; /* xx 设为 x * x */
	nk = 2 * N + 1; /* nk 设为 2 * N + 1 */
	y = 1.0 / nk; /* y 设为 1.0 / nk */
	for( k = N; k > 0; k-- ) /* 按括号中的初值、条件和步进循环 */
	{ /* 进入语句块 */
		nk = nk - 2; /* nk 设为 nk - 2 */
		y = ( 1.0 / nk ) + ( xx * y ); /* y 设为 ( 1.0 / nk ) + ( xx * y ) */
	} /* 语句块结束 */

	return ( 2.0 * x * y ); /* 返回 ( 2.0 * x * y ) */
} /* 语句块结束 */

/* 按分压和 B 值公式把 ADC 计数换成摄氏温度。 */
float Ntc_Solve(uint16_t adc_val) /* 定义函数 Ntc_Solve */
{ /* 进入语句块 */
	float B_value  = THERM_BETA; /* 定义 B_value，初值为 THERM_BETA */
	float Rp_value = THERM_RATED_OHM; /* 定义 Rp_value，初值为 THERM_RATED_OHM */
	float T1 = 0.0F; /* 定义 T1，初值为 0.0F */
	float T2 = THERM_RATED_K; /* 定义 T2，初值为 THERM_RATED_K */
	float Rt_value = 0.0F; /* 定义 Rt_value，初值为 0.0F */
	float volt_val = 0.0F; /* 定义 volt_val，初值为 0.0F */

	if( adc_val <= THERM_SHORT_COUNT ) /* 若 adc_val 不大于 THERM_SHORT_COUNT 成立 */
	{ /* 进入语句块 */
		return 1.0F; /* 返回 1.0F */
	} /* 语句块结束 */
	else if( adc_val >= THERM_OPEN_COUNT ) /* 否则若 adc_val 不小于 THERM_OPEN_COUNT 成立 */
	{ /* 进入语句块 */
		return 2.0F; /* 返回 2.0F */
	} /* 语句块结束 */
	else /* 上述条件不成立时 */
	{ /* 进入语句块 */
	} /* 语句块结束 */

	volt_val = ((float) adc_val * THERM_VREF) / THERM_ADC_TOP; /* volt_val 设为 ((float) adc_val * THERM_VREF) / THERM_ADC_TOP */

	Rt_value = volt_val / ( ( THERM_VREF - volt_val ) / THERM_PULLUP_OHM ); /* Rt_value 设为 volt_val / ( ( THERM_VREF - volt_val ) / THERM_PULLUP_OHM ) */

	T1 = ( 1.0F / ( ( Ntc_Ln( Rt_value / Rp_value ) / B_value ) + ( 1.0F / T2 ) ) ); /* T1 设为 ( 1.0F / ( ( Ntc_Ln( Rt_value / Rp_value ) / B_value ) + ( 1.0F / T2 ) ) ) */

	T1 = T1 - THERM_KELVIN_OFFSET; /* T1 设为 T1 - THERM_KELVIN_OFFSET */

	return T1; /* 返回 T1 */
} /* 语句块结束 */
