#include "misc_common.h"

/** @fn void misc_str_uppers(char *des, char *src)
 * 功能说明
 * 功能说明
 * 功能说明
 * @return none
 */
void misc_str_uppers(char *des, char *src)
{
	while (*src)
	{
		*des = UPPER(*src);
		des++;
		src++;
	}
}

/** @fn void misc_str_lowers(char *des, char *src)
 * 功能说明
 * 功能说明
 * 功能说明
 * @return none
 */
void misc_str_lowers(char *des, char *src)
{
	while (*src)
	{
		*des = LOWER(*src);
		des++;
		src++;
	}
}

/** @fn misc_str2int(char *str)
 * 功能说明
 * 功能说明
 * 功能说明
 */
s32 misc_str2int(char *str)
{
	// "-123456" "123dcv456" "1561"
	s32 iValue = 0;
	s32 bReserve = 0;
	char *p = (char *)str;
	if ('-' == *p)
	{
		bReserve = 1;
		p++;
	}
	while (*p)
	{
		if (IS_09(*p))
		{
			iValue = iValue * 10 + (*p - '0');
			p++;
		}
		else
		{
			break;
		}
	}
	return bReserve ? -iValue : iValue;
}

/** @fn s32 misc_hex2str(char *pStr, u8 *pHex, u32 unHexLen)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
s32 misc_hex2str(char *pStr, u8 *pHex, u32 unHexLen)
{
	u8 ucTmp = 0;
	u32 i = 0;
	for (i = 0; i < unHexLen; i++)
	{
		if (!pHex || !pStr)
		{
			return 0;
		}
		ucTmp = (pHex[i] & 0xF0) >> 4;
		if (ucTmp < 10)
		{
			ucTmp += '0';
		}
		else
		{
			ucTmp = ucTmp - 10 + 'A';
		}
		*pStr++ = ucTmp;

		ucTmp = (pHex[i] & 0x0F);
		if (ucTmp < 10)
		{
			ucTmp += '0';
		}
		else
		{
			ucTmp = ucTmp - 10 + 'A';
		}
		*pStr++ = ucTmp;
	}
	return (2 * unHexLen);
}
/** @fn s32 misc_str2hex(char *pStr, u8 *pHex, u32 unStrLen)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
s32 misc_str2hex(char *pStr, u8 *pHex, u32 unStrLen)
{
	u8 ucByte = 0;
	u8 ucTmp = 0;
	u32 i = 0;

	for (i = 0; i < unStrLen / 2; i++)
	{
		ucTmp = *pStr++;

		if (ISVALID_HEX(ucTmp))
		{
			ucTmp = CONVERTHEX(ucTmp);
		}
		else
		{
			return i;
		}
		ucByte = (ucTmp << 4);
		ucTmp = *pStr++;
		if (ISVALID_HEX(ucTmp))
		{
			ucTmp = CONVERTHEX(ucTmp);
		}
		else
		{
			return i;
		}
		ucByte += ucTmp;
		pHex[i] = ucByte;
	}
	if (unStrLen % 2)
	{
		ucTmp = *pStr;
		if (ISVALID_HEX(ucTmp))
		{
			ucTmp = CONVERTHEX(ucTmp);
		}
		else
		{
			return i;
		}
		pHex[i++] = (ucTmp << 4); // (ucTmp << 0)
	}
	return i;
}

/** @fn s16 get_average_16(s16 *buf, u16 len)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
s16 get_average_16(s16 *buf, int len)
{
	int i = 0;
	float min = 0, max = 0;
	float sum = 0;
	s16 avr = 0;
	if (!len)
	{
		return 0;
	}
	if (1 == len)
	{
		return buf[0];
	}
	if (2 == len)
	{
		return 0.5f * (buf[0] + buf[1]);
	}
	sum = 0;
	min = max = buf[0];
	for (i = 0; i < len; i++)
	{
		max = max < buf[i] ? buf[i] : max;
		min = min > buf[i] ? buf[i] : min;
		sum += buf[i];
	}
	avr = (s16)((sum - min - max) / (len - 2));
	return avr;
}

/** @fn s32 misc_strcmp(char *s1, char *s2)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
s32 misc_strcmp(char *s1, char *s2)
{
	while (*s1 && *s2)
	{
		if (*s1 != *s2)
		{
			break;
		}
		s1++;
		s2++;
	}
	return *s1 - *s2;
}

/** @fn s32 misc_strcmp_without_lower(char *s1, char *s2)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
s32 misc_strcmp_without_lower(char *s1, char *s2)
{
	register char c1, c2;
	while (*s1 && *s2)
	{
		c1 = UPPER(*s1);
		c2 = UPPER(*s2);
		if (c1 != c2)
		{
			break;
		}
		s1++;
		s2++;
	}
	return *s1 - *s2;
}

/** @fn char *misc_strstr(char *s1, char *s2)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
char *misc_strstr(char *str1, char *str2)
{
	char *s1 = str1;
	char *s2 = str2;
	char *p = s1;
	while (*p)
	{
		s1 = p;
		s2 = str2;
		while (*s1 && *s2 && *s1 == *s2)
		{
			s1++;
			s2++;
		}
		if (0 == *s2)
		{
			return p;
		}
		p++;
	}
	return 0;
}
/** @fn char *misc_strstr_without_lower(char *s1, char *s2)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
char *misc_strstr_without_lower(char *str1, char *str2)
{
	char *s1 = str1;
	char *s2 = str2;
	char *p = s1;
	while (*p)
	{
		s1 = p;
		s2 = str2;
		while (*s1 && *s2 && UPPER(*s1) == UPPER(*s2))
		{
			s1++;
			s2++;
		}
		if (0 == *s2)
		{
			return p;
		}
		p++;
	}
	return 0;
}
/** @fn char *misc_strchr(char *str, char c)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
char *misc_strchr(char *str, char c)
{
	while (*str)
	{
		if (*str == c)
		{
			return str;
		}
		str++;
	}
	return 0;
}
/** @fn char *misc_strcpy(char *des, char *src)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
char *misc_strcpy(char *des, char *src)
{
	char *p = des;
	if (!des || !src)
	{
		return 0;
	}
	while (*src)
	{
		*p++ = *src++;
	}
	*p = 0;
	return des;
}
/** @fn char *misc_strcat(char *str1, char *str2)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
char *misc_strcat(char *str1, char *str2)
{
	char *ret = str1;
	while (*str1)
	{
		str1++;
	}
	while (*str2)
	{
		*str1++ = *str2++;
	}
	*str1 = '\0';
	return ret;
}

/** @fn s32 misc_strlen(char *str)
 * 功能说明
 * 功能说明
 * 功能说明
 */
