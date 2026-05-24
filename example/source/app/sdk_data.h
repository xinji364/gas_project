#ifndef __SDK_DATA_H
#define __SDK_DATA_H

#include "misc_includes.h"

extern volatile uint32_t g_msTicks;
extern int key[3];
extern uint16_t unTicks; // 功能说明
extern char logMessages[10][128];
extern volatile u32 g_uiGuiTimer1;

typedef struct
{
    u8 second;
    u8 minute;
    u8 hour;
    u8 week;
    u8 day;
    u8 month;
    u16 year;
} CALENDAR_T, *PCALENDAR_T; /* 鏃ュ巻缁撴瀯浣?*/

typedef struct
{
    u16 lowWarn; // 功能说明
    u16 highWarn; // 功能说明
    u16 TWA;
    u16 STEL;
    u16 Range; // 功能说明
    u16 ucZero; // 功能说明
    u16 ucStandard; // 功能说明
    u16 ucVent; // 功能说明
} GAP_INFO_T, *PGAP_INFO_T;

// 功能说明
typedef struct
{
    u8 gapIndex;
    u8 unitIndex;
    u8 dotState;
    u8 workModeIndex;
    u8 alarmMode;
    u8 channelState;
    u8 res[2];
    GAP_INFO_T struGap;
} CHANNEL_INFO_T, *PCHANNEL_INFO_T;

// 功能说明
typedef struct
{
    u8 backLightTime; // 功能说明
    u8 ucLanguage; // 功能说明
    u8 ucFallAlarmState; // 功能说明
    u8 ucVoiceAlarmState; // 功能说明
    u8 res[2];
    u16 uiLogCount; // 功能说明
    CHANNEL_INFO_T struChannel[5]; // 功能说明
    u8 res1[40];
} SYS_PARAM_T, *PSYS_PARAM_T;

typedef struct
{
    u8 dim;
    float fCpuVDD;
    CALENDAR_T struCal;
    u8 ucState[5];
    float gapConcentration[5];
    u16 uiCurrentLog; // 功能说明
} SYSTEM_DATA_T;

#define WORK_MODE_UP      0u
#define WORK_MODE_DOWN    1u
#define WORK_MODE_OXYGEN  2u

extern const char *gc_szGapName[92][2];
extern const char *gc_szUnit[5];
extern const char *gc_szState[3][2];
extern const char *gc_szChannel[5][2];
extern const char *gc_szWorkMode[9][2];
extern const char *gc_szAlarmMode[][2];
extern SYS_PARAM_T g_struParam;
extern SYSTEM_DATA_T g_struSys;
extern const SYS_PARAM_T c_struDefaultParam;

#endif

