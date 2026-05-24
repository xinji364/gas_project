#ifndef __DS1302_H
#define __DS1302_H

#include "ddl.h"
#include "bt.h"
#include "gpio.h"
#include "misc_includes.h"

#define DS1302_RST_PORT GpioPortC
#define DS1302_RST_PIN GpioPin8

#define DS1302_CLK_PORT GpioPortC
#define DS1302_CLK_PIN GpioPin6

#define DS1302_DAT_PORT GpioPortC
#define DS1302_DAT_PIN GpioPin7

// 功能说明
#define DS1302_RST_HIGH() Gpio_SetIO(DS1302_RST_PORT, DS1302_RST_PIN)
#define DS1302_RST_LOW() Gpio_ClrIO(DS1302_RST_PORT, DS1302_RST_PIN)

#define DS1302_CLK_HIGH() Gpio_SetIO(DS1302_CLK_PORT, DS1302_CLK_PIN)
#define DS1302_CLK_LOW() Gpio_ClrIO(DS1302_CLK_PORT, DS1302_CLK_PIN)

// 功能说明

// 功能说明
#define DS1302_IO_IN()                                           \
    do                                                           \
    {                                                            \
        stc_gpio_cfg_t stcGpioCfg;                               \
        DDL_ZERO_STRUCT(stcGpioCfg);                             \
        stcGpioCfg.enDir = GpioDirIn;                            \
        stcGpioCfg.enPu = GpioPuEnable; /* 锟斤拷锟斤拷使锟斤拷 */            \
        stcGpioCfg.enPd = GpioPdDisable;                         \
        Gpio_Init(DS1302_DAT_PORT, DS1302_DAT_PIN, &stcGpioCfg); \
    } while (0)

// 功能说明
#define DS1302_IO_OUT()                                                 \
    do                                                                  \
    {                                                                   \
        stc_gpio_cfg_t stcGpioCfg;                                      \
        DDL_ZERO_STRUCT(stcGpioCfg);                                    \
        stcGpioCfg.enDir = GpioDirOut;                                  \
        stcGpioCfg.enPu = GpioPuDisable;                                \
        stcGpioCfg.enPd = GpioPdDisable;                                \
        Gpio_Init(DS1302_DAT_PORT, DS1302_DAT_PIN, &stcGpioCfg);        \
        Gpio_ClrIO(DS1302_DAT_PORT, DS1302_DAT_PIN); /* 锟斤拷始锟斤拷锟斤拷锟斤拷偷锟狡?*/ \
    } while (0)

// 功能说明
#define DS1302_IO_HIGH() Gpio_SetIO(DS1302_DAT_PORT, DS1302_DAT_PIN)

// 功能说明
#define DS1302_IO_LOW() Gpio_ClrIO(DS1302_DAT_PORT, DS1302_DAT_PIN)

// 功能说明
#define DS1302_IO_READ() Gpio_GetInputIO(DS1302_DAT_PORT, DS1302_DAT_PIN)
		
		
void DS1302_GetDateEx(uint16_t *year, uint8_t *month, uint8_t *day);
void DS1302_GetDate(uint8_t *year, uint8_t *month, uint8_t *day, uint8_t *week);
void DS1302_SetDate(uint8_t year, uint8_t month, uint8_t day, uint8_t week);
void DS1302_Init(void);
void DS1302_WriteByte(uint8_t cmd, uint8_t data);
uint8_t DS1302_ReadByte(uint8_t cmd);
void DS1302_SetTime(uint8_t hour, uint8_t min, uint8_t sec);
void DS1302_GetTime(uint8_t *hour, uint8_t *min, uint8_t *sec);
uint8_t DS1302_Read(void);
void DS1302_get_time(PCALENDAR_T pCal);
#endif

