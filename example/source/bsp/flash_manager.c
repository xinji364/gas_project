#include "Flash_Manager.h"
#include <uart_printf.h>
#include <stdbool.h>
#include "ui_string.h"
#include "wdt.h"
#include <stdlib.h>

#define FLASH_GASNAME_DEBUG      0
#define RESTORE_FACTORY_DEBUG    0
#ifndef LIFE_LOG_ENABLE
#define LIFE_LOG_ENABLE 0
#endif
/* 功能说明 */
uint32_t simple_crc32(uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFF;
    for(uint32_t i=0;i<len;i++){
        crc ^= data[i];
        for(uint8_t j=0;j<8;j++){
            if(crc & 1) crc = (crc >> 1) ^ 0xEDB88320;
            else crc >>= 1;
        }
    }
    return crc ^ 0xFFFFFFFF;
}

GasSensor_t g_sensors[CURRENT_SENSOR_COUNT];

 SystemSetting_t g_sys;
static int CurrentSensor_SaveOneForRestore(uint8_t index, GasSensor_t *cfg);

#if FLASH_GASNAME_DEBUG
static uint16_t GasName_SafeLen(const char *name, uint16_t max_len)
{
    uint16_t i;

    if (name == NULL)
        return 0;

    for (i = 0; i < max_len; i++)
    {
        if (name[i] == '\0')
            break;
    }
    return i;
}
#endif

static void GasName_SafeCopy(char *dst, uint16_t dst_size, const char *src, uint16_t src_size)
{
    uint16_t copy_len;
    uint16_t i;
    uint8_t all_ff = 1u;

    if (dst == NULL || dst_size == 0u)
        return;

    if (src == NULL || src_size == 0u)
    {
        memset(dst, 0, dst_size);
        return;
    }

    if (dst == src)
    {
        dst[dst_size - 1u] = '\0';
        return;
    }

    memset(dst, 0, dst_size);

    copy_len = (dst_size < src_size) ? dst_size : src_size;
    memcpy(dst, src, copy_len);
    dst[dst_size - 1u] = '\0';

    for (i = 0; i < copy_len; i++)
    {
        if (((uint8_t)dst[i]) != 0xFFu)
        {
            all_ff = 0u;
            break;
        }
    }

    if (all_ff)
    {
        dst[0] = '\0';
    }
}

static void Debug_PrintGasNameHex(const char *tag, uint8_t ch, const char *name, uint16_t max_len)
{
#if FLASH_GASNAME_DEBUG
    uint16_t len;

    len = GasName_SafeLen(name, max_len);
    PrintfToUart(M0P_UART2, "[GasName] %s ch=%u len=%u str=%s hex=",
                 tag ? tag : "null", (unsigned)(ch + 1u), (unsigned)len, name ? name : "");

    if (name != NULL)
    {
        for (uint16_t i = 0; i < len; i++)
        {
            PrintfToUart(M0P_UART2, "%02X", (unsigned char)name[i]);
            if (i + 1u < len)
                PrintfToUart(M0P_UART2, " ");
        }
    }
    PrintfToUart(M0P_UART2, "\r\n");
#else
    (void)tag;
    (void)ch;
    (void)name;
    (void)max_len;
#endif
}



/********************************************************************
 * 传感器寿命读写（单扇区镜像管理）
 ********************************************************************/
static uint32_t Flash_FindNextAddr(uint32_t baseAddr, uint32_t itemSize, uint16_t maxItemCount)
{
    uint8_t buf[FLASH_PAGE_SIZE];
    uint32_t addr = baseAddr;
    uint16_t count = 0;

    // 功能说明
    while (count < maxItemCount)
    {
        W25QXX_Read(buf, addr, itemSize);

        uint8_t empty = 1;
        for (uint16_t i = 0; i < itemSize; i++)
        {
            if (buf[i] != 0xFF)
            {
                empty = 0;
                break;
            }
        }

        if (empty)
            return addr; // 功能说明

        addr += itemSize;
        count++;
    }

    // 功能说明
    W25QXX_EraseSector(baseAddr);
    return baseAddr;
}

/********************************************************************
 * 功能说明
 * 功能说明
 ********************************************************************/
void Flash_Save_GasName(char *name)
{
    uint32_t addr = Flash_FindNextAddr(FLASH_ADDR_GAS_NAME, GAS_NAME_SIZE, GAS_NAME_COUNT_MAX);
   W25QXX_Write((uint8_t *)name, addr, GAS_NAME_SIZE);
}



/********************************************************************
 * 功能说明
 ********************************************************************/
uint8_t Flash_Read_Last_GasName(uint8_t *outBuf)
{
    uint8_t buf[GAS_NAME_SIZE];
    uint32_t addr = FLASH_ADDR_GAS_NAME;
    uint32_t lastAddr = 0;

    for (uint8_t i = 0; i < GAS_NAME_COUNT_MAX; i++)
    {
        W25QXX_Read(buf, addr, GAS_NAME_SIZE);

        uint8_t empty = 1;
        for (uint8_t j = 0; j < GAS_NAME_SIZE; j++)
        {
            if (buf[j] != 0xFF)
            {
                empty = 0;
                break;
            }
        }

        if (empty)
            break; // 功能说明

        lastAddr = addr;
        addr += GAS_NAME_SIZE;
    }

    if (lastAddr == 0)
        return 0; // 功能说明

    W25QXX_Read(outBuf, lastAddr, GAS_NAME_SIZE);
    return 1;
}


/**
 * 功能说明
 * 功能说明
 */
uint8_t Flash_Read_GasName_ByIndex(uint8_t index, uint8_t *outBuf)
{
    if(index >= GAS_NAME_COUNT_MAX || outBuf == NULL)
        return 0;

    uint32_t addr = FLASH_ADDR_GAS_NAME + index * GAS_NAME_SIZE;
    W25QXX_Read(outBuf, addr, GAS_NAME_SIZE);

    // 功能说明
    uint8_t empty = 1;
    for(uint16_t i=0; i<GAS_NAME_SIZE; i++)
    {
        if(outBuf[i] != 0xFF && outBuf[i] != 0x00)
        {
            empty = 0;
            break;
        }
    }

    return empty ? 0 : 1;
}








/********************************************************************
 * 功能说明
 ********************************************************************/
void Flash_Save_ZeroSet(ZeroSet_t *zero)
{
    W25QXX_EraseSector(FLASH_ADDR_ZERO_SET);
    W25QXX_Write((uint8_t *)zero, FLASH_ADDR_ZERO_SET, sizeof(ZeroSet_t));
}

/********************************************************************
 * 功能说明
 ********************************************************************/
void Flash_Read_ZeroSet(ZeroSet_t *zero)
{
    W25QXX_Read((uint8_t *)zero, FLASH_ADDR_ZERO_SET, sizeof(ZeroSet_t));
}

/********************************************************************
 * 功能说明
 ********************************************************************/
void Flash_Save_Brand(BrandName_t *brand)
{
    W25QXX_EraseSector(FLASH_ADDR_BRAND_NAME);
    W25QXX_Write((uint8_t *)brand, FLASH_ADDR_BRAND_NAME, sizeof(BrandName_t));
}

/********************************************************************
 * 功能说明
 ********************************************************************/
void Flash_Read_Brand(BrandName_t *brand)
{
    W25QXX_Read((uint8_t *)brand, FLASH_ADDR_BRAND_NAME, sizeof(BrandName_t));
}

/********************************************************************
 * 功能说明
 ********************************************************************/
void Flash_Save_Precision(Precision_t *prec)
{
    W25QXX_EraseSector(FLASH_ADDR_PRECISION);
    W25QXX_Write((uint8_t *)prec, FLASH_ADDR_PRECISION, sizeof(Precision_t));
}

/********************************************************************
 * 功能说明
 ********************************************************************/
void Flash_Read_Precision(Precision_t *prec)
{
    W25QXX_Read((uint8_t *)prec, FLASH_ADDR_PRECISION, sizeof(Precision_t));
}

/********************************************************************
 * 功能说明
 ********************************************************************/
void Flash_Save_PowerTime(PowerTime_t *t)
{
    W25QXX_EraseSector(FLASH_ADDR_POWER_TIME);
    W25QXX_Write((uint8_t *)t, FLASH_ADDR_POWER_TIME, sizeof(PowerTime_t));
}

/********************************************************************
 * 功能说明
 ********************************************************************/
void Flash_Read_PowerTime(PowerTime_t *t)
{
    W25QXX_Read((uint8_t *)t, FLASH_ADDR_POWER_TIME, sizeof(PowerTime_t));
}

static bool is_leap_year(uint16_t year)
{
    return ((year % 4U == 0U && year % 100U != 0U) ||
            (year % 400U == 0U));
}

static uint8_t days_in_month(uint16_t year, uint8_t month)
{
    static const uint8_t s_days[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };

    if (month < 1U || month > 12U)
        return 31U;

    if (month == 2U && is_leap_year(year))
        return 29U;

    return s_days[month - 1U];
}

static void date_add_months(uint16_t *year, uint8_t *month, uint8_t *day, uint16_t add_months)
{
    uint32_t total_months;
    uint16_t y;
    uint8_t m;
    uint8_t d;
    uint8_t max_day;

    if (year == NULL || month == NULL || day == NULL)
        return;

    y = *year;
    m = *month;
    d = *day;

    if (m < 1U || m > 12U)
        m = 1U;
    if (d < 1U)
        d = 1U;

    total_months = (uint32_t)y * 12U + (uint32_t)(m - 1U) + (uint32_t)add_months;
    y = (uint16_t)(total_months / 12U);
    m = (uint8_t)(total_months % 12U) + 1U;

    max_day = days_in_month(y, m);
    if (d > max_day)
        d = max_day;

    *year = y;
    *month = m;
    *day = d;
}

