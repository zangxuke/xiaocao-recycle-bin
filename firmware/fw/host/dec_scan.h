/*
 * 文本转整数。
 */
#ifndef _DEC_SCAN_H_ /* 头文件保护：尚未包含时才继续 */
#define _DEC_SCAN_H_ /* 定义头文件保护宏 */

#include <ctype.h> /* 包含 ctype.h */
#include <string.h> /* 包含 string.h */

/* 跳过空白和符号，把十进制文本转成整数。 */
int Txt_Atoi(const char *str); /* 声明函数 Txt_Atoi */

#endif /* 编译条件结束 */
