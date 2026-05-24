#ifndef __BUZZER_H__
#define __BUZZER_H__

#include "ddl.h"

typedef enum
{
    BUZZER_IDLE = 0,
    BUZZER_SHORT_BEEP,
    BUZZER_LONG_BEEP,
    BUZZER_ALARM_GAS_LOW,
    BUZZER_ALARM_GAS_OTHER,
    BUZZER_ALARM_OTHER,
    BUZZER_LOW_POWER_1HZ,
} buzzer_mode_t;

typedef struct
{
    buzzer_mode_t mode;
    uint8_t step;
    uint32_t timestamp;
} buzzer_ctrl_t;

/* 功能说明 */
extern volatile uint32_t g_msTicks;
uint32_t millis(void);

/* 功能说明 */
void Buzzer_StartBeep(buzzer_mode_t mode);
void Buzzer_StopBeep(void);
void Buzzer_Task(void);

void Buzzer_Start(void);
void Buzzer_Stop(void);

void App_BuzzerPortCfg(void);
void App_BuzzerTimerCfg(uint16_t u16Period, uint16_t u16Compare);

#endif



/**************************************************************************************
 * 功能说明
 * @chip    HC32L196
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 *
 * 功能说明
 *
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
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 *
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
 *          g_msTicks += 10;
 *
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 *
 *      PWM_Freq = PCLK / ARR
 *
 * 功能说明
 *
 * 功能说明
 *      App_BuzzerTimerCfg(48000, 24000);
 * 功能说明
 *
 * 功能说明
 *      App_BuzzerTimerCfg(12000, 6000);
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 *
 * 功能说明
 *
 *        g_msTicks += 10;
 *
 * 功能说明
 *
 * 功能说明
 *
 *      if (millis() - timestamp >= 100)
 *
 * 功能说明
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *
 *  int main(void)
 *  {
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *      Buzzer_StartBeep(BUZZER_SHORT_BEEP);
 *
 *      while (1)
 *      {
 * 功能说明
 *      }
 *  }
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 * 功能说明
 * 功能说明
 *
 **************************************************************************************/












//#ifndef __BUZZER_H__
//#define __BUZZER_H__

//#include "ddl.h"
//typedef enum {
//    BUZZER_IDLE = 0,
//    BUZZER_SHORT_BEEP,
//    BUZZER_LONG_BEEP
//} buzzer_mode_t;

//typedef struct {
//    buzzer_mode_t mode;
//    uint32_t timestamp;
//    uint8_t step;
//} buzzer_ctrl_t;

//extern buzzer_ctrl_t g_buzzer;
//void App_BuzzerPortCfg(void);
//void App_BuzzerTimerCfg(uint16_t u16Period, uint16_t u16Compare);
//void Buzzer_AlarmLongBeep(void);
//void Buzzer_AlarmShortBeep(void);
//void Buzzer_StartBeep(buzzer_mode_t mode);
//void Buzzer_StopBeep(void);
//void Buzzer_Task(void);
//void Buzzer_Start(void);
//void Buzzer_Stop(void);
//uint32_t millis(void);
//#endif


