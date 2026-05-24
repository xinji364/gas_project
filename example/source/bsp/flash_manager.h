#ifndef __FLASHMANAGER_H__
#define __FLASHMANAGER_H__

#include "w25qxx.h"
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

////ALARM HELP
////ALARM COUNT
////ALARM ADD 0 1 23.5 2025 1 10 14 30 00
////ALARM ADD 1 0 5.2  2025 1 10 14 31 10
////ALARM COUNT
////ALARM SHOW 0
////ALARM SHOWALL
////ALARM DEL 0
////ALARM SHOWALL
////ALARM CLEAR
////ALARM COUNT


//SYS HELP
//SYS SHOW
//SYS BACKLIGHT 2
//SYS LANG 1
//SYS FALL 0
//SYS TIME 2025 01 10 15 30 00
//SYS PASS SHOW
//SYS PASS SET 0 1 2 3 4
//SYS PASS EN 0 1
//SYS SAVE
//SYS LOAD


// 功能说明
// 功能说明

/* =======================================================================
 * 功能说明
 * =======================================================================
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * ======================================================================= */


/* =======================================================================
 * 功能说明
 * ======================================================================= */
#define FLASH_SECTOR_SIZE    (4 * 1024)   /* 4KB锛屼竴涓摝闄ゆ墖鍖?*/
#define FLASH_PAGE_SIZE      256          /* 椤靛ぇ灏忥紙鏈€灏忓啓鍏ュ崟浣嶏級 */


/* =======================================================================
 * 功能说明
 * -----------------------------------------------------------------------
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * ======================================================================= */
#define FLASH_BASE_ADDR        0x000000

#define FLASH_ADDR_GAS_NAME    (FLASH_BASE_ADDR + 0x00000)  /* 0x000000 姘斾綋鍚嶇О鍖?      (1 鎵囧尯 = 4KB) */
#define FLASH_ADDR_ZERO_SET    (FLASH_BASE_ADDR + 0x01000)  /* 0x001000 钘忛浂璁剧疆鍖?      (1 鎵囧尯 = 4KB) */
#define FLASH_ADDR_BRAND_NAME  (FLASH_BASE_ADDR + 0x02000)  /* 0x002000 鍝佺墝鍚嶇О鍖?      (1 鎵囧尯 = 4KB) */
#define FLASH_ADDR_CAL_DIFF    (FLASH_BASE_ADDR + 0x03000)  /* 0x003000 鏍囧畾宸€煎尯(棰勭暀) (1 鎵囧尯 = 4KB) */
#define FLASH_ADDR_PRECISION   (FLASH_BASE_ADDR + 0x04000)  /* 0x004000 鏄剧ず绮惧害鍖?      (1 鎵囧尯 = 4KB) */
#define FLASH_ADDR_POWER_TIME  (FLASH_BASE_ADDR + 0x05000)  /* 0x005000 寮€鍏虫満鏃堕棿鍖?    (1 鎵囧尯 = 4KB) */
#define FLASH_ADDR_SENSOR_LIFE (FLASH_BASE_ADDR + 0x06000)  /* 0x006000 浼犳劅鍣ㄥ鍛藉尯     (1 鎵囧尯 = 4KB) */


/* =======================================================================
 * 功能说明
 * -----------------------------------------------------------------------
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * ======================================================================= */
#define FLASH_ADDR_SYS_SETTING   (FLASH_BASE_ADDR + 0x07000)  /* 0x007000 绯荤粺璁剧疆鍖?1鎵囧尯) */


typedef struct
{
    uint32_t magic; // 功能说明
    uint16_t version; // 功能说明
    uint16_t length;    // sizeof(GasSensor_t)
} GasSensorHead_t;

#define GAS_NAME_COUNT_MAX     6
#define GAS_NAME_SIZE          64
/* =======================================================================
 * 功能说明
 * -----------------------------------------------------------------------
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * ======================================================================= */
#define FACTORY_BASE_ADDR          0x008000
#define FACTORY_SENSOR_COUNT       CURRENT_SENSOR_COUNT   /* 6 */
#define FACTORY_SECTOR_SIZE        FLASH_SECTOR_SIZE      /* 4KB */

