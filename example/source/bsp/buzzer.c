#include "ddl.h"
#include "bt.h"
#include "gpio.h"
#include "buzzer.h"

buzzer_ctrl_t g_buzzer;

extern volatile uint32_t g_tick_10ms;

/* 功能说明 */
#define BUZZER_TONE_PERIOD   8889u
#define BUZZER_TONE_COMPARE  (BUZZER_TONE_PERIOD / 2u)

/* 功能说明 */
uint32_t millis(void)
{
    return g_tick_10ms * 10u;
}

/* 功能说明 */
void Buzzer_StartBeep(buzzer_mode_t mode)
{
    g_buzzer.mode = mode;
    g_buzzer.step = 0;
}

void Buzzer_StopBeep(void)
{
    g_buzzer.mode = BUZZER_IDLE;
    g_buzzer.step = 0;
    Buzzer_Stop();
}

/* 功能说明 */
void Buzzer_Task(void)
{
    switch (g_buzzer.mode)
    {
    case BUZZER_SHORT_BEEP:
        switch (g_buzzer.step)
        {
        case 0:
            App_BuzzerTimerCfg(BUZZER_TONE_PERIOD, BUZZER_TONE_COMPARE);
            Buzzer_Start();
            g_buzzer.timestamp = millis();
            g_buzzer.step = 1;
            break;

        case 1:
            if (millis() - g_buzzer.timestamp >= 100)
            {
                Buzzer_Stop();
                g_buzzer.timestamp = millis();
                g_buzzer.step = 2;
            }
            break;

        case 2:
            if (millis() - g_buzzer.timestamp >= 100)
            {
                g_buzzer.step = 0; // 功能说明
            }
            break;
        }
        break;

    case BUZZER_LONG_BEEP:
        switch (g_buzzer.step)
        {
        case 0:
            App_BuzzerTimerCfg(BUZZER_TONE_PERIOD, BUZZER_TONE_COMPARE);
            Buzzer_Start();
            g_buzzer.timestamp = millis();
            g_buzzer.step = 1;
            break;

        case 1:
            if (millis() - g_buzzer.timestamp >= 500)
            {
                Buzzer_Stop();
                g_buzzer.timestamp = millis();
                g_buzzer.step = 2;
            }
            break;

        case 2:
            if (millis() - g_buzzer.timestamp >= 300)
            {
                g_buzzer.step = 0;
            }
            break;
        }
        break;

    case BUZZER_ALARM_GAS_LOW:
        switch (g_buzzer.step)
        {
        case 0:
            App_BuzzerTimerCfg(BUZZER_TONE_PERIOD, BUZZER_TONE_COMPARE);
            Buzzer_Start();
            g_buzzer.timestamp = millis();
            g_buzzer.step = 1;
            break;

        case 1:
            if (millis() - g_buzzer.timestamp >= 100)
            {
                Buzzer_Stop();
                g_buzzer.timestamp = millis();
                g_buzzer.step = 2;
            }
            break;

        case 2:
            if (millis() - g_buzzer.timestamp >= 400)
            {
                g_buzzer.step = 0;
            }
            break;
        }
        break;

    case BUZZER_ALARM_GAS_OTHER:
        switch (g_buzzer.step)
        {
        case 0:
            App_BuzzerTimerCfg(BUZZER_TONE_PERIOD, BUZZER_TONE_COMPARE);
            Buzzer_Start();
            g_buzzer.timestamp = millis();
            g_buzzer.step = 1;
            break;

        case 1:
            if (millis() - g_buzzer.timestamp >= 100)
            {
                Buzzer_Stop();
                g_buzzer.timestamp = millis();
                g_buzzer.step = 2;
            }
            break;

        case 2:
            if (millis() - g_buzzer.timestamp >= 200)
            {
                g_buzzer.step = 0;
            }
            break;
        }
        break;

    case BUZZER_ALARM_OTHER:
        switch (g_buzzer.step)
        {
        case 0:
            App_BuzzerTimerCfg(BUZZER_TONE_PERIOD, BUZZER_TONE_COMPARE);
            Buzzer_Start();
            g_buzzer.timestamp = millis();
            g_buzzer.step = 1;
            break;

        case 1:
            if (millis() - g_buzzer.timestamp >= 100)
            {
                Buzzer_Stop();
                g_buzzer.timestamp = millis();
                g_buzzer.step = 2;
            }
            break;

        case 2:
            if (millis() - g_buzzer.timestamp >= 100)
            {
                g_buzzer.step = 0;
            }
            break;
        }
        break;

    case BUZZER_LOW_POWER_1HZ:
        switch (g_buzzer.step)
        {
        case 0:
            App_BuzzerTimerCfg(BUZZER_TONE_PERIOD, BUZZER_TONE_COMPARE);
            Buzzer_Start();
            g_buzzer.timestamp = millis();
            g_buzzer.step = 1;
            break;

        case 1:
            if (millis() - g_buzzer.timestamp >= 500)
            {
                Buzzer_Stop();
                g_buzzer.timestamp = millis();
                g_buzzer.step = 2;
            }
            break;

        case 2:
            /* 低电蜂鸣改为约 10 秒一次：0.5s 响 + 9.5s 停 */
            if (millis() - g_buzzer.timestamp >= 9500)
            {
                g_buzzer.step = 0;
            }
            break;
        }
        break;

    case BUZZER_IDLE:
    default:
        Buzzer_Stop();
        g_buzzer.step = 0;
        break;
    }
}

