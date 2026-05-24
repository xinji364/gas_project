#include "DS1302.h"

void DS1302_Delay(void)
{
    delay10us(1);
}

void DS1302_Init(void)
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg);

    // 功能说明
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    // 功能说明
    stcGpioCfg.enDir = GpioDirOut;
    stcGpioCfg.enDrv = GpioDrvH;
    stcGpioCfg.enPu = GpioPuDisable;
    stcGpioCfg.enPd = GpioPdDisable;

    // 功能说明
    Gpio_Init(DS1302_RST_PORT, DS1302_RST_PIN, &stcGpioCfg);
    Gpio_ClrIO(DS1302_RST_PORT, DS1302_RST_PIN);

    // 功能说明
    Gpio_Init(DS1302_CLK_PORT, DS1302_CLK_PIN, &stcGpioCfg);
    Gpio_ClrIO(DS1302_CLK_PORT, DS1302_CLK_PIN);

    // 功能说明
    Gpio_Init(DS1302_DAT_PORT, DS1302_DAT_PIN, &stcGpioCfg);
    Gpio_ClrIO(DS1302_DAT_PORT, DS1302_DAT_PIN);
}

void DS1302_Write(uint8_t data)
{
    DS1302_IO_OUT();
    for (int i = 0; i < 8; i++)
    {
        if (data & 0x01)
            DS1302_IO_HIGH();
        else
            DS1302_IO_LOW();

        DS1302_CLK_HIGH();
        DS1302_Delay();
        DS1302_CLK_LOW();
        DS1302_Delay();
        data >>= 1;
    }
}

void DS1302_WriteByte(uint8_t cmd, uint8_t data)
{
    DS1302_RST_HIGH();
    DS1302_IO_OUT();
    DS1302_Write(cmd);
    DS1302_Write(data);
    DS1302_RST_LOW();
}

uint8_t DS1302_ReadByte(uint8_t cmd)
{
    uint8_t data;

    DS1302_RST_HIGH();
    DS1302_IO_OUT(); // 功能说明
    DS1302_Write(cmd | 0x01); // 功能说明
    DS1302_IO_IN(); // 功能说明
    data = DS1302_Read();
    DS1302_RST_LOW();

    return data;
}

uint8_t DS1302_Read(void)
{
    uint8_t value = 0;
    for (int i = 0; i < 8; i++)
    {
        if (DS1302_IO_READ())
            value |= (1 << i);

        DS1302_CLK_HIGH();
        DS1302_Delay();
        DS1302_CLK_LOW();
        DS1302_Delay();
    }
    return value;
}

// 功能说明
// uint8_t BCD2DEC(uint8_t bcd)
//{
//     return (bcd >> 4) * 10 + (bcd & 0x0F);
// }

// 功能说明
// uint8_t DEC2BCD(uint8_t dec)
//{
//     return ((dec / 10) << 4) | (dec % 10);
// }

void DS1302_SetTime(uint8_t hour, uint8_t min, uint8_t sec)
{
    DS1302_WriteByte(0x8E, 0x00); // 功能说明
    DS1302_WriteByte(0x80, DEC2BCD(sec));
    DS1302_WriteByte(0x82, DEC2BCD(min));
    DS1302_WriteByte(0x84, DEC2BCD(hour));
    DS1302_WriteByte(0x8E, 0x80); // 功能说明
}

void DS1302_GetTime(uint8_t *hour, uint8_t *min, uint8_t *sec)
{
    *sec = BCD2DEC(DS1302_ReadByte(0x80));
    *min = BCD2DEC(DS1302_ReadByte(0x82));
    *hour = BCD2DEC(DS1302_ReadByte(0x84));
}
void DS1302_SetDate(uint8_t year, uint8_t month, uint8_t day, uint8_t week)
{
    DS1302_WriteByte(0x8E, 0x00); // 功能说明
    DS1302_WriteByte(0x86, DEC2BCD(day)); // 功能说明
    DS1302_WriteByte(0x88, DEC2BCD(month)); // 功能说明
    DS1302_WriteByte(0x8A, DEC2BCD(week)); // 功能说明
    DS1302_WriteByte(0x8C, DEC2BCD(year)); // 功能说明
    DS1302_WriteByte(0x8E, 0x80); // 功能说明
}

void DS1302_GetDate(uint8_t *year, uint8_t *month, uint8_t *day, uint8_t *week)
{
    *day = BCD2DEC(DS1302_ReadByte(0x87));
    *month = BCD2DEC(DS1302_ReadByte(0x89));
    *week = BCD2DEC(DS1302_ReadByte(0x8B));
    *year = BCD2DEC(DS1302_ReadByte(0x8D));
}

void DS1302_get_time(PCALENDAR_T pCal)
{
    pCal->second = BCD2DEC(DS1302_ReadByte(0x80));
    pCal->minute = BCD2DEC(DS1302_ReadByte(0x82));
    pCal->hour = BCD2DEC(DS1302_ReadByte(0x84));
    pCal->week = BCD2DEC(DS1302_ReadByte(0x8B));
    pCal->day = BCD2DEC(DS1302_ReadByte(0x87));
    pCal->month = BCD2DEC(DS1302_ReadByte(0x89));
    pCal->year = BCD2DEC(DS1302_ReadByte(0x8D));
}
void DS1302_GetDateEx(uint16_t *year, uint8_t *month, uint8_t *day)
{
    uint8_t y, m, d, w;

    DS1302_GetDate(&y, &m, &d, &w);

    /* 功能说明 */
    *year  = 2000U + y;
    *month = m;
    *day   = d;
}