#define FACTORY_CH_ADDR(ch)        (FACTORY_BASE_ADDR + (uint32_t)(ch) * FACTORY_SECTOR_SIZE)

/* 功能说明 */
#define FACTORY_RESERVED_ADDR      (FACTORY_BASE_ADDR + (uint32_t)FACTORY_SENSOR_COUNT * FACTORY_SECTOR_SIZE) /* 0x00E000 */
typedef struct
{
    GasSensorHead_t head;   /* magic / version / length */

    char    gas_name[GAS_NAME_SIZE];
    uint8_t unit;

    float   range;
    uint8_t decimal_places;
    uint8_t flag_updown;

    float   high_alarm;
    float   low_alarm;
    float   twa;
    float   stel;

    uint8_t work_enable;              /* 宸ヤ綔寮€鍏?*/
    uint8_t alarm_enable;             /* 鎶ヨ寮€鍏?*/
    uint8_t channel_enable;           /* 閫氶亾浣胯兘 */
	
    uint32_t crc;

} GasSensor_Factory_t;


/* =======================================================================
 * 功能说明
 * -----------------------------------------------------------------------
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *    0x010000 ~ 0x10FFFF
 *
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * ======================================================================= */
#define FLASH_PART2_START_ADDR  0x010000    /* 鎶ヨ淇℃伅鍖鸿捣濮嬪湴鍧€ */
#define FLASH_PART3_START_ADDR  0x110000    /* 涓嬩竴鍒嗗尯璧峰鍦板潃 */



/* 功能说明 */
#define ALARM_BASE_ADDR         FLASH_PART2_START_ADDR   /* 0x010000 */
#define ALARM_META_ADDR         (ALARM_BASE_ADDR)         /* meta锛氬崰 1 涓墖鍖?4KB */
#define ALARM_DATA_ADDR         (ALARM_BASE_ADDR + FLASH_SECTOR_SIZE)  /* 鏁版嵁鍖鸿捣濮?*/
#define ALARM_END_ADDR          (FLASH_PART3_START_ADDR)  /* 0x110000 */

/* 功能说明 */
#define ALARM_MAX_COUNT         20000

/* =======================================================================
 * 功能说明
 * -----------------------------------------------------------------------
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *    0x110000 ~ 0x115FFF
 *
 * 功能说明
 * 功能说明
 * ======================================================================= */
#define CURRENT_SENSOR_COUNT    6
#define CURRENT_SENSOR_ADDR     FLASH_PART3_START_ADDR
#define SECTOR_SIZE             FLASH_SECTOR_SIZE

/* 功能说明 */
 

#define FLASH_ADDR_OPTIONAL_SET   (0x116000u)

typedef struct
{
    uint8_t  lora_enable; // 功能说明
    uint8_t  twa_enable; // 功能说明

    uint8_t  reserved[2]; // 功能说明

    uint32_t crc32;         // simple_crc32
} OptionalSet_t;




/* 功能说明 */


typedef struct
{
    char name[GAS_NAME_SIZE];
} GasName_t;

/* 功能说明 */
typedef struct
{
    uint16_t zero[5];
} ZeroSet_t;

/* 功能说明 */
#define BRAND_NAME_SIZE        64
typedef struct
{
    char name[BRAND_NAME_SIZE];
} BrandName_t;

/* 功能说明 */
typedef struct
{
    uint8_t precision[5];
} Precision_t;

/* 功能说明 */
typedef struct
{
    uint8_t onTime;
    uint8_t offTime;
} PowerTime_t;


/* 功能说明 */
/*
 * 功能说明
 *   start_year(uint16 LE) + start_month(uint8) + start_day(uint8) + life_year(uint8)
 *
 * 功能说明
 *   start_date + life_year + expiry_date
 */
#define SENSOR_LIFE_SIZE     sizeof(SensorLife_t)

#define FLASH_ADDR_SENSOR_LIFE_CH(ch) \
    (FLASH_ADDR_SENSOR_LIFE + (ch) * SENSOR_LIFE_SIZE)