void SensorLife_CalcExpiry(SensorLife_t *life)
{
    uint16_t add_months;
    uint16_t expiry_year_tmp;
    uint8_t expiry_month_tmp;
    uint8_t expiry_day_tmp;

    if (life == NULL)
        return;

    expiry_year_tmp  = life->start_year;
    expiry_month_tmp = life->start_month;
    expiry_day_tmp   = life->start_day;

    /* life_year field name is kept, but semantic is half-year count: 1 => 0.5 year */
    add_months = (uint16_t)life->life_year * 6U;
    date_add_months(&expiry_year_tmp, &expiry_month_tmp, &expiry_day_tmp, add_months);

    life->expiry_year  = expiry_year_tmp;
    life->expiry_month = expiry_month_tmp;
    life->expiry_day   = expiry_day_tmp;
}

static volatile uint8_t s_sensor_life_save_busy = 0u;

static int SensorLife_SaveAll_NoLock(const SensorLife_t *life_arr, uint8_t count)
{
    uint8_t i;
    uint32_t write_len;

    if ((life_arr == NULL) || (count == 0u) || (count > 5u))
        return -1;

    write_len = ((uint32_t)count) * SENSOR_LIFE_SIZE;
    if (write_len > (uint32_t)(5u * SENSOR_LIFE_SIZE))
        return -2;

#if LIFE_LOG_ENABLE
    PrintfToUart(M0P_UART2, "[LIFE][SAVE] begin size=%u\r\n", (unsigned)write_len);
    PrintfToUart(M0P_UART2, "[LIFE][SAVE] addr=0x%06lX sector=0x%06lX\r\n",
                 (unsigned long)FLASH_ADDR_SENSOR_LIFE,
                 (unsigned long)FLASH_ADDR_SENSOR_LIFE);
#endif

    Wdt_Feed();
    W25QXX_EraseSector(FLASH_ADDR_SENSOR_LIFE);
    Wdt_Feed();
    W25QXX_Write((uint8_t *)life_arr, FLASH_ADDR_SENSOR_LIFE, write_len);
    Wdt_Feed();
#if LIFE_LOG_ENABLE
    PrintfToUart(M0P_UART2, "[LIFE][SAVE] write ok\r\n");
#endif

    for (i = 0u; i < count; i++)
    {
        SensorLife_t verify;
        memset(&verify, 0, sizeof(verify));
        W25QXX_Read((uint8_t *)&verify, FLASH_ADDR_SENSOR_LIFE_CH(i), sizeof(verify));
        if (memcmp(&verify, &life_arr[i], sizeof(verify)) != 0)
        {
            PrintfToUart(M0P_UART2, "[LIFE][SAVE] verify failed\r\n");
            return -3;
        }
    }

#if LIFE_LOG_ENABLE
    PrintfToUart(M0P_UART2, "[LIFE][SAVE] verify ok\r\n");
#endif
    return 0;
}

static uint8_t SensorLife_SaveLayoutIsValid(void)
{
    uint32_t start = FLASH_ADDR_SENSOR_LIFE;
    uint32_t end = FLASH_ADDR_SENSOR_LIFE + FLASH_SECTOR_SIZE;
    if (SENSOR_LIFE_SIZE > FLASH_SECTOR_SIZE)
        return 0u;
    if ((start & (FLASH_SECTOR_SIZE - 1u)) != 0u)
        return 0u;
    if (end > FLASH_ADDR_SYS_SETTING)
        return 0u;
    return 1u;
}

int Flash_Save_SensorLife_Safe(uint8_t ch, const SensorLife_t *life)
{
    SensorLife_t all_life[5];
    int rc;
    uint8_t i;

    if ((life == NULL) || (ch >= 5u))
        return -1;

    if (!SensorLife_SaveLayoutIsValid())
    {
        PrintfToUart(M0P_UART2, "[LIFE][SAVE] layout invalid\r\n");
        return -2;
    }

    if ((((uint32_t)5u) * SENSOR_LIFE_SIZE) > FLASH_SECTOR_SIZE)
    {
        PrintfToUart(M0P_UART2, "[LIFE][SAVE] slot overflow ch=%u\r\n", (unsigned)ch);
        return -3;
    }

    if (s_sensor_life_save_busy)
    {
        PrintfToUart(M0P_UART2, "[LIFE][SAVE] busy\r\n");
        return -4;
    }
    s_sensor_life_save_busy = 1u;

    for (i = 0u; i < 5u; i++)
    {
        W25QXX_Read((uint8_t *)&all_life[i], FLASH_ADDR_SENSOR_LIFE_CH(i), sizeof(SensorLife_t));
    }
    all_life[ch] = *life;

    rc = SensorLife_SaveAll_NoLock(all_life, 5u);
    s_sensor_life_save_busy = 0u;
    if (rc != 0)
        return -5;
    return 0;
}

int Flash_Save_SensorLife_Multi(const SensorLife_t *life_arr, uint8_t count)
{
    int rc;

    if ((life_arr == NULL) || (count == 0u) || (count > 5u))
        return -1;

    if (!SensorLife_SaveLayoutIsValid())
    {
        PrintfToUart(M0P_UART2, "[LIFE][SAVE] layout invalid\r\n");
        return -2;
    }

    if ((((uint32_t)count) * SENSOR_LIFE_SIZE) > FLASH_SECTOR_SIZE)
        return -3;

    if (s_sensor_life_save_busy)
    {
        PrintfToUart(M0P_UART2, "[LIFE][SAVE] busy\r\n");
        return -4;
    }
    s_sensor_life_save_busy = 1u;

    rc = SensorLife_SaveAll_NoLock(life_arr, count);
    s_sensor_life_save_busy = 0u;
    if (rc != 0)
        return -5;
    return 0;
}


/********************************************************************
 * 功能说明
 ********************************************************************/

void Flash_Save_SensorLife(uint8_t ch, SensorLife_t *life)
{
    (void)Flash_Save_SensorLife_Safe(ch, life);
}

void Flash_Read_SensorLife(uint8_t ch, SensorLife_t *life)
{
    SensorLife_t legacy;

    if (ch >= 5) return;

    W25QXX_Read((uint8_t *)life,
                FLASH_ADDR_SENSOR_LIFE_CH(ch),
                sizeof(SensorLife_t));

    /* 兼容旧版本寿命格式：旧 life_year 语义为“整年” */
    /* NOTE: field name is life_year, semantic is half-year count after migration. */
    legacy = *life;
    legacy.expiry_year  = legacy.start_year + legacy.life_year;
    legacy.expiry_month = legacy.start_month;
    legacy.expiry_day   = legacy.start_day;
    if (legacy.start_month == 2U &&
        legacy.start_day == 29U &&
        !is_leap_year(legacy.expiry_year))
    {
        legacy.expiry_day = 28U;
    }

    if (life->life_year > 0U &&
        life->start_year >= 2000U && life->start_year <= 2099U &&
        life->start_month >= 1U && life->start_month <= 12U &&
        life->start_day >= 1U && life->start_day <= 31U &&
        life->expiry_year == legacy.expiry_year &&
        life->expiry_month == legacy.expiry_month &&
        life->expiry_day == legacy.expiry_day)
    {
        if (life->life_year <= 127U)
            life->life_year = (uint8_t)(life->life_year * 2U);
        else
            life->life_year = 255U;

        SensorLife_CalcExpiry(life);
        Flash_Save_SensorLife(ch, life);
    }
}


int GasSensor_MigrateZeroHide_All(void)
{
    ZeroSet_t   zero;
    GasSensor_t sensor;
    int         ret = 0;

    /* 功能说明 */
    Flash_Read_ZeroSet(&zero);

    /* 功能说明 */
    if (Flash_Is_All_FF((uint8_t *)&zero, sizeof(zero)))
        return 0;

    /* 功能说明 */
    for (uint8_t i = 0; i < CURRENT_SENSOR_COUNT; i++)
    {
        float zh = zero.zero[i] / 1000.0f;

        /* 功能说明 */
        if (CurrentSensor_LoadOne(i, &sensor) != 0)
        {
            ret = -1;
            continue;   /* 鍗曢€氶亾澶辫触涓嶅奖鍝嶅叾瀹冮€氶亾 */
        }

        /* 功能说明 */
        sensor.zero_hide = zh;

        /* 功能说明 */
        if (CurrentSensor_SaveOne(i, &sensor) != 0)
        {
            ret = -2;
            continue;
        }

// 功能说明
           g_sensors[i] = sensor;
    }

    return ret;
}
int GasSensor_MigratePrecision_All(void)
{
    Precision_t prec;
    GasSensor_t sensor;
    int         ret = 0;

    Flash_Read_Precision(&prec);

    /* 功能说明 */
    if (Flash_Is_All_FF((uint8_t *)&prec, sizeof(prec)))
        return 0;

    for (uint8_t i = 0; i < CURRENT_SENSOR_COUNT; i++)
    {
        uint8_t dp = prec.precision[i];

        /* 功能说明 */
        if (dp == 0XFF)
            continue;

        /* 功能说明 */
        if (dp > 5)
            dp = 5;

        if (CurrentSensor_LoadOne(i, &sensor) != 0)
        {
            ret = -1;
            continue;
        }

        sensor.decimal_places = dp;

        if (CurrentSensor_SaveOne(i, &sensor) != 0)
        {
            ret = -2;
            continue;
        }

        g_sensors[i] = sensor;
    }

    return ret;
}
void Param_Migrate_All(void)
{
    GasSensor_MigrateZeroHide_All();
    GasSensor_MigratePrecision_All();

}

