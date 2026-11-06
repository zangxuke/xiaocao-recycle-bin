/*
 * 十进制字符串转整数，跳过前导空白和正负号。
 */
#include "dec_scan.h" /* 包含 dec_scan.h */

/* 跳过空白和符号，把十进制文本转成整数。 */
int Txt_Atoi(const char *str) /* 定义函数 Txt_Atoi */
{ /* 进入语句块 */
    int result = 0; /* 定义 result，初值为 0 */
    int sign = 1; /* 定义 sign，初值为 1 */
    int i = 0; /* 定义 i，初值为 0 */

    while (isspace(str[i])) { /* 当 isspace(str[i]) 时重复 */
        i++; /* 更新 i */
    } /* 语句块结束 */

    if (str[i] == '+' || str[i] == '-') { /* 若 str[i] 等于 '+' 或者 str[i] 等于 '-' 成立 */
        sign = (str[i] == '-') ? -1 : 1; /* sign 设为 (str[i] 等于 '-') ? -1 : 1 */
        i++; /* 更新 i */
    } /* 语句块结束 */

    while (str[i] >= '0' && str[i] <= '9') { /* 当 str[i] 不小于 '0' 并且 str[i] 不大于 '9' 时重复 */
        result = result * 10 + (str[i] - '0'); /* result 设为 result * 10 + (str[i] - '0') */
        i++; /* 更新 i */
    } /* 语句块结束 */

    return sign * result; /* 返回 sign * result */
} /* 语句块结束 */
