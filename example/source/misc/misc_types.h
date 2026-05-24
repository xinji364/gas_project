#ifndef __MISC_TYPES_H
#define __MISC_TYPES_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

#define BIO_NULL (0)
#define BIO_OK (0)
#define BIO_ERROR (-1)
#define BIO_TRUE (1)
#define BIO_FALSE (0)
#define BIO_UNUSED(x) ((void)x)

#define BIO_BIT0 ((u32)0x00000001)
#define BIO_BIT1 ((u32)0x00000002)
#define BIO_BIT2 ((u32)0x00000004)
#define BIO_BIT3 ((u32)0x00000008)
#define BIO_BIT4 ((u32)0x00000010)
#define BIO_BIT5 ((u32)0x00000020)
#define BIO_BIT6 ((u32)0x00000040)
#define BIO_BIT7 ((u32)0x00000080)
#define BIO_BIT8 ((u32)0x00000100)
#define BIO_BIT9 ((u32)0x00000200)
#define BIO_BIT10 ((u32)0x00000400)
#define BIO_BIT11 ((u32)0x00000800)
#define BIO_BIT12 ((u32)0x00001000)
#define BIO_BIT13 ((u32)0x00002000)
#define BIO_BIT14 ((u32)0x00004000)
#define BIO_BIT15 ((u32)0x00008000)
#define BIO_BIT16 ((u32)0x00010000)
#define BIO_BIT17 ((u32)0x00020000)
#define BIO_BIT18 ((u32)0x00040000)
#define BIO_BIT19 ((u32)0x00080000)
#define BIO_BIT20 ((u32)0x00100000)
#define BIO_BIT21 ((u32)0x00200000)
#define BIO_BIT22 ((u32)0x00400000)
#define BIO_BIT23 ((u32)0x00800000)
#define BIO_BIT24 ((u32)0x01000000)
#define BIO_BIT25 ((u32)0x02000000)
#define BIO_BIT26 ((u32)0x04000000)
#define BIO_BIT27 ((u32)0x08000000)
#define BIO_BIT28 ((u32)0x10000000)
#define BIO_BIT29 ((u32)0x20000000)
#define BIO_BIT30 ((u32)0x40000000)
#define BIO_BIT31 ((u32)0x80000000)
#define BIO_BITn(x) ((u32)1 << x)

#define BIO_SET_BIT(x, BIT) ((x) |= (BIT))
#define BIO_CLEAR_BIT(x, BIT) ((x) &= ~(BIT))
#define BIO_OR_BIT(x, BIT) ((x) ^= (BIT))
#define BIO_READ_BIT(x, BIT) ((x) & (BIT))

#endif

/*****************************************************END OF FILE*****************************************************/
