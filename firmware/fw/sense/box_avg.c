/*
 * 10 点滑动平均。窗口填满后丢掉最大和最小各两点。
 */
#include "box_avg.h" /* 包含 box_avg.h */

#define SMOOTH_DEPTH       10 /* 宏：滤波窗口长度 */
/* 排序后返回两端各两个样本之和，供调用者扣掉。 */
static uint16_t Mavg_Trim(uint16_t *dat) /* 定义函数 Mavg_Trim */
{ /* 进入语句块 */
	uint16_t dat1[SMOOTH_DEPTH] = {0}; /* 定义 dat1，初值为 {0} */
	int i = 0; /* 定义 i，初值为 0 */
	int j = 0; /* 定义 j，初值为 0 */
	uint16_t t; /* 定义 t */

	memcpy(dat1,dat,sizeof(dat1)); /* 复制一段内存 */

	for(i=0;i<SMOOTH_DEPTH-1;i++) /* 按括号中的初值、条件和步进循环 */
	{ /* 进入语句块 */
		for(j=0;j<SMOOTH_DEPTH-i-1;j++) /* 按括号中的初值、条件和步进循环 */
		{ /* 进入语句块 */
			if(dat1[j]>dat1[j+1]) /* 若 dat1[j] 大于 dat1[j+1] 成立 */
			{ /* 进入语句块 */
				t=dat1[j]; /* t 设为 dat1[j] */
				dat1[j]=dat1[j+1]; /* dat1[j] 设为 dat1[j+1] */
				dat1[j+1]=t; /* dat1[j+1] 设为 t */
			} /* 语句块结束 */
		} /* 语句块结束 */
	} /* 语句块结束 */
	return (dat1[0]+dat1[1]+dat1[SMOOTH_DEPTH-2]+dat1[SMOOTH_DEPTH-1]); /* 返回 (dat1[0]+dat1[1]+dat1[滤波窗口长度-2]+dat1[滤波窗口长度-1]) */
} /* 语句块结束 */

/* 压机电流滑动平均。窗口未满时先返回已有平均。 */
uint16_t Mavg_Press(uint16_t value) /* 定义函数 Mavg_Press */
{ /* 进入语句块 */
	static uint8_t  smoothReady = 0, smoothIndex = 0; /* 定义 smoothReady，初值为 0, smoothIndex = 0 */
	static uint16_t smoothSum = 0, smoothHist[SMOOTH_DEPTH] = {0}; /* 定义 smoothSum，初值为 0, smoothHist[滤波窗口长度] = {0} */

	if(!smoothReady) /* 若 !smoothReady 成立 */
	{ /* 进入语句块 */
		smoothSum += value; /* smoothSum + 设为 value */
		smoothHist[smoothIndex++] = value; /* smoothHist[smoothIndex++] 设为 value */
		if(smoothIndex == SMOOTH_DEPTH) { /* 若 smoothIndex 等于 滤波窗口长度 成立 */
			smoothIndex = 0; /* smoothIndex 设为 0 */
			smoothReady = 1; /* smoothReady 设为 1 */
		} /* 语句块结束 */
		if(smoothReady == 0) { /* 若 smoothReady 等于 0 成立 */
			return smoothSum/smoothIndex; /* 返回 smoothSum/smoothIndex */
		} /* 语句块结束 */
		else { /* 上述条件不成立时 */
			return smoothSum/SMOOTH_DEPTH; /* 返回 smoothSum/滤波窗口长度 */
		} /* 语句块结束 */
	} /* 语句块结束 */
	else /* 上述条件不成立时 */
	{ /* 进入语句块 */
		smoothSum += value; /* smoothSum + 设为 value */
		smoothSum -= smoothHist[smoothIndex]; /* smoothSum - 设为 smoothHist[smoothIndex] */
		smoothHist[smoothIndex++] = value; /* smoothHist[smoothIndex++] 设为 value */
		if(smoothIndex == SMOOTH_DEPTH) { /* 若 smoothIndex 等于 滤波窗口长度 成立 */
			smoothIndex = 0; /* smoothIndex 设为 0 */
		} /* 语句块结束 */
		return (smoothSum - Mavg_Trim(smoothHist))/(SMOOTH_DEPTH - 4); /* 返回 (smoothSum - Mavg_Trim(smoothHist))/(滤波窗口长度 - 4) */
	} /* 语句块结束 */
} /* 语句块结束 */