/********************************************************************
 * 功能说明
 ********************************************************************/
int SystemSetting_Save(SystemSetting_t *cfg)
{
    if (cfg == NULL)
        return -1;

    cfg->head.magic  = SYS_SETTING_MAGIC;
    cfg->head.version = SYS_SETTING_VERSION;
    cfg->head.length  = sizeof(SystemSetting_t);

    cfg->crc = simple_crc32((uint8_t *)cfg,
                            sizeof(SystemSetting_t) - sizeof(uint32_t));

    W25QXX_EraseSector(FLASH_ADDR_SYS_SETTING);

    W25QXX_Write((uint8_t *)cfg,
                 FLASH_ADDR_SYS_SETTING,
                 sizeof(SystemSetting_t));

    return 0;
}

/********************************************************************
 * 功能说明
 ********************************************************************/
int SystemSetting_Load(SystemSetting_t *cfg)
{
    if (cfg == NULL)
        return -1;

    W25QXX_Read((uint8_t *)cfg,
                FLASH_ADDR_SYS_SETTING,
                sizeof(SystemSetting_t));

    /* 功能说明 */
    if (cfg->head.magic != SYS_SETTING_MAGIC)
        return -2;

    /* 功能说明 */
    if (cfg->head.length != sizeof(SystemSetting_t))
        return -3;

    /* 功能说明 */
    uint32_t crc_calc =
        simple_crc32((uint8_t *)cfg,
                     sizeof(SystemSetting_t) - sizeof(uint32_t));

    if (crc_calc != cfg->crc)
        return -4;

    return 0;
}
void Flash_Save_OptionalSet(OptionalSet_t *opt)
{
    if (opt == NULL) return;

    opt->crc32 = simple_crc32((uint8_t *)opt,
                              sizeof(OptionalSet_t) - sizeof(uint32_t));

    W25QXX_EraseSector(FLASH_ADDR_OPTIONAL_SET);
    W25QXX_Write((uint8_t *)opt,
                 FLASH_ADDR_OPTIONAL_SET,
                 sizeof(OptionalSet_t));
}
int Flash_Read_OptionalSet(OptionalSet_t *opt)
{
    uint32_t crc;

    if (opt == NULL) return -1;

    W25QXX_Read((uint8_t *)opt,
                FLASH_ADDR_OPTIONAL_SET,
                sizeof(OptionalSet_t));

    crc = simple_crc32((uint8_t *)opt,
                       sizeof(OptionalSet_t) - sizeof(uint32_t));

    if (crc != opt->crc32)
    {
        return -2; // 功能说明
    }

    /* 功能说明 */
    opt->lora_enable = opt->lora_enable ? 1 : 0;
    opt->twa_enable  = opt->twa_enable  ? 1 : 0;

    return 0;
}


/********************************************************************
 * 功能说明
 ********************************************************************/
void SystemSetting_SetBacklightMode(BacklightMode_t mode)
{
    SystemSetting_t cfg;

    /* 功能说明 */
    if (SystemSetting_Load(&cfg) != 0)
    {
        SystemSetting_DefaultInit(&cfg);
    }

    if (cfg.backlight_mode == (uint8_t)mode)
        return;

    cfg.backlight_mode = (uint8_t)mode;

    if (SystemSetting_Save(&cfg) == 0)
        g_sys = cfg;
}

int SystemSetting_ResetPasswordsToDefault(void)
{
    SystemSetting_t cfg;
    SystemSetting_t def;
    uint8_t i;

    if (SystemSetting_Load(&cfg) != 0)
    {
        SystemSetting_DefaultInit(&cfg);
    }

    SystemSetting_DefaultInit(&def);

    for (i = 0; i < PASSWORD_COUNT; i++)
    {
        memcpy(cfg.password[i], def.password[i], sizeof(cfg.password[i]));
        cfg.password_valid[i] = def.password_valid[i];
    }

    if (SystemSetting_Save(&cfg) != 0)
        return -1;

    g_sys = cfg;
    return 0;
}

/********************************************************************
 * 功能说明
 ********************************************************************/
void SystemSetting_SetLanguage(Language_t lang)
{
    SystemSetting_t cfg;

    /* 功能说明 */
    if (SystemSetting_Load(&cfg) != 0)
    {
        SystemSetting_DefaultInit(&cfg);
    }

    if (cfg.language == (uint8_t)lang)
        return;

    cfg.language = (uint8_t)lang;

    if (SystemSetting_Save(&cfg) == 0)
        g_sys = cfg;
}


/********************************************************************
 * 功能说明
 ********************************************************************/
void SystemSetting_SetFallAlarmEnable(uint8_t enable)
{
    SystemSetting_t cfg;

    /* 功能说明 */
    if (SystemSetting_Load(&cfg) != 0)
    {
        SystemSetting_DefaultInit(&cfg);
    }

    cfg.fall_alarm_enable = enable ? 1 : 0;

    if (SystemSetting_Save(&cfg) == 0)
        g_sys = cfg;
}


/********************************************************************
 * 功能说明
 ********************************************************************/
void SystemSetting_SetVoiceAlarmEnable(uint8_t enable)
{
    SystemSetting_t cfg;

    /* 功能说明 */
    if (SystemSetting_Load(&cfg) != 0)
    {
        SystemSetting_DefaultInit(&cfg);
    }

    cfg.voice_alarm_enable = enable ? 1 : 0;

    if (SystemSetting_Save(&cfg) == 0)
        g_sys = cfg;
}


/********************************************************************
 * 功能说明
 ********************************************************************/
void SystemSetting_SetTime(uint16_t year, uint8_t month, uint8_t day,
                           uint8_t hour, uint8_t minute, uint8_t second)
{
    SystemSetting_t cfg;

    /* 功能说明 */
    if (SystemSetting_Load(&cfg) != 0)
    {
        SystemSetting_DefaultInit(&cfg);
    }

    cfg.year   = year;
    cfg.month  = month;
    cfg.day    = day;
    cfg.hour   = hour;
    cfg.minute = minute;
    cfg.second = second;

    if (SystemSetting_Save(&cfg) == 0)
        g_sys = cfg;
}


/********************************************************************
 * 功能说明
 ********************************************************************/
void SystemSetting_SetPassword(PasswordIndex_t idx, const uint8_t pwd[4])
{
    SystemSetting_t cfg;

    if (idx >= PASSWORD_COUNT)
        return;

    /* 功能说明 */
    if (SystemSetting_Load(&cfg) != 0)
    {
        SystemSetting_DefaultInit(&cfg);
    }

    memcpy(cfg.password[idx], pwd, 4);
    cfg.password_valid[idx] = 1;

    if (SystemSetting_Save(&cfg) == 0)
        g_sys = cfg;
}
/********************************************************************
 * 功能说明
 ********************************************************************/
static int SystemSetting_IsReasonable(const SystemSetting_t *cfg)
{
    uint8_t i;
    /* 功能说明 */
    if (cfg->backlight_mode > BACKLIGHT_25_SEC_POWER_OFF)
        return 0;

    /* 功能说明 */
    if (cfg->language > LANG_ENGLISH)
        return 0;

    /* 功能说明 */
    if (cfg->fall_alarm_enable > 1)
        return 0;
    if (cfg->voice_alarm_enable > 1)
        return 0;

    /* 功能说明 */
//    if (cfg->year < 2000 || cfg->year > 2100)
//        return 0;
    if (cfg->month < 1 || cfg->month > 12)
        return 0;
    if (cfg->day < 1 || cfg->day > 31)
        return 0;
    if (cfg->hour > 23 || cfg->minute > 59 || cfg->second > 59)
        return 0;

    /* 功能说明 */
    for (i = 0; i < PASSWORD_COUNT; i++)
    {
        if (cfg->password_valid[i] > 1)
            return 0;
    }

    /* 功能说明 */
    for (i = 0; i < PASSWORD_COUNT; i++)
    {
        if (cfg->password_valid[i])
        {
            for (uint8_t j = 0; j < 4; j++)
            {
                if (cfg->password[i][j] > 9)
                    return 0;
            }
        }
    }

    return 1;  /* 鐪嬭捣鏉ュ悎鐞?*/
}

/********************************************************************
 * 功能说明
 ********************************************************************/