s32 misc_strlen(char *str)
{
	char *p = str;
	while (*p)
	{
		p++;
	}
	return p - str;
}

/** @fn static unsigned short int crc16_update(unsigned short int unCrcIn, unsigned char ucByte)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
unsigned short int crc16_update(unsigned short int unCrcIn, unsigned char ucByte)
{
	unsigned int uiCrc = unCrcIn;
	unsigned int in = ucByte | 0x100;
	do
	{
		uiCrc <<= 1;
		in <<= 1;
		if (in & 0x100)
		{
			++uiCrc;
		}
		if (uiCrc & 0x10000)
		{
			uiCrc ^= 0x1021;
		}
	} while (!(in & 0x10000));
	return uiCrc & 0xffffu;
}

/*
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
unsigned int crc16_modbus(unsigned char *puchMsg, unsigned char usDataLen)
{

	unsigned int uCRC = 0xffff; // 功能说明

	for (unsigned char num = 0; num < usDataLen; num++)
	{
		uCRC = (*puchMsg++) ^ uCRC; // 功能说明
		for (unsigned char x = 0; x < 8; x++)
		{ // 功能说明
			if (uCRC & 0x0001)
			{ // 功能说明
				uCRC = uCRC >> 1; // 功能说明
				uCRC = uCRC ^ 0xA001; // 功能说明
			}
			else
			{ // 功能说明
				uCRC = uCRC >> 1; // 功能说明
			}
		}
	}
	uCRC = (BYTE0(uCRC) << 8) | BYTE1(uCRC);
	return uCRC; // 功能说明
}

/** @fn int least_squares(float *xBuf, float *yBuf, int num, float *K, float *B)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
int least_squares(float *xBuf, float *yBuf, int num, float *K, float *B)
{
	float xSum, ySum, xAvr, yAvr;
	float m, n;
	float k, b;
	int i;

	if (num <= 1)
		return -1;

	xSum = 0;
	ySum = 0;
	xAvr = 0;
	yAvr = 0;

	for (i = 0; i < num; i++)
	{
		xSum += xBuf[i];
		ySum += yBuf[i];
	}
	xAvr = xSum / num;
	yAvr = ySum / num;

	m = 0;
	n = 0;
	for (i = 0; i < num; i++)
	{
		m += (xBuf[i] - xAvr) * (yBuf[i] - yAvr);
		n += (xBuf[i] - xAvr) * (xBuf[i] - xAvr);
	}
	k = m / n;
	b = yAvr - k * xAvr;

	*K = k;
	*B = b;
	return 0;
}

/** @fn float get_average_float(float *buf, u16 len)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
float get_average_float(float *buf, int len)
{
	int i = 0;
	float min = 0, max = 0;
	float sum = 0;
	if (!len)
	{
		return 0;
	}
	if (1 == len)
	{
		return buf[0];
	}
	if (2 == len)
	{
		return 0.5f * (buf[0] + buf[1]);
	}
	sum = 0;
	min = max = buf[0];
	for (i = 0; i < len; i++)
	{
		max = max < buf[i] ? buf[i] : max;
		min = min > buf[i] ? buf[i] : min;
		sum += buf[i];
	}
	return (sum - min - max) / (len - 2);
}
/** @fn s32 misc_abs(s32 a)
 * 功能说明
 * @return
 */
s32 misc_abs(s32 a)
{
	if (a > 0)
		return a;
	return -a;
}

/** @fn u8 misc_checkSum_u8(u8 *pBuf, u32 size)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
u8 misc_checkSum_u8(u8 *pBuf, u32 size)
{
	u32 i = 0;
	u8 checkSum = 0;
	if (!size)
		return 0;
	for (i = 0; i < size; i++)
	{
		checkSum += pBuf[i];
	}
	return checkSum;
}
/*****************************************************END OF FILE*****************************************************/

