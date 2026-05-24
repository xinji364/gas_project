#include "led_pwm.h"
#include "sysctrl.h"
#include "ddl.h"
#include "gpio.h"
#include "bt.h"
#include <stdbool.h>

/* 功能说明 */

#define PWM_PERIOD      48000u
#define PWM_MAX_DUTY    100u
#define STEP_DIV        2u // 功能说明

/* 功能说明 */

#define LEDR_PORT   GpioPortB
#define LEDR_PIN    GpioPin8    // TIM1
#define LEDY_PORT   GpioPortB
#define LEDY_PIN    GpioPin9    // TIM2

/* 功能说明 */

breath_led_t g_ledR = { LED_ID_RED,    LED_MODE_OFF, 0, 1, 0, 0 };
breath_led_t g_ledY = { LED_ID_YELLOW, LED_MODE_OFF, 0, 1, 0, 0 };

/* 功能说明 */

/* 功能说明 */
static void Led_PinToGpioOut(led_id_t id)
{
    stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);

    cfg.enDir = GpioDirOut;

    if (id == LED_ID_RED)
    {
        Gpio_SetAfMode(LEDR_PORT, LEDR_PIN, GpioAf0);
        Gpio_Init(LEDR_PORT, LEDR_PIN, &cfg);
    }
    else
    {
        Gpio_SetAfMode(LEDY_PORT, LEDY_PIN, GpioAf0);
        Gpio_Init(LEDY_PORT, LEDY_PIN, &cfg);
    }
}

/* 功能说明 */
static void Led_PinToTimerAf(led_id_t id)
{
    stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);

    cfg.enDir = GpioDirOut;

    if (id == LED_ID_RED)
    {
        Gpio_Init(LEDR_PORT, LEDR_PIN, &cfg);
        Gpio_SetAfMode(LEDR_PORT, LEDR_PIN, GpioAf2); // TIM1
    }
    else
    {
        Gpio_Init(LEDY_PORT, LEDY_PIN, &cfg);
        Gpio_SetAfMode(LEDY_PORT, LEDY_PIN, GpioAf4); // TIM2
    }
}

/* 功能说明 */
static void Led_SetLevel(led_id_t id, bool high_on)
{
    if (id == LED_ID_RED)
    {
        if (high_on) Gpio_SetIO(LEDR_PORT, LEDR_PIN);
        else         Gpio_ClrIO(LEDR_PORT, LEDR_PIN);
    }
    else
    {
        if (high_on) Gpio_SetIO(LEDY_PORT, LEDY_PIN);
        else         Gpio_ClrIO(LEDY_PORT, LEDY_PIN);
    }
}

/* 功能说明 */
static void LedPWM_Apply(breath_led_t* led)
{
    uint16_t ccr;

    ccr = (PWM_PERIOD * led->duty) / PWM_MAX_DUTY;

    if (led->id == LED_ID_RED)
        Bt_M23_CCR_Set(TIM1, BtCCR0A, ccr);
    else
        Bt_M23_CCR_Set(TIM2, BtCCR0A, ccr);
}

/* 功能说明 */

void App_LedPWM_PortCfg(void)
{
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);
}

void App_LedPWM_TimerCfg(void)
{
    stc_bt_mode23_cfg_t       stcBtCfg;
    stc_bt_m23_compare_cfg_t stcBtCmpCfg;

    DDL_ZERO_STRUCT(stcBtCfg);
    DDL_ZERO_STRUCT(stcBtCmpCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralBaseTim, TRUE);

    stcBtCfg.enWorkMode   = BtWorkMode3;
    stcBtCfg.enCT         = BtTimer;
    stcBtCfg.enPRS        = BtPCLKDiv1;
    stcBtCfg.enPWMTypeSel = BtIndependentPWM;
    stcBtCfg.enPWM2sSel   = BtSinglePointCmp;
    stcBtCfg.bOneShot     = FALSE;
    stcBtCfg.bURSSel      = FALSE;

    Bt_Mode23_Init(TIM1, &stcBtCfg);
    Bt_Mode23_Init(TIM2, &stcBtCfg);

    Bt_M23_ARRSet(TIM1, PWM_PERIOD, TRUE);
    Bt_M23_ARRSet(TIM2, PWM_PERIOD, TRUE);

    stcBtCmpCfg.enCH0ACmpCtrl  = BtPWMMode1;
    stcBtCmpCfg.enCH0APolarity = BtPortPositive;
    stcBtCmpCfg.bCh0ACmpBufEn  = TRUE;

    Bt_M23_PortOutput_Cfg(TIM1, &stcBtCmpCfg);
    Bt_M23_EnPWM_Output(TIM1, TRUE, FALSE);
    Bt_M23_Run(TIM1);

    Bt_M23_PortOutput_Cfg(TIM2, &stcBtCmpCfg);
    Bt_M23_EnPWM_Output(TIM2, TRUE, FALSE);
    Bt_M23_Run(TIM2);
}

void LedPWM_Init(void)
{
    App_LedPWM_PortCfg();
    App_LedPWM_TimerCfg();

    LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
    LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
}

/* 功能说明 */

void LedPWM_SetMode(breath_led_t* led, led_mode_t mode)
{
    led->mode = mode;
    led->dir = 1;
    led->tick = 0;
    led->stepDivCnt = 0;

    if (mode == LED_MODE_ON)
    {
        Led_PinToGpioOut(led->id);
        Led_SetLevel(led->id, true);
        led->duty = PWM_MAX_DUTY;
        return;
    }

    if (mode == LED_MODE_OFF)
    {
        Led_PinToGpioOut(led->id);
        Led_SetLevel(led->id, false);
        led->duty = 0;
        return;
    }

    /* 功能说明 */
    Led_PinToTimerAf(led->id);
    led->duty = 50;
    led->dir  = 1;
    LedPWM_Apply(led);
}

void LedPWM_EnterBreath(breath_led_t* led)
{
    LedPWM_SetMode(led, LED_MODE_BREATH);
}

/* 功能说明 */

void LedPWM_Update(breath_led_t* led)
{
    if (led->mode != LED_MODE_BREATH)
        return;

    if (!led->tick)
        return;

    led->tick = 0;

    led->stepDivCnt++;
    if (led->stepDivCnt < STEP_DIV)
        return;
    led->stepDivCnt = 0;

    led->duty += led->dir;

    if (led->duty >= PWM_MAX_DUTY)
    {
        led->duty = PWM_MAX_DUTY;
        led->dir = -1;
    }
    else if (led->duty == 0)
    {
        led->dir = 1;
    }

    LedPWM_Apply(led);
}