void SystemSetting_DefaultInit(SystemSetting_t *cfg)
{
    uint8_t i;

    memset(cfg, 0, sizeof(SystemSetting_t));

    /* 功能说明 */
    cfg->backlight_mode     = BACKLIGHT_15_SEC;
    cfg->fall_alarm_enable  = 1;
    cfg->voice_alarm_enable = 1;
    cfg->language           = LANG_CHINESE;

    /* 功能说明 */
    cfg->year   = 2026;
    cfg->month  = 1;
    cfg->day    = 1;
    cfg->hour   = 19;
    cfg->minute = 0;
    cfg->second = 0;

    /* 功能说明 */
    for (i = 0; i < PASSWORD_COUNT; i++)
    {
        cfg->password_valid[i] = 0;
    }

    /* =========================================================
     * 功能说明
     * 功能说明
     * 功能说明
     * 功能说明
     * ========================================================= */

    /* 功能说明 */
    cfg->password[PASSWORD_NORMAL_MENU][0] = 1;
    cfg->password[PASSWORD_NORMAL_MENU][1] = 0;
    cfg->password[PASSWORD_NORMAL_MENU][2] = 0;
    cfg->password[PASSWORD_NORMAL_MENU][3] = 0;
    cfg->password_valid[PASSWORD_NORMAL_MENU] = 1;

    /* 功能说明 */
    cfg->password[PASSWORD_ADV_MENU][0] = 1;
    cfg->password[PASSWORD_ADV_MENU][1] = 1;
    cfg->password[PASSWORD_ADV_MENU][2] = 0;
    cfg->password[PASSWORD_ADV_MENU][3] = 0;
    cfg->password_valid[PASSWORD_ADV_MENU] = 1;

    /* 功能说明 */

    /* 功能说明 */
    cfg->password[PASSWORD_FACTORY][0] = 1;
    cfg->password[PASSWORD_FACTORY][1] = 1;
    cfg->password[PASSWORD_FACTORY][2] = 1;
    cfg->password[PASSWORD_FACTORY][3] = 1;
    cfg->password_valid[PASSWORD_FACTORY] = 1;

    /* 功能说明 */
    cfg->password[PASSWORD_WORK_MODE][0] = 1;
    cfg->password[PASSWORD_WORK_MODE][1] = 2;
    cfg->password[PASSWORD_WORK_MODE][2] = 1;
    cfg->password[PASSWORD_WORK_MODE][3] = 1;
    cfg->password_valid[PASSWORD_WORK_MODE] = 1;

    /* 功能说明 */
}
/********************************************************************
 * 功能说明
 ********************************************************************/
void SystemSetting_Init(SystemSetting_t *cfg)
{
    int ret;

    /* 功能说明 */
    ret = SystemSetting_Load(cfg);

    if (ret == 0)
    {
        /* 功能说明 */
        if (SystemSetting_IsReasonable(cfg))
        {
            /* 功能说明 */
            return;
        }
    }

    /* 功能说明 */
    SystemSetting_DefaultInit(cfg);

// 功能说明
//    SystemSetting_Save(cfg);
		 
		
		
		
}

// 功能说明

		int Factory_SaveOne(uint8_t index, GasSensor_Factory_t *cfg)
		{
				if (index >= FACTORY_SENSOR_COUNT || !cfg)
						return -1;

                GasName_SafeCopy(cfg->gas_name, GAS_NAME_SIZE, cfg->gas_name, GAS_NAME_SIZE);
                Debug_PrintGasNameHex("factory save before", index, cfg->gas_name, GAS_NAME_SIZE);

				cfg->head.magic   = GAS_SENSOR_MAGIC;
				cfg->head.version = GAS_SENSOR_VERSION;
				cfg->head.length  = sizeof(GasSensor_Factory_t);

				cfg->crc = simple_crc32((uint8_t *)cfg,
																sizeof(GasSensor_Factory_t) - sizeof(uint32_t));

				uint32_t addr = FACTORY_CH_ADDR(index);

				W25QXX_EraseSector(addr);
				W25QXX_Write((uint8_t *)cfg, addr, sizeof(GasSensor_Factory_t));

                Debug_PrintGasNameHex("factory save after", index, cfg->gas_name, GAS_NAME_SIZE);

				return 0;
		}

		int Factory_LoadOne(uint8_t index, GasSensor_Factory_t *cfg)
		{
				if (index >= FACTORY_SENSOR_COUNT || !cfg)
						return -1;

				uint32_t addr = FACTORY_CH_ADDR(index);
#if FLASH_GASNAME_DEBUG
    PrintfToUart(M0P_UART2, "[FactoryAddr] load ch=%u display=%u addr=0x%06lX\r\n",
                 (unsigned)index, (unsigned)(index + 1u), (unsigned long)addr);
#endif

				W25QXX_Read((uint8_t *)cfg, addr, sizeof(GasSensor_Factory_t));

				if (cfg->head.magic != GAS_SENSOR_MAGIC)
						return -2;

				if (cfg->head.length != sizeof(GasSensor_Factory_t))
						return -3;

				uint32_t crc = simple_crc32((uint8_t *)cfg,	sizeof(GasSensor_Factory_t) - sizeof(uint32_t));
				if (crc != cfg->crc)
						return -4;

                GasName_SafeCopy(cfg->gas_name, GAS_NAME_SIZE, cfg->gas_name, GAS_NAME_SIZE);
                Debug_PrintGasNameHex("factory load", index, cfg->gas_name, GAS_NAME_SIZE);

				return 0;
		}
		void GasSensor_SaveFactory(uint8_t ch)
		{
				GasSensor_Factory_t fac;

				if (ch >= CURRENT_SENSOR_COUNT)
						return;

				memset(&fac, 0, sizeof(fac));

				/* 功能说明 */
				GasName_SafeCopy(fac.gas_name, GAS_NAME_SIZE, g_sensors[ch].gas_name, GAS_NAME_SIZE);

				fac.unit           = g_sensors[ch].unit;
				fac.range          = g_sensors[ch].range;
				fac.decimal_places = g_sensors[ch].decimal_places;
				fac.flag_updown    = g_sensors[ch].flag_updown;

				/* 功能说明 */
				fac.high_alarm = g_sensors[ch].high_alarm;
				fac.low_alarm  = g_sensors[ch].low_alarm;
				fac.twa        = g_sensors[ch].twa;
				fac.stel       = g_sensors[ch].stel;

                /* 功能说明 */
				fac.work_enable    = g_sensors[ch].work_enable;
				fac.alarm_enable   = g_sensors[ch].alarm_enable;
				fac.channel_enable = g_sensors[ch].channel_enable;

				Factory_SaveOne(ch, &fac);
		}

				 int GasSensor_RestoreFactory(uint8_t ch)
		{
				GasSensor_Factory_t fac;
				GasSensor_t cur;
                GasSensor_t verify;
                int factory_ret;
                int current_before_ret;
                int current_save_ret;
                int verify_ret;

				if (ch >= CURRENT_SENSOR_COUNT)
						return -1;

                factory_ret = Factory_LoadOne(ch, &fac);
                if (factory_ret != 0)
                {
#if RESTORE_FACTORY_DEBUG
                PrintfToUart(M0P_UART2,
                             "[RestoreOne] ch=%u display=%u factory_load_ret=%d\r\n",
                             (unsigned)ch, (unsigned)(ch + 1u), factory_ret);
#endif
                return -2;
            }
#if RESTORE_FACTORY_DEBUG
            PrintfToUart(M0P_UART2,
                         "[RestoreOne] ch=%u display=%u factory_load_ret=%d factory_gas=%s\r\n",
                         (unsigned)ch, (unsigned)(ch + 1u), factory_ret, fac.gas_name);
#endif
                Debug_PrintGasNameHex("restore factory", ch, fac.gas_name, GAS_NAME_SIZE);

                current_before_ret = CurrentSensor_LoadOne(ch, &cur);
				if (current_before_ret != 0)
                {
                    /* 当前传感器区损坏时，允许直接用运行态模板恢复，避免恢复出厂失败 */
                    cur = g_sensors[ch];
#if RESTORE_FACTORY_DEBUG
                    PrintfToUart(M0P_UART2,
                                 "[RestoreOne] current load failed, use runtime template ch=%u display=%u ret=%d\r\n",
                                 (unsigned)ch, (unsigned)(ch + 1u), current_before_ret);
#endif
                }
                else
                {
#if RESTORE_FACTORY_DEBUG
                    PrintfToUart(M0P_UART2,
                                 "[RestoreOne] ch=%u display=%u current_before_ret=%d current_before_gas=%s\r\n",
                                 (unsigned)ch, (unsigned)(ch + 1u), current_before_ret, cur.gas_name);
#endif
                    Debug_PrintGasNameHex("restore current before", ch, cur.gas_name, GAS_NAME_SIZE);
                }

				/* 功能说明 */
                Debug_PrintGasNameHex("restore factory src", ch, fac.gas_name, GAS_NAME_SIZE);
				GasName_SafeCopy(cur.gas_name, GAS_NAME_SIZE, fac.gas_name, GAS_NAME_SIZE);
                Debug_PrintGasNameHex("restore current before save", ch, cur.gas_name, GAS_NAME_SIZE);

				cur.unit           = fac.unit;
				cur.range          = fac.range;
				cur.decimal_places = fac.decimal_places;
				cur.flag_updown    = fac.flag_updown;

				/* 功能说明 */
				cur.high_alarm = fac.high_alarm;
				cur.low_alarm  = fac.low_alarm;
				cur.twa        = fac.twa;
				cur.stel       = fac.stel;

                /* 功能说明 */
				cur.work_enable    = fac.work_enable;
				cur.alarm_enable   = fac.alarm_enable;
				cur.channel_enable = fac.channel_enable;

				/* 功能说明 */
				current_save_ret = CurrentSensor_SaveOneForRestore(ch, &cur);
                if (current_save_ret != 0)
                {
#if RESTORE_FACTORY_DEBUG
                    PrintfToUart(M0P_UART2,
                                 "[RestoreOne] current save failed ch=%u display=%u ret=%d\r\n",
                                 (unsigned)ch, (unsigned)(ch + 1u), current_save_ret);
#endif
                    return -4;
                }
#if RESTORE_FACTORY_DEBUG
                PrintfToUart(M0P_UART2,
                             "[RestoreOne] ch=%u display=%u current_save_ret=%d save_gas=%s\r\n",
                             (unsigned)ch, (unsigned)(ch + 1u), current_save_ret, cur.gas_name);
#endif
                Debug_PrintGasNameHex("restore current save", ch, cur.gas_name, GAS_NAME_SIZE);

				/* 功能说明 */
				g_sensors[ch] = cur;
                GasName_SafeCopy(g_sensors[ch].gas_name, GAS_NAME_SIZE, cur.gas_name, GAS_NAME_SIZE);
                Debug_PrintGasNameHex("restore current saved", ch, g_sensors[ch].gas_name, GAS_NAME_SIZE);

                verify_ret = CurrentSensor_LoadOne(ch, &verify);
                if (verify_ret == 0)
                {
#if RESTORE_FACTORY_DEBUG
                    PrintfToUart(M0P_UART2,
                                 "[RestoreOne] ch=%u display=%u verify_load_ret=%d verify_gas=%s\r\n",
                                 (unsigned)ch, (unsigned)(ch + 1u), verify_ret, verify.gas_name);
#endif
                    Debug_PrintGasNameHex("restore verify", ch, verify.gas_name, GAS_NAME_SIZE);
                    g_sensors[ch] = verify;
                    GasName_SafeCopy(g_sensors[ch].gas_name, GAS_NAME_SIZE, verify.gas_name, GAS_NAME_SIZE);
                }
                else
                {
#if RESTORE_FACTORY_DEBUG
                    PrintfToUart(M0P_UART2,
                                 "[RestoreOne] ch=%u display=%u verify_load_ret=%d\r\n",
                                 (unsigned)ch, (unsigned)(ch + 1u), verify_ret);
#endif
                    return -5;
                }

				return 0;
		}

		