/* 门电机电流滑动平均。 */
uint16_t Mavg_Door(uint16_t value) /* 定义函数 Mavg_Door */
{ /* 进入语句块 */
	static uint8_t  smoothReady = 0, smoothIndex = 0; /* 定义 smoothReady，初值为 0, smoothIndex = 0 */
	static uint16_t smoothSum = 0, smoothHist[SMOOTH_DEPTH] = {0}; /* 定义 smoothSum，初值为 0, smoothHist[滤波窗口长度] = {0} */

	if(!smoothReady) /* 若 !smoothReady 成立 */
	{ /* 进入语句块 */
		smoothSum += value; /* smoothSum + 设为 value */
		smoothHist[smoothIndex++] = value; /* smoothHist[smoothIndex++] 设为 value */
		if(smoothIndex == SMOOTH_DEPTH) { /* 若 smoothIndex 等于 滤波窗口长度 成立 */
			smoothIndex = 0; /* smoothIndex 设为 0 */
			smoothReady = 1; /* smoothReady 设为 1 */
		} /* 语句块结束 */
		if(smoothReady == 0) { /* 若 smoothReady 等于 0 成立 */
			return smoothSum/smoothIndex; /* 返回 smoothSum/smoothIndex */
		} /* 语句块结束 */
		else { /* 上述条件不成立时 */
			return smoothSum/SMOOTH_DEPTH; /* 返回 smoothSum/滤波窗口长度 */
		} /* 语句块结束 */
	} /* 语句块结束 */
	else /* 上述条件不成立时 */
	{ /* 进入语句块 */
		smoothSum += value; /* smoothSum + 设为 value */
		smoothSum -= smoothHist[smoothIndex]; /* smoothSum - 设为 smoothHist[smoothIndex] */
		smoothHist[smoothIndex++] = value; /* smoothHist[smoothIndex++] 设为 value */
		if(smoothIndex == SMOOTH_DEPTH) { /* 若 smoothIndex 等于 滤波窗口长度 成立 */
			smoothIndex = 0; /* smoothIndex 设为 0 */
		} /* 语句块结束 */
		return (smoothSum - Mavg_Trim(smoothHist))/(SMOOTH_DEPTH - 4); /* 返回 (smoothSum - Mavg_Trim(smoothHist))/(滤波窗口长度 - 4) */
	} /* 语句块结束 */
} /* 语句块结束 */

/* 热敏电阻采样滑动平均。 */
uint16_t Mavg_Ntc(uint16_t value) /* 定义函数 Mavg_Ntc */
{ /* 进入语句块 */
	static uint8_t  smoothReady = 0, smoothIndex = 0; /* 定义 smoothReady，初值为 0, smoothIndex = 0 */
	static uint16_t smoothSum = 0, smoothHist[SMOOTH_DEPTH] = {0}; /* 定义 smoothSum，初值为 0, smoothHist[滤波窗口长度] = {0} */

	if(!smoothReady) /* 若 !smoothReady 成立 */
	{ /* 进入语句块 */
		smoothSum += value; /* smoothSum + 设为 value */
		smoothHist[smoothIndex++] = value; /* smoothHist[smoothIndex++] 设为 value */
		if(smoothIndex == SMOOTH_DEPTH) { /* 若 smoothIndex 等于 滤波窗口长度 成立 */
			smoothIndex = 0; /* smoothIndex 设为 0 */
			smoothReady = 1; /* smoothReady 设为 1 */
		} /* 语句块结束 */
		if(smoothReady == 0) { /* 若 smoothReady 等于 0 成立 */
			return smoothSum/smoothIndex; /* 返回 smoothSum/smoothIndex */
		} /* 语句块结束 */
		else { /* 上述条件不成立时 */
			return smoothSum/SMOOTH_DEPTH; /* 返回 smoothSum/滤波窗口长度 */
		} /* 语句块结束 */
	} /* 语句块结束 */
	else /* 上述条件不成立时 */
	{ /* 进入语句块 */
		smoothSum += value; /* smoothSum + 设为 value */
		smoothSum -= smoothHist[smoothIndex]; /* smoothSum - 设为 smoothHist[smoothIndex] */
		smoothHist[smoothIndex++] = value; /* smoothHist[smoothIndex++] 设为 value */
		if(smoothIndex == SMOOTH_DEPTH) { /* 若 smoothIndex 等于 滤波窗口长度 成立 */
			smoothIndex = 0; /* smoothIndex 设为 0 */
		} /* 语句块结束 */
		return (smoothSum - Mavg_Trim(smoothHist))/(SMOOTH_DEPTH - 4); /* 返回 (smoothSum - Mavg_Trim(smoothHist))/(滤波窗口长度 - 4) */
	} /* 语句块结束 */
} /* 语句块结束 */