/* 功能说明 */
void Buzzer_Start(void)
{
    Gpio_SetAfMode(GpioPortA, GpioPin0, GpioAf7); // TIM0_CHA
    Bt_M23_EnPWM_Output(TIM0, TRUE, FALSE);
    Bt_M23_Run(TIM0);
}

void Buzzer_Stop(void)
{
    Bt_M23_EnPWM_Output(TIM0, FALSE, FALSE);
    Bt_M23_Stop(TIM0);

    Gpio_SetAfMode(GpioPortA, GpioPin0, GpioAf0); // GPIO
    Gpio_ClrIO(GpioPortA, GpioPin0);
}

/* 功能说明 */
void App_BuzzerPortCfg(void)
{
    stc_gpio_cfg_t stcGpioCfg;
    DDL_ZERO_STRUCT(stcGpioCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    stcGpioCfg.enDir = GpioDirOut;
    Gpio_Init(GpioPortA, GpioPin0, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortA, GpioPin0, GpioAf7); // TIM0_CHA
}

/* ================= TIM0 PWM ================= */
void App_BuzzerTimerCfg(uint16_t u16Period, uint16_t u16Compare)
{
    stc_bt_mode23_cfg_t stcBtCfg;
    stc_bt_m23_compare_cfg_t stcBtCmpCfg;

    DDL_ZERO_STRUCT(stcBtCfg);
    DDL_ZERO_STRUCT(stcBtCmpCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralBaseTim, TRUE);

    stcBtCfg.enWorkMode = BtWorkMode3;
    stcBtCfg.enCT = BtTimer;
    stcBtCfg.enPRS = BtPCLKDiv1;
    stcBtCfg.enPWMTypeSel = BtIndependentPWM;
    stcBtCfg.enPWM2sSel = BtSinglePointCmp;
    stcBtCfg.bOneShot = FALSE;
    stcBtCfg.bURSSel = FALSE;

    Bt_Mode23_Init(TIM0, &stcBtCfg);

    Bt_M23_ARRSet(TIM0, u16Period, TRUE);
    Bt_M23_CCR_Set(TIM0, BtCCR0A, u16Compare);

    stcBtCmpCfg.enCH0ACmpCtrl = BtPWMMode1;
    stcBtCmpCfg.enCH0APolarity = BtPortPositive;
    stcBtCmpCfg.bCh0ACmpBufEn = TRUE;

    Bt_M23_PortOutput_Cfg(TIM0, &stcBtCmpCfg);
}