typedef struct __attribute__((packed))
{
    uint16_t start_year;    /* 璧峰骞翠唤锛屼緥濡?2026 */
    uint8_t  start_month;   /* 1~12 */
    uint8_t  start_day;     /* 1~31 */

    uint8_t  life_year;     /* 瀵垮懡锛堝勾锛?~255 */

    uint16_t expiry_year;   /* 鍒版湡骞翠唤 */
    uint8_t  expiry_month;  /* 鍒版湡鏈堜唤 */
    uint8_t  expiry_day;    /* 鍒版湡鏃ユ湡 */
} SensorLife_t;

#define SENSOR_LIFE_RX_LEN   5U


/* =======================================================================
 * 功能说明
 * ======================================================================= */
#define SYS_SETTING_MAGIC   0x53595354u  // 'SYST'
#define SYS_SETTING_VERSION 1

typedef struct
{
    uint32_t magic; // 功能说明
    uint16_t version; // 功能说明
    uint16_t length;     // sizeof(SystemSetting_t)
} SystemSettingHead_t;

/* 功能说明 */
typedef enum
{
    BACKLIGHT_ALWAYS_ON = 0,   /* 甯镐寒 */
    BACKLIGHT_15_SEC    = 1,   /* 15 绉?*/
    BACKLIGHT_25_SEC_POWER_OFF = 2,   /* 30 绉掓柇鐢?*/
} BacklightMode_t;

/* 功能说明 */
typedef enum
{
    LANG_CHINESE = 0,          /* 涓枃 */
    LANG_ENGLISH = 1,          /* 鑻辨枃 */
} Language_t;

/* 功能说明 */
typedef enum
{
    PASSWORD_NORMAL_MENU = 0,  /* 涓€鑸彍鍗曞瘑鐮?*/
    PASSWORD_ADV_MENU    = 1,  /* 楂樼骇鑿滃崟瀵嗙爜 */
    PASSWORD_RESET       = 2,  /* 瀵嗙爜閲嶇疆瀵嗙爜 */
    PASSWORD_FACTORY     = 3,  /* 鎭㈠鍑哄巶瀵嗙爜 */
    PASSWORD_WORK_MODE   = 4,  /* 宸ヤ綔妯″紡瀵嗙爜 */
    PASSWORD_COUNT
} PasswordIndex_t;

/* 功能说明 */
typedef struct
{
	
	 SystemSettingHead_t head;
    /* 功能说明 */
    uint8_t backlight_mode;        /* 鑳屽厜妯″紡锛欱acklightMode_t */

    /* 功能说明 */
    uint8_t fall_alarm_enable;     /* 璺屽€掓姤璀﹀紑鍏筹細0=鍏?1=寮€ */
    uint8_t voice_alarm_enable;    /* 璇煶鎶ヨ寮€鍏筹細0=鍏?1=寮€ */

    /* 功能说明 */
    uint8_t language;              /* 璇█锛歀anguage_t */

    /* 功能说明 */
    uint16_t year;                 /* 骞?*/
    uint8_t  month;                /* 鏈?1~12) */
    uint8_t  day;                  /* 鏃?1~31) */
    uint8_t  hour;                 /* 鏃?0~23) */
    uint8_t  minute;               /* 鍒?0~59) */
    uint8_t  second;               /* 绉?0~59) */

    /* 功能说明 */
    uint8_t password[PASSWORD_COUNT][4];
    /* 功能说明 */

    uint8_t password_valid[PASSWORD_COUNT];
    /* 功能说明 */

    /* 功能说明 */
    uint32_t reserve;              /* 棰勭暀鎵╁睍 */
    uint32_t crc;                  /* CRC 鏍￠獙锛堣鐩栭櫎 crc 鏈韩澶栨墍鏈夊瓧娈碉級 */

} SystemSetting_t;

extern   SystemSetting_t g_sys;

/* =======================================================================
 * 功能说明
 * ======================================================================= */
#define GAS_SENSOR_MAGIC    0x53454E53u   // 'SENS'
#define GAS_SENSOR_VERSION  1