/* 功能说明 */
int CurrentSensor_Init(void)
{
    // 功能说明
    return 0;
}



//--------------------------------------------
// 功能说明
//int CurrentSensor_SaveOne(uint8_t index, GasSensor_t *cfg)
//{
//    if(index >= CURRENT_SENSOR_COUNT || !cfg) return -1;

// 功能说明
//    cfg->crc = simple_crc32((uint8_t*)cfg, sizeof(GasSensor_t) - 4);

// 功能说明
//    uint32_t addr = CURRENT_SENSOR_ADDR + index * SECTOR_SIZE;

// 功能说明

// 功能说明
//    W25QXX_Write((uint8_t*)cfg, addr, sizeof(GasSensor_t));

//    return 0;
//}
static int CurrentSensor_SaveOneInternal(uint8_t index, GasSensor_t *cfg, uint8_t skip_value_check)
{
    if (index >= CURRENT_SENSOR_COUNT || !cfg)
        return -1;

    GasName_SafeCopy(cfg->gas_name, GAS_NAME_SIZE, cfg->gas_name, GAS_NAME_SIZE);
    Debug_PrintGasNameHex("current save before", index, cfg->gas_name, GAS_NAME_SIZE);

    if (!skip_value_check)
    {
        if (cfg->range <= 0.0f)
        {
#if RESTORE_FACTORY_DEBUG
            PrintfToUart(M0P_UART2,
                         "[CurrentSaveFail] ch=%u display=%u reason=range_le_zero ret=-5 "
                         "range=%.3f decimal=%u flag=%u high=%.3f low=%.3f twa=%.3f stel=%.3f "
                         "work=%u alarm=%u channel=%u\r\n",
                         (unsigned)index, (unsigned)(index + 1u),
                         cfg->range, cfg->decimal_places, cfg->flag_updown,
                         cfg->high_alarm, cfg->low_alarm, cfg->twa, cfg->stel,
                         cfg->work_enable, cfg->alarm_enable, cfg->channel_enable);
#endif
            Debug_PrintGasNameHex("current save fail gas", index, cfg->gas_name, GAS_NAME_SIZE);
            return -5;
        }
        if (cfg->low_alarm >= cfg->range)
            return -6;
        if (cfg->high_alarm >= cfg->range)
            return -7;
    }

    /* 功能说明 */
    cfg->head.magic  = GAS_SENSOR_MAGIC;
    cfg->head.version = GAS_SENSOR_VERSION;
    cfg->head.length  = sizeof(GasSensor_t);

    /* 功能说明 */
    cfg->crc = simple_crc32((uint8_t *)cfg,
                            sizeof(GasSensor_t) - sizeof(uint32_t));

    /* 功能说明 */
    uint32_t addr = CURRENT_SENSOR_ADDR + index * SECTOR_SIZE;
#if FLASH_GASNAME_DEBUG
    PrintfToUart(M0P_UART2, "[CurrentAddr] save ch=%u display=%u addr=0x%06lX\r\n",
                 (unsigned)index, (unsigned)(index + 1u), (unsigned long)addr);
#endif

    /* 功能说明 */
    W25QXX_EraseSector(addr);
    W25QXX_Write((uint8_t *)cfg, addr, sizeof(GasSensor_t));

    Debug_PrintGasNameHex("current save after", index, cfg->gas_name, GAS_NAME_SIZE);

    {
        GasSensor_t verify;
        int verify_ret = CurrentSensor_LoadOne(index, &verify);
        if (verify_ret != 0)
        {
#if RESTORE_FACTORY_DEBUG
            PrintfToUart(M0P_UART2,
                         "[CurrentSaveFail] ch=%u display=%u reason=verify_load_failed ret=%d\r\n",
                         (unsigned)index, (unsigned)(index + 1u), verify_ret);
#endif
            return -8;
        }
        Debug_PrintGasNameHex("current save verify", index, verify.gas_name, GAS_NAME_SIZE);
    }

    return 0;
}

int CurrentSensor_SaveOne(uint8_t index, GasSensor_t *cfg)
{
    return CurrentSensor_SaveOneInternal(index, cfg, 0u);
}

static int CurrentSensor_SaveOneForRestore(uint8_t index, GasSensor_t *cfg)
{
    return CurrentSensor_SaveOneInternal(index, cfg, 1u);
}

//--------------------------------------------
// 功能说明
//--------------------------------------------
int CurrentSensor_LoadOne(uint8_t index, GasSensor_t *cfg)
{
    if (index >= CURRENT_SENSOR_COUNT || !cfg)
        return -1;

    uint32_t addr = CURRENT_SENSOR_ADDR + index * SECTOR_SIZE;
#if FLASH_GASNAME_DEBUG
    PrintfToUart(M0P_UART2, "[CurrentAddr] load ch=%u display=%u addr=0x%06lX\r\n",
                 (unsigned)index, (unsigned)(index + 1u), (unsigned long)addr);
#endif

    W25QXX_Read((uint8_t *)cfg, addr, sizeof(GasSensor_t));

    /* 功能说明 */
    if (cfg->head.magic != GAS_SENSOR_MAGIC)
    {
#if FLASH_GASNAME_DEBUG
        PrintfToUart(M0P_UART2, "[GasName] fallback default ch=%u reason=invalid_header\r\n",
                     (unsigned)(index + 1u));
#endif
        return -2;
    }

    /* 功能说明 */
    if (cfg->head.length != sizeof(GasSensor_t))
    {
#if FLASH_GASNAME_DEBUG
        PrintfToUart(M0P_UART2, "[GasName] fallback default ch=%u reason=invalid_length\r\n",
                     (unsigned)(index + 1u));
#endif
        return -3;
    }

    /* 功能说明 */
    uint32_t crc = simple_crc32((uint8_t *)cfg,
                                sizeof(GasSensor_t) - sizeof(uint32_t));
    if (crc != cfg->crc)
    {
#if FLASH_GASNAME_DEBUG
        PrintfToUart(M0P_UART2, "[GasName] fallback default ch=%u reason=crc_error\r\n",
                     (unsigned)(index + 1u));
#endif
        return -4;
    }

    GasName_SafeCopy(cfg->gas_name, GAS_NAME_SIZE, cfg->gas_name, GAS_NAME_SIZE);
    Debug_PrintGasNameHex("current load", index, cfg->gas_name, GAS_NAME_SIZE);

    return 0;
}

int CurrentSensor_UpdateField(uint8_t index, float vzero, float sensitivity) 
{
    GasSensor_t cfg;
    if(CurrentSensor_LoadOne(index, &cfg) != 0) return -1;

    // 功能说明
    cfg.vzero = vzero;
    cfg.sensitivity = sensitivity;

    return CurrentSensor_SaveOne(index, &cfg);
}



int GasSensor_SetUnit(uint8_t index, uint8_t unit)
{
    GasSensor_t sensor;

    if (index >= CURRENT_SENSOR_COUNT) return -1;
    if (CurrentSensor_LoadOne(index, &sensor) != 0) return -2;

    sensor.unit = unit;

    if (CurrentSensor_SaveOne(index, &sensor) != 0) return -3;

    g_sensors[index] = sensor;
    return 0;
}

int GasSensor_SetRange(uint8_t index, float range)
{
    GasSensor_t sensor;

    if (index >= CURRENT_SENSOR_COUNT) return -1;
    if (CurrentSensor_LoadOne(index, &sensor) != 0) return -2;

    sensor.range = range;

    if (CurrentSensor_SaveOne(index, &sensor) != 0) return -3;

    g_sensors[index] = sensor;
    return 0;
}

