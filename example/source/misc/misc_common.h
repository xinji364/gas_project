#ifndef __MISC_COMMON_H
#define __MISC_COMMON_H

#include "misc_types.h"

#define IS_UPPER_CASE(x) ((x <= 'Z') && (x >= 'A'))						 /*判断大写字符*/
#define IS_AF(c) ((c >= 'A') && (c <= 'F'))								 /*判断Hex大写字符*/
#define IS_af(c) ((c >= 'a') && (c <= 'f'))								 /*判断Hex小写字符*/
#define IS_09(c) ((c >= '0') && (c <= '9'))								 /*判断Hex数字字符*/
#define IS_AZ(c) ((c >= 'A') && (c <= 'Z'))								 /*判断Hex大写字符*/
#define IS_az(c) ((c >= 'a') && (c <= 'z'))								 /*判断Hex小写字符*/
#define ISVALID_HEX(c) (IS_AF(c) || IS_af(c) || IS_09(c))				 /*判断Hex字符*/
#define ISVALID_DEC(c) IS_09(c)											 /*判断10进制字符*/
#define CONVERT_DEC(c) (c - '0')										 /*10进制字符转数字*/
#define CONVERTHEX_alpha(c) (IS_AF(c) ? (c - 'A' + 10) : (c - 'a' + 10)) /*hex非数字字符转数字*/
#define CONVERTHEX(c) (IS_09(c) ? (c - '0') : CONVERTHEX_alpha(c))		 /*hex字符转数字*/
#define UPPER(c) (IS_az(c) ? ((c) - 32) : (c))							 /*字符转大写*/
#define LOWER(c) (IS_AZ(c) ? ((c) + 32) : (c))							 /*字符转小写*/
#define BYTE0(dwTemp) (*(char *)(&dwTemp))								 /*取第0字节*/
#define BYTE1(dwTemp) (*((char *)(&dwTemp) + 1))						 /*取第1字节*/
#define BYTE2(dwTemp) (*((char *)(&dwTemp) + 2))						 /*取第2字节*/
#define BYTE3(dwTemp) (*((char *)(&dwTemp) + 3))						 /*取第3字节*/
#define OFFSETOF(TYPE, MEMBER) ((s32) & ((TYPE *)0)->MEMBER)
#define MISC_MAX(a, b) ((a) > (b) ? (a) : (b))
#define MISC_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SWAP_INT8(a, b) \
	{                   \
		u8 t = a;       \
		a = b;          \
		b = t;          \
	}
#define SWAP_INT16(a, b)          \
	{                             \
		unsigned short s32 t = a; \
		a = b;                    \
		b = t;                    \
	}
#define SWAP_INT32(a, b) \
	{                    \
		u32 t = a;       \
		a = b;           \
		b = t;           \
	}
typedef struct
{
	u8 second;
	u8 minute;
	u8 hour;
	u8 week;
	u8 day;
	u8 month;
	u16 year;
} date_time_t; /* 日历结构体 */
// 0: not leap year; 1: leap year
#define IS_LEAP_YEAR(year) (((year) % 4) || (((year) % 100 == 0) && ((year) % 400)) ? 0 : 1)

void misc_str_uppers(char *des, char *src);
s32 misc_str2int(char *str);
s32 misc_hex2str(char *pStr, u8 *pHex, u32 unHexLen);
s32 misc_str2hex(char *pStr, u8 *pHex, u32 unStrLen);
s16 get_average_16(s16 *buf, int len);
s32 misc_strcmp(char *s1, char *s2);
s32 misc_strcmp_without_lower(char *s1, char *s2);
char *misc_strstr(char *s1, char *s2);
char *misc_strstr_without_lower(char *str1, char *str2);
char *misc_strchr(char *str, char c);
char *misc_strcpy(char *des, char *src);
char *misc_strcat(char *str1, char *str2);
s32 misc_strlen(char *str);
unsigned short int crc16_update(unsigned short int unCrcIn, unsigned char ucByte);
unsigned int crc16_modbus(unsigned char *puchMsg, unsigned char usDataLen);
int least_squares(float *xBuf, float *yBuf, int num, float *K, float *B);
float get_average_float(float *buf, int len);
s32 misc_abs(s32 a);
u8 misc_checkSum_u8(u8 *pBuf, u32 size);
#endif

/*****************************************************END OF FILE*****************************************************/