#define CAL_POINT_MAX   4 // 功能说明
typedef struct
{
    GasSensorHead_t head;

    uint8_t id;                       /* 閫氶亾 ID */

    char    gas_name[GAS_NAME_SIZE];  /* 姘斾綋鍚嶇О */
    uint8_t unit;                     /* 鍗曚綅锛?~5锛?*/

    
    float   vzero;                    /* 闆剁偣鐢靛帇 */
    float   sensitivity;              /* 鐏垫晱搴︼紙V/ppm锛?*/
    float   range;                    /* 閲忕▼ */
    float   zero_hide;                /* 钘忛浂鑼冨洿 */
    uint8_t decimal_places;           /* 灏忔暟鐐逛綅鏁?*/
    uint8_t flag_updown;              /* 涓婂崌/涓嬮檷鍨?*/

    float   high_alarm;               /* 楂樻姤 */
    float   low_alarm;                /* 浣庢姤 */
    float   twa;                      /* TWA */
    float   stel;                     /* STEL */

    uint8_t work_enable;              /* 宸ヤ綔寮€鍏?*/
    uint8_t alarm_enable;             /* 鎶ヨ寮€鍏?*/
    uint8_t channel_enable;           /* 閫氶亾浣胯兘 */

   /* 功能说明 */
// 功能说明
// 功能说明
// 功能说明
// 功能说明
   

    /* 功能说明 */
    float   raw;                      /* ADC 鍘熷鍊?*/
    float   vref;                     /* 鍙傝€冪數鍘?*/
    float   conc;                     /* 褰撳墠娴撳害 */

    uint32_t reserve;                 /* 棰勭暀 */
    uint32_t crc;                     /* CRC 鏍￠獙 */

} GasSensor_t;

extern GasSensor_t g_sensors[CURRENT_SENSOR_COUNT];


/* =======================================================================
 * 功能说明
 * ======================================================================= */
typedef enum
{
    ALARM_TYPE_LOW   = 0, // 功能说明
    ALARM_TYPE_HIGH  = 1, // 功能说明
    ALARM_TYPE_TWA   = 2,   // TWA
    ALARM_TYPE_STEL  = 3,   // STEL
    ALARM_TYPE_FALL  = 4, // 功能说明
    ALARM_TYPE_OTHER = 5, // 功能说明
	  ALARM_TYPE_OR    = 6,   // OR
	  ALARM_TYPE_SENSOR_FAULT = 7,
} AlarmType_t;


typedef struct
{
    uint32_t log_id; // 功能说明
    uint32_t epoch; // 功能说明

    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;

    uint8_t  sensor_id; // 功能说明
    uint8_t  alarm_type; // 功能说明
    float    value; // 功能说明

    uint8_t  valid; // 功能说明

    uint32_t crc; // 功能说明
} AlarmRecord;

typedef struct
{
    uint32_t magic; // 功能说明
    uint32_t epoch; // 功能说明
    uint32_t head; // 功能说明
    uint32_t log_id; // 功能说明
    uint32_t count; // 功能说明
    uint32_t crc; // 功能说明
} AlarmMeta_t;

#define ALARM_META_MAGIC  0xA1A2A3A4u

#define ALARM_SLOT_SIZE          ((uint32_t)sizeof(AlarmRecord))
#define ALARM_SLOTS_PER_SECTOR   (FLASH_SECTOR_SIZE / ALARM_SLOT_SIZE)

//




/* =======================================================================
 * 功能说明
 * ======================================================================= */



uint32_t simple_crc32(uint8_t *data, uint32_t len);/* CRC */
void Flash_Print_All(void); // 功能说明
void Alarm_UartDebug(char *buf); // 功能说明
void SystemSetting_UartDebug(char *buf);
/* 功能说明 */
void GasSensor_SaveFactory(uint8_t ch);
int GasSensor_RestoreFactory(uint8_t ch);
int Factory_LoadOne(uint8_t index, GasSensor_Factory_t *cfg);
int Factory_SaveOne(uint8_t index, GasSensor_Factory_t *cfg);
/* 功能说明 */
int CurrentSensor_Init(void);
int CurrentSensor_SaveOne(uint8_t index, GasSensor_t *cfg);
int CurrentSensor_LoadOne(uint8_t index, GasSensor_t *cfg);