int GasSensor_SetHighAlarm(uint8_t index, float high_alarm)
{
    GasSensor_t sensor;

    if (index >= CURRENT_SENSOR_COUNT) return -1;
    if (CurrentSensor_LoadOne(index, &sensor) != 0) return -2;

    sensor.high_alarm = high_alarm;

    if (CurrentSensor_SaveOne(index, &sensor) != 0) return -3;

    g_sensors[index] = sensor;
    return 0;
}
int GasSensor_SetDecimalPlaces(uint8_t index, uint8_t decimal_places)
{
    GasSensor_t sensor;

    if (index >= CURRENT_SENSOR_COUNT) return -1;
    if (decimal_places > 4) return -4; // 功能说明

    if (CurrentSensor_LoadOne(index, &sensor) != 0) return -2;

    sensor.decimal_places = decimal_places;

    if (CurrentSensor_SaveOne(index, &sensor) != 0) return -3;

    g_sensors[index] = sensor;
    return 0;
}


int GasSensor_SetLowAlarm(uint8_t index, float low_alarm)
{
    GasSensor_t sensor;

    if (index >= CURRENT_SENSOR_COUNT) return -1;
    if (CurrentSensor_LoadOne(index, &sensor) != 0) return -2;

    sensor.low_alarm = low_alarm;

    if (CurrentSensor_SaveOne(index, &sensor) != 0) return -3;

    g_sensors[index] = sensor;
    return 0;
}

int GasSensor_SetTWA(uint8_t index, float twa)
{
    GasSensor_t sensor;

    if (index >= CURRENT_SENSOR_COUNT) return -1;
    if (CurrentSensor_LoadOne(index, &sensor) != 0) return -2;

    sensor.twa = twa;

    if (CurrentSensor_SaveOne(index, &sensor) != 0) return -3;

    g_sensors[index] = sensor;
    return 0;
}

int GasSensor_SetSTEL(uint8_t index, float stel)
{
    GasSensor_t sensor;

    if (index >= CURRENT_SENSOR_COUNT) return -1;
    if (CurrentSensor_LoadOne(index, &sensor) != 0) return -2;

    sensor.stel = stel;

    if (CurrentSensor_SaveOne(index, &sensor) != 0) return -3;

    g_sensors[index] = sensor;
    return 0;
}

int GasSensor_SetWorkEnable(uint8_t index, uint8_t enable)
{
    GasSensor_t sensor;

    if (index >= CURRENT_SENSOR_COUNT) return -1;
    if (CurrentSensor_LoadOne(index, &sensor) != 0) return -2;

    sensor.work_enable = enable ? 1 : 0;

    if (CurrentSensor_SaveOne(index, &sensor) != 0) return -3;

    g_sensors[index] = sensor;
    return 0;
}

int GasSensor_SetAlarmEnable(uint8_t index, uint8_t enable)
{
    GasSensor_t sensor;

    if (index >= CURRENT_SENSOR_COUNT) return -1;
    if (CurrentSensor_LoadOne(index, &sensor) != 0) return -2;

    sensor.alarm_enable = enable ? 1 : 0;

    if (CurrentSensor_SaveOne(index, &sensor) != 0) return -3;

    g_sensors[index] = sensor;
    return 0;
}

int GasSensor_SetChannelEnable(uint8_t index, uint8_t enable)
{
    GasSensor_t sensor;

    if (index >= CURRENT_SENSOR_COUNT) return -1;
    if (CurrentSensor_LoadOne(index, &sensor) != 0) return -2;

    sensor.channel_enable = enable ? 1 : 0;

    if (CurrentSensor_SaveOne(index, &sensor) != 0) return -3;

    g_sensors[index] = sensor;
    return 0;
}
int gas_sensor_set_vref_all_same(float vref)
{
    if (vref < 1.0f || vref > 5.0f) return -1;

    for (uint8_t ch = 0; ch < CURRENT_SENSOR_COUNT; ch++)
    {
        GasSensor_t sensor;

        if (CurrentSensor_LoadOne(ch, &sensor) != 0) return -(100 + (int)ch);

        sensor.vref = vref;

        if (CurrentSensor_SaveOne(ch, &sensor) != 0) return -(200 + (int)ch);

        g_sensors[ch] = sensor;
    }

    return 0;
}

static AlarmMeta_t g_alarm_meta;

/* 功能说明 */

// 功能说明
uint8_t Flash_Is_All_FF(uint8_t *buf, uint16_t len)
{
    for(uint16_t i = 0; i < len; i++)
    {
        if(buf[i] != 0xFF)
            return 0; // 功能说明
				}
    return 1; // 功能说明
}
				
				
				
static uint32_t AlarmMeta_CalcCrc(const AlarmMeta_t *m)
{
    return simple_crc32((uint8_t*)m, sizeof(AlarmMeta_t) - 4);
}

static void AlarmMeta_Default(AlarmMeta_t *m)
{
    memset(m, 0, sizeof(*m));
    m->magic  = ALARM_META_MAGIC;
    m->epoch  = 1;
    m->head   = 0;
    m->log_id = 0;
    m->count  = 0;
    m->crc    = AlarmMeta_CalcCrc(m);
}

static int AlarmMeta_Load(AlarmMeta_t *m)
{
    Wdt_Feed();
    W25QXX_Read((uint8_t*)m, ALARM_META_ADDR, sizeof(*m));
    Wdt_Feed();

    if (Flash_Is_All_FF((uint8_t*)m, sizeof(*m)))
        return -1;

    if (m->magic != ALARM_META_MAGIC)
        return -2;

    if (AlarmMeta_CalcCrc(m) != m->crc)
        return -3;

    if (m->head >= ALARM_MAX_COUNT)
        return -4;


    return 0;
}
static void AlarmMeta_Save(const AlarmMeta_t *m)
{
    static uint8_t meta_erased = 0;

    AlarmMeta_t tmp = *m;
    tmp.crc = AlarmMeta_CalcCrc(&tmp);

    Wdt_Feed();
    if (!meta_erased)
    {
        W25QXX_EraseSector(ALARM_META_ADDR);
        meta_erased = 1;
        Wdt_Feed();
    }

    W25QXX_Write((uint8_t*)&tmp, ALARM_META_ADDR, sizeof(tmp));
    Wdt_Feed();
}


static uint32_t Alarm_DataAddr(uint32_t index)
{
    return ALARM_DATA_ADDR + index * sizeof(AlarmRecord);
}
static void Alarm_RecoverFromData(void)
{
    uint32_t best_epoch = 0;
    uint32_t best_logid = 0;
    uint32_t best_idx   = 0;
    uint32_t cnt        = 0;

    Wdt_Feed();

    for (uint32_t i = 0; i < ALARM_MAX_COUNT; i++)
    {
        AlarmRecord rec;
        if ((i & 0x3Fu) == 0u)
        {
            Wdt_Feed();
        }
        W25QXX_Read((uint8_t*)&rec, Alarm_DataAddr(i), sizeof(rec));

        if (Flash_Is_All_FF((uint8_t*)&rec, sizeof(rec)))
            continue;
        if (rec.valid != 1)
            continue;
        if (simple_crc32((uint8_t*)&rec, sizeof(rec) - 4) != rec.crc)
            continue;

        /* 功能说明 */
        if (rec.epoch > best_epoch)
        {
            best_epoch = rec.epoch;
            best_logid = rec.log_id;
            best_idx   = i;
            cnt = 1;
        }
        else if (rec.epoch == best_epoch)
        {
            cnt++;
            if (rec.log_id > best_logid)
            {
                best_logid = rec.log_id;
                best_idx   = i;
            }
        }
    }

    AlarmMeta_Default(&g_alarm_meta);
    g_alarm_meta.epoch  = (best_epoch == 0) ? 1 : best_epoch;
    g_alarm_meta.log_id = best_logid;
    g_alarm_meta.count  = (cnt > ALARM_MAX_COUNT) ? ALARM_MAX_COUNT : cnt;
    g_alarm_meta.head   = (best_idx + 1) % ALARM_MAX_COUNT;

    Wdt_Feed();
    AlarmMeta_Save(&g_alarm_meta);
    Wdt_Feed();
}

int Alarm_Information_Init(void)
{
    int ret = AlarmMeta_Load(&g_alarm_meta);
    if (ret == 0)
        return 0;

    /* 功能说明 */
    Alarm_RecoverFromData();
    return 0;
}