/* 功能说明 */
int GasSensor_SetUnit(uint8_t index, uint8_t unit);
int GasSensor_SetRange(uint8_t index, float range);
int GasSensor_SetZeroHide(uint8_t index, float zero_hide);
int GasSensor_SetDecimalPlaces(uint8_t index, uint8_t decimal_places);
int GasSensor_SetHighAlarm(uint8_t index, float high_alarm);
int GasSensor_SetLowAlarm(uint8_t index, float low_alarm);
int GasSensor_SetTWA(uint8_t index, float twa);
int GasSensor_SetSTEL(uint8_t index, float stel);
int gas_sensor_set_vref_all_same(float vref);
int GasSensor_SetWorkEnable(uint8_t index, uint8_t enable);
int GasSensor_SetAlarmEnable(uint8_t index, uint8_t enable);
int GasSensor_SetChannelEnable(uint8_t index, uint8_t enable);


/* 功能说明 */
uint8_t Flash_Is_All_FF(uint8_t *buf, uint16_t len);


int      Alarm_Information_Init(void);
int      Alarm_Push(uint8_t sensor_id, uint8_t alarm_type, float value,
                    uint16_t year, uint8_t month, uint8_t day,
                    uint8_t hour, uint8_t minute, uint8_t second);

uint32_t Alarm_GetCount(void);

int      Alarm_ReadByOrder(uint32_t order, AlarmRecord *out);
int      Alarm_DeleteByOrder(uint32_t order);

int      Alarm_ClearAll(void);


/* 功能说明 */

/* 功能说明 */
int  SystemSetting_Save(SystemSetting_t *cfg);
int  SystemSetting_Load(SystemSetting_t *cfg);

/* 功能说明 */
void SystemSetting_Init(SystemSetting_t *cfg);
void SystemSetting_DefaultInit(SystemSetting_t *cfg);

/* 功能说明 */
void SystemSetting_SetBacklightMode(BacklightMode_t mode);
void SystemSetting_SetLanguage(Language_t lang);
void SystemSetting_SetFallAlarmEnable(uint8_t enable);
void SystemSetting_SetVoiceAlarmEnable(uint8_t enable);
void SystemSetting_SetTime(uint16_t year, uint8_t month, uint8_t day,
                           uint8_t hour, uint8_t minute, uint8_t second);
void SystemSetting_SetPassword(PasswordIndex_t idx, const uint8_t pwd[4]);
int  SystemSetting_ResetPasswordsToDefault(void);

#define BRAND_NAME_UI_LEN   24
#define GAS_NAME_UI_LEN   20 // 功能说明
/* 功能说明 */
void Flash_Save_GasName(char *name);
uint8_t Flash_Read_Last_GasName(uint8_t *outBuf);
uint8_t Flash_Read_GasName_ByIndex(uint8_t index, uint8_t *outBuf);


void Param_Migrate_All(void);
int GasSensor_MigratePrecision_All(void);
int GasSensor_MigrateZeroHide_All(void);
void CompanyName_UI_Init(void);

void Flash_Save_ZeroSet(ZeroSet_t *zero);
void Flash_Read_ZeroSet(ZeroSet_t *zero);

void Flash_Save_Brand(BrandName_t *brand);
void Flash_Read_Brand(BrandName_t *brand);

void Flash_Save_Precision(Precision_t *prec);
void Flash_Read_Precision(Precision_t *prec);

void Flash_Save_PowerTime(PowerTime_t *t);
void Flash_Read_PowerTime(PowerTime_t *t);

void Flash_Save_SensorLife(uint8_t ch, SensorLife_t *life);
void Flash_Read_SensorLife(uint8_t ch, SensorLife_t *life);
void SensorLife_CalcExpiry(SensorLife_t *life);
int Flash_Save_SensorLife_Safe(uint8_t ch, const SensorLife_t *life);
int Flash_Save_SensorLife_Multi(const SensorLife_t *life_arr, uint8_t count);
static bool is_leap_year(uint16_t year);
int Flash_Read_OptionalSet(OptionalSet_t *opt);
void Flash_Save_OptionalSet(OptionalSet_t *opt);
#endif /* __FLASHMANAGER_H__ */