static uint32_t Alarm_SectorBase(uint32_t addr)
{
    return addr & ~(FLASH_SECTOR_SIZE - 1);
}
static int Alarm_ReadByIndex(uint32_t idx, AlarmRecord *out)
{
    uint32_t addr = Alarm_DataAddr(idx);
    W25QXX_Read((uint8_t*)out, addr, sizeof(*out));

    if (Flash_Is_All_FF((uint8_t*)out, sizeof(*out)))
        return -1;

    if (out->valid != 1)
        return -2;

    if (out->epoch != g_alarm_meta.epoch)
        return -3;

    if (simple_crc32((uint8_t*)out, sizeof(*out) - 4) != out->crc)
        return -4;

    return 0;
}
/* 功能说明 */
int Alarm_Push(uint8_t sensor_id,
               uint8_t alarm_type,
               float value,
               uint16_t year, uint8_t month, uint8_t day,
               uint8_t hour, uint8_t minute, uint8_t second)
{
    AlarmRecord rec;
    memset(&rec, 0, sizeof(rec));

    /* 功能说明 */
    rec.log_id     = ++g_alarm_meta.log_id;
    rec.epoch      = g_alarm_meta.epoch;
    rec.year       = year;
    rec.month      = month;
    rec.day        = day;
    rec.hour       = hour;
    rec.minute     = minute;
    rec.second     = second;
    rec.sensor_id  = sensor_id;
    rec.alarm_type = alarm_type;
    rec.value      = value;
    rec.valid      = 1;
    rec.crc        = simple_crc32((uint8_t*)&rec, sizeof(rec) - 4);

    /* 功能说明 */
    uint32_t index = g_alarm_meta.head;
    uint32_t addr  = Alarm_DataAddr(index);

    /* 功能说明 */
    if ((index % ALARM_SLOTS_PER_SECTOR) == 0)
    {
        W25QXX_EraseSector(Alarm_SectorBase(addr));
    }

    /* 功能说明 */
    W25QXX_Write((uint8_t*)&rec, addr, sizeof(rec));

    /* 功能说明 */
    g_alarm_meta.head = (g_alarm_meta.head + 1) % ALARM_MAX_COUNT;

    if (g_alarm_meta.count < ALARM_MAX_COUNT)
        g_alarm_meta.count++;
    else
    {
        /* 功能说明 */
        g_alarm_meta.count = ALARM_MAX_COUNT;
    }

    /* 功能说明 */
    AlarmMeta_Save(&g_alarm_meta);

    return 0;
}

uint32_t Alarm_GetCount(void)
{
    return g_alarm_meta.count;
}


/* 功能说明 */
int Alarm_ReadByOrder(uint32_t order, AlarmRecord *out)
{
    if (!out) return -1;
    if (order >= g_alarm_meta.count) return -2;

    /* 功能说明 */
    int32_t idx = (int32_t)g_alarm_meta.head - 1 - (int32_t)order;
    while (idx < 0) idx += (int32_t)ALARM_MAX_COUNT;

    /* 功能说明 */
    for (uint32_t n = 0; n < g_alarm_meta.count; n++)
    {
        uint32_t uidx = (uint32_t)idx;
        AlarmRecord rec;
        if (Alarm_ReadByIndex(uidx, &rec) == 0)
        {
            *out = rec;
            return 0;
        }

        idx--;
        if (idx < 0) idx += (int32_t)ALARM_MAX_COUNT;
    }

    return -3;
}

int Alarm_DeleteByOrder(uint32_t order)
{
    if (order >= g_alarm_meta.count)
        return -1;

    /* 功能说明 */
    int32_t idx = (int32_t)g_alarm_meta.head - 1 - (int32_t)order;
    while (idx < 0) idx += (int32_t)ALARM_MAX_COUNT;

    for (uint32_t n = 0; n < g_alarm_meta.count; n++)
    {
        uint32_t uidx = (uint32_t)idx;
        AlarmRecord rec;
        if (Alarm_ReadByIndex(uidx, &rec) == 0)
        {
            /* 功能说明 */
            uint8_t v = 0;
            uint32_t addr = Alarm_DataAddr(uidx) + (uint32_t)offsetof(AlarmRecord, valid);
            W25QXX_Write(&v, addr, 1);

            if (g_alarm_meta.count > 0)
                g_alarm_meta.count--;

            AlarmMeta_Save(&g_alarm_meta);
            return 0;
        }

        idx--;
        if (idx < 0) idx += (int32_t)ALARM_MAX_COUNT;
    }

    return -2;
}

int Alarm_ClearAll(void)
{
    g_alarm_meta.epoch++;
    if (g_alarm_meta.epoch == 0) g_alarm_meta.epoch = 1;

    g_alarm_meta.head   = 0;
    g_alarm_meta.log_id = 0;
    g_alarm_meta.count  = 0;

    AlarmMeta_Save(&g_alarm_meta);
    return 0;
}




void Flash_Print_All(void)
{
    uint8_t buf[GAS_NAME_SIZE];

    PrintfToUart(M0P_UART2, "\r\n==== Flash Print All ====\r\n");

    /* 功能说明 */
    for (uint8_t i = 0; i < GAS_NAME_COUNT_MAX; i++)
    {
        if (Flash_Read_GasName_ByIndex(i, buf))
        {
            buf[GAS_NAME_SIZE - 1] = '\0';
            PrintfToUart(M0P_UART2, "GasName[%u]: %s\r\n", i + 1, buf);
        }
        else
        {
            PrintfToUart(M0P_UART2, "GasName[%u]: (empty)\r\n", i + 1);
        }
    }

    /* 功能说明 */
    {
        ZeroSet_t zero;
        Flash_Read_ZeroSet(&zero);
        if (Flash_Is_All_FF((uint8_t*)&zero, sizeof(zero)))
        {
            PrintfToUart(M0P_UART2, "ZeroSet: (empty)\r\n");
        }
        else
        {
            float zero_f[5];
            for (uint8_t i = 0; i < 5; i++)
            {
                zero_f[i] = zero.zero[i] / 1000.0f;
            }
            PrintfToUart(M0P_UART2, "ZeroSet: %.3f, %.3f, %.3f, %.3f, %.3f\r\n",
                         zero_f[0], zero_f[1], zero_f[2], zero_f[3], zero_f[4]);
        }
    }

    /* 功能说明 */
    {
        BrandName_t brand;
        int isEmpty = 1;
        Flash_Read_Brand(&brand);
        for (uint8_t i = 0; i < BRAND_NAME_SIZE; i++)
        {
            if (brand.name[i] != 0x00 && brand.name[i] != 0xFF)
            {
                isEmpty = 0;
                break;
            }
        }
        if (isEmpty)
        {
            PrintfToUart(M0P_UART2, "Brand: (empty)\r\n");
        }
        else
        {
            brand.name[BRAND_NAME_SIZE - 1] = '\0';
            PrintfToUart(M0P_UART2, "Brand: %s\r\n", brand.name);
        }
    }

    /* 功能说明 */
    {
        OptionalSet_t opt;
        Flash_Read_OptionalSet(&opt);
        if (opt.lora_enable == 0xFF &&
            opt.twa_enable == 0xFF &&
            opt.reserved[0] == 0xFF &&
            opt.reserved[1] == 0xFF &&
            opt.crc32 == 0xFFFFFFFFu)
        {
            PrintfToUart(M0P_UART2, "Optional: (empty)\r\n");
        }
        else
        {
            uint32_t calc = simple_crc32((uint8_t *)&opt, sizeof(OptionalSet_t) - sizeof(uint32_t));
            if (calc != opt.crc32)
            {
                PrintfToUart(M0P_UART2, "Optional: CRC bad, CRC=0x%08lX, CALC=0x%08lX\r\n",
                             (unsigned long)opt.crc32, (unsigned long)calc);
            }
            else
            {
                opt.lora_enable = opt.lora_enable ? 1u : 0u;
                opt.twa_enable  = opt.twa_enable  ? 1u : 0u;
                uint16_t node_id = (uint16_t)opt.reserved[0] | ((uint16_t)opt.reserved[1] << 8);
                if (node_id < 1u || node_id > 1000u)
                {
                    node_id = 1u;
                }

                PrintfToUart(M0P_UART2, "Optional: LoRa=%s, TWA=%s\r\n",
                             opt.lora_enable ? "ON" : "OFF",
                             opt.twa_enable ? "ON" : "OFF");
                PrintfToUart(M0P_UART2, "node_id: %u\r\n", (unsigned int)node_id);
            }
        }
    }

    /* 打印寿命分区摘要（CH1~CH5） */
    PrintfToUart(M0P_UART2, "Sensor Life\r\n");
    for (uint8_t ch = 0; ch < 5; ch++)
    {
        SensorLife_t life;
        Flash_Read_SensorLife(ch, &life);
        if (life.start_year < 2000U || life.start_year > 2099U)
        {
            PrintfToUart(M0P_UART2, "  CH%u: (empty)\r\n", ch + 1);
            continue;
        }

        PrintfToUart(M0P_UART2, "  CH%u:\r\n", ch + 1);
        PrintfToUart(M0P_UART2, "    Start : %04u-%02u-%02u\r\n",
                     life.start_year, life.start_month, life.start_day);
        PrintfToUart(M0P_UART2, "    Life  : %u.%u year (half=%u)\r\n",
                     (unsigned)(life.life_year / 2U),
                     (unsigned)((life.life_year & 1U) ? 5U : 0U),
                     (unsigned)life.life_year);
        PrintfToUart(M0P_UART2, "    Expiry: %04u-%02u-%02u\r\n",
                     life.expiry_year, life.expiry_month, life.expiry_day);
    }
}
void Alarm_UartDebug(char *buf)
{
    AlarmRecord rec;

    /* ---------------- HELP ---------------- */
    if (strcmp(buf, "ALARM HELP") == 0)
    {
        PrintfToUart(M0P_UART2,
            "\r\nAlarm Debug Commands:\r\n"
            "ALARM HELP                - Show help\r\n"
            "ALARM COUNT               - Show alarm count\r\n"
            "ALARM ADD sid type value yyyy mm dd hh mm ss\r\n"
            "ALARM SHOW n              - Show alarm n (0 start)\r\n"
            "ALARM SHOWALL             - Show all alarms\r\n"
            "ALARM DEL n               - Delete alarm n\r\n"
            "ALARM CLEAR               - Clear all alarms\r\n\r\n");
        return;
    }

    /* ---------------- COUNT ---------------- */
    if (strcmp(buf, "ALARM COUNT") == 0)
    {
        PrintfToUart(M0P_UART2,
                     "Alarm Count = %lu\r\n",
                     Alarm_GetCount());
        return;
    }

    /* ---------------- ADD ---------------- */
    if (strncmp(buf, "ALARM ADD", 9) == 0)
    {
        uint8_t  sid, type;
        float    value;
        uint16_t y;
        uint8_t  mo, d, h, mi, s;

        int ret = sscanf(buf,
            "ALARM ADD %hhu %hhu %f %hu %hhu %hhu %hhu %hhu %hhu",
            &sid, &type, &value,
            &y, &mo, &d, &h, &mi, &s);

        if (ret == 9)
        {
            Alarm_Push(sid, type, value, y, mo, d, h, mi, s);
            PrintfToUart(M0P_UART2, "Alarm added OK\r\n");
        }
        else
        {
            PrintfToUart(M0P_UART2,
                "Format error!\r\n"
                "Usage: ALARM ADD sid type value yyyy mm dd hh mm ss\r\n");
        }
        return;
    }

    /* ---------------- SHOW n ---------------- */
    if (strncmp(buf, "ALARM SHOW ", 11) == 0)
    {
        uint32_t index = atoi(&buf[11]);

        if (Alarm_ReadByOrder(index, &rec) == 0)
        {
            PrintfToUart(M0P_UART2,
                "---- Alarm #%lu ----\r\n"
                "log_id     : %lu\r\n"
                "sensor_id  : %u\r\n"
                "type       : %u\r\n"
                "value      : %.3f\r\n"
                "time       : %04u-%02u-%02u %02u:%02u:%02u\r\n\r\n",
                index,
                rec.log_id,
                rec.sensor_id,
                rec.alarm_type,
                rec.value,
                rec.year, rec.month, rec.day,
                rec.hour, rec.minute, rec.second);
        }
        else
        {
            PrintfToUart(M0P_UART2, "Alarm %lu not found\r\n", index);
        }
        return;
    }

    /* ---------------- SHOWALL ---------------- */
    if (strcmp(buf, "ALARM SHOWALL") == 0)
    {
        uint32_t count = Alarm_GetCount();
        PrintfToUart(M0P_UART2, "Alarm Total: %lu\r\n", count);

        for (uint32_t i = 0; i < count; i++)
        {
            if (Alarm_ReadByOrder(i, &rec) == 0)
            {
                PrintfToUart(M0P_UART2,
                    "[%lu] log=%lu CH%u type=%u val=%.2f %02u:%02u:%02u\r\n",
                    i,
                    rec.log_id,
                    rec.sensor_id,
                    rec.alarm_type,
                    rec.value,
                    rec.hour, rec.minute, rec.second);
            }
        }
        return;
    }

    /* ---------------- DEL n ---------------- */
    if (strncmp(buf, "ALARM DEL ", 10) == 0)
    {
        uint32_t index = atoi(&buf[10]);

        if (Alarm_DeleteByOrder(index) == 0)
            PrintfToUart(M0P_UART2, "Alarm %lu deleted\r\n", index);
        else
            PrintfToUart(M0P_UART2, "Delete failed\r\n");

        return;
    }

    /* ---------------- CLEAR ---------------- */
    if (strcmp(buf, "ALARM CLEAR") == 0)
    {
        Alarm_ClearAll();
        PrintfToUart(M0P_UART2, "All alarms cleared\r\n");
        return;
    }
}


void SystemSetting_UartDebug(char *buf)
{
    /* ================= HELP ================= */
    if (strcmp(buf, "SYS HELP") == 0)
    {
        PrintfToUart(M0P_UART2,
            "\r\nSystem Setting Commands:\r\n"
            "SYS SHOW\r\n"
            "SYS LOAD\r\n"
            "SYS SAVE\r\n"
            "SYS BACKLIGHT 0|1|2\r\n"
            "SYS LANG 0|1\r\n"
            "SYS FALL 0|1\r\n"
            "SYS VOICE 0|1\r\n"
            "SYS TIME yyyy mm dd hh mm ss\r\n"
            "SYS PASS SHOW\r\n"
            "SYS PASS SET idx d1 d2 d3 d4\r\n"
            "SYS PASS EN idx 0|1\r\n\r\n");
        return;
    }

    /* ================= SHOW ================= */
    if (strcmp(buf, "SYS SHOW") == 0)
    {
        PrintfToUart(M0P_UART2,
            "---- System Setting ----\r\n"
            "Backlight : %u (0=ON 1=15s 2=30sPWR)\r\n"
            "Language  : %u (0=CN 1=EN)\r\n"
            "FallAlarm : %u\r\n"
            "VoiceAlarm: %u\r\n"
             "Time      : %u-%u-%u %u:%u:%u\r\n",
            g_sys.backlight_mode,
            g_sys.language,
            g_sys.fall_alarm_enable,
            g_sys.voice_alarm_enable,
            g_sys.year, g_sys.month, g_sys.day,
            g_sys.hour, g_sys.minute, g_sys.second);

        return;
    }

    /* ================= LOAD ================= */
    if (strcmp(buf, "SYS LOAD") == 0)
    {
        if (SystemSetting_Load(&g_sys) == 0)
            PrintfToUart(M0P_UART2, "SystemSetting loaded from Flash\r\n");
        else
            PrintfToUart(M0P_UART2, "Load failed (CRC error)\r\n");
        return;
    }

    /* ================= SAVE ================= */
    if (strcmp(buf, "SYS SAVE") == 0)
    {
        SystemSetting_Save(&g_sys);
        PrintfToUart(M0P_UART2, "SystemSetting saved to Flash\r\n");
        return;
    }

    /* ================= BACKLIGHT ================= */
    if (strncmp(buf, "SYS BACKLIGHT ", 14) == 0)
    {
        g_sys.backlight_mode = atoi(&buf[14]);
        PrintfToUart(M0P_UART2, "Backlight set to %u\r\n",
                     g_sys.backlight_mode);
        return;
    }

    /* ================= LANGUAGE ================= */
    if (strncmp(buf, "SYS LANG ", 9) == 0)
    {
        g_sys.language = atoi(&buf[9]);
        PrintfToUart(M0P_UART2, "Language set to %u\r\n",
                     g_sys.language);
        return;
    }

    /* ================= FALL ================= */
    if (strncmp(buf, "SYS FALL ", 9) == 0)
    {
        g_sys.fall_alarm_enable = atoi(&buf[9]) ? 1 : 0;
        PrintfToUart(M0P_UART2, "Fall alarm set\r\n");
        return;
    }

    /* ================= VOICE ================= */
    if (strncmp(buf, "SYS VOICE ", 10) == 0)
    {
        g_sys.voice_alarm_enable = atoi(&buf[10]) ? 1 : 0;
        PrintfToUart(M0P_UART2, "Voice alarm set\r\n");
        return;
    }

    /* ================= TIME ================= */
    if (strncmp(buf, "SYS TIME ", 9) == 0)
    {
        sscanf(buf, "SYS TIME %hu %hhu %hhu %hhu %hhu %hhu",
               &g_sys.year,
               &g_sys.month,
               &g_sys.day,
               &g_sys.hour,
               &g_sys.minute,
               &g_sys.second);

        PrintfToUart(M0P_UART2, "Time updated\r\n");
        return;
    }

    /* ================= PASSWORD SHOW ================= */
    if (strcmp(buf, "SYS PASS SHOW") == 0)
    {
        for (uint8_t i = 0; i < PASSWORD_COUNT; i++)
        {
            PrintfToUart(M0P_UART2,
                "PASS[%u]: %u%u%u%u  valid=%u\r\n",
                i,
                g_sys.password[i][0],
                g_sys.password[i][1],
                g_sys.password[i][2],
                g_sys.password[i][3],
                g_sys.password_valid[i]);
        }
        return;
    }

    /* ================= PASSWORD SET ================= */
    if (strncmp(buf, "SYS PASS SET ", 13) == 0)
    {
        uint8_t idx, d1, d2, d3, d4;
        if (sscanf(buf, "SYS PASS SET %hhu %hhu %hhu %hhu %hhu",
                   &idx, &d1, &d2, &d3, &d4) == 5 &&
            idx < PASSWORD_COUNT)
        {
            g_sys.password[idx][0] = d1;
            g_sys.password[idx][1] = d2;
            g_sys.password[idx][2] = d3;
            g_sys.password[idx][3] = d4;
            g_sys.password_valid[idx] = 1;

            PrintfToUart(M0P_UART2, "Password[%u] set\r\n", idx);
        }
        else
        {
            PrintfToUart(M0P_UART2, "Format error\r\n");
        }
        return;
    }

    /* ================= PASSWORD ENABLE ================= */
    if (strncmp(buf, "SYS PASS EN ", 12) == 0)
    {
        uint8_t idx, en;
        if (sscanf(buf, "SYS PASS EN %hhu %hhu", &idx, &en) == 2 &&
            idx < PASSWORD_COUNT)
        {
            g_sys.password_valid[idx] = en ? 1 : 0;
            PrintfToUart(M0P_UART2, "Password[%u] enable=%u\r\n", idx, en);
        }
        return;
    }
}
