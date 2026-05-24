#include "ddl.h"
#include "gpio.h"
#include "self_test.h"
#include "speak.h"
#include "buzzer.h"
#include "led_pwm.h"
#include "gui_includes.h"
#include "alarm_manager.h"
#include "lora.h"
#include "wdt.h"

#define SELFTEST_DEBUG 0

#if SELFTEST_DEBUG
#define SELFTEST_DBG(...) PrintfToUart(M0P_UART2, __VA_ARGS__)
#else
#define SELFTEST_DBG(...)
#endif

typedef struct {
    self_test_state_t state;
    uint16_t timer_100ms;
    uint16_t led_timer_100ms;
    uint8_t step;
    uint8_t led_phase;
    uint8_t motor_phase;
    uint8_t test_result;
} self_test_ctrl_t;

static self_test_ctrl_t g_self_test;
static uint8_t s_selftest_lora_enabled = 1;
static uint8_t s_last_debug_state = 0xFF;

static const char *SelfTest_StateName(self_test_state_t s)
{
    switch (s)
    {
    case SELF_TEST_IDLE:      return "IDLE";
    case SELF_TEST_SPEAKER:   return "SPEAKER";
    case SELF_TEST_VIBRATION: return "VIBRATION";
    case SELF_TEST_BUZZER:    return "BUZZER";
    case SELF_TEST_ALARM_LED: return "ALARM_LED";
    case SELF_TEST_LORA:      return "LORA";
    case SELF_TEST_COMPLETE:  return "COMPLETE";
    default:                  return "UNKNOWN";
    }
}

//static void SelfTest_DelayFeedMs(uint16_t ms)
//{
//    while (ms >= 10u)
//    {
//        delay1ms(10);
//        Wdt_Feed();
//        ms -= 10u;
//    }

//    if (ms > 0u)
//    {
//        delay1ms(ms);
//        Wdt_Feed();
//    }
//}

static uint8_t SelfTest_IsLoraSelected(void)
{
    OptionalSet_t opt;

    if (Flash_Read_OptionalSet(&opt) == 0)
    {
        return (opt.lora_enable != 0u) ? 1u : 0u;
    }

    return 0u;
}

// 功能说明
static void SelfTest_Speaker(void);
static void SelfTest_Vibration(void);
static void SelfTest_Buzzer(void);
static void SelfTest_AlarmLED(void);
static void SelfTest_LoRa(void);


/**
 * 功能说明
 */
void SelfTest_Init(void)
{
    g_self_test.state = SELF_TEST_IDLE;
    g_self_test.step = 0;
    g_self_test.led_phase = 0;
    g_self_test.motor_phase = 0;
    g_self_test.test_result = 0;
    g_self_test.timer_100ms = 0;
    g_self_test.led_timer_100ms = 0;

    WT588F_GPIO_Init();
    Motor_GPIO_Init();
    App_BuzzerPortCfg();
    LedPWM_Init();
}

/**
 * 功能说明
 */
static self_test_state_t SelfTest_NextState(self_test_state_t s)
{
    switch (s)
    {
    case SELF_TEST_SPEAKER:   return SELF_TEST_VIBRATION;
    case SELF_TEST_VIBRATION: return SELF_TEST_BUZZER;
    case SELF_TEST_BUZZER:    return SELF_TEST_ALARM_LED;
    case SELF_TEST_ALARM_LED: return s_selftest_lora_enabled ? SELF_TEST_LORA : SELF_TEST_COMPLETE;
    case SELF_TEST_LORA:      return SELF_TEST_COMPLETE;
    default:                  return SELF_TEST_COMPLETE;
    }
}

/**
 * 功能说明
 */
static void SelfTest_MarkPass(self_test_state_t s)
{
    switch (s)
    {
    case SELF_TEST_SPEAKER:
        g_self_test.test_result |= 0x01;
        g_struSys.ucState[0] = 1;
        break;

    case SELF_TEST_VIBRATION:
        g_self_test.test_result |= 0x02;
        g_struSys.ucState[1] = 1;
        break;

    case SELF_TEST_BUZZER:
        g_self_test.test_result |= 0x04;
        g_struSys.ucState[2] = 1;
        break;

    case SELF_TEST_ALARM_LED:
        g_self_test.test_result |= 0x08;
        g_struSys.ucState[3] = 1;
        break;

    case SELF_TEST_LORA:
        g_self_test.test_result |= 0x10;
        g_struSys.ucState[4] = 1;
        break;

    default:
        break;
    }
}

/**
 * 功能说明
 */
static void SelfTest_StopHardware(self_test_state_t s)
{
    switch (s)
    {
    case SELF_TEST_VIBRATION:
        MOTER_ST0P();
        break;

    case SELF_TEST_BUZZER:
        Buzzer_StopBeep();
        break;

    case SELF_TEST_ALARM_LED:
        LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
        LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
        break;

    case SELF_TEST_LORA:
        Lora_MD0_Set(0);
        delay1ms(50);
        break;

    default:
        break;
    }
}

/**
 * 功能说明
 */
void SelfTest_Start(void)
{
    AlarmManager_SetSelfTestActive(1);
    s_selftest_lora_enabled = SelfTest_IsLoraSelected();

    // 功能说明

    MOTER_ST0P();
    Buzzer_StopBeep();
    LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
    LedPWM_SetMode(&g_ledY, LED_MODE_OFF);

    g_self_test.state = SELF_TEST_SPEAKER;
    g_self_test.step = 0;
    g_self_test.led_phase = 0;
    g_self_test.motor_phase = 0;
    g_self_test.test_result = 0;
    g_self_test.timer_100ms = 0;
    g_self_test.led_timer_100ms = 0;

    g_struSys.ucState[0] = 0;
    g_struSys.ucState[1] = 0;
    g_struSys.ucState[2] = 0;
    g_struSys.ucState[3] = 0;
    g_struSys.ucState[4] = 0;
    s_last_debug_state = 0xFF;
    SELFTEST_DBG("[SELFTEST] start lora=%u state=%s\r\n",
                 (unsigned)s_selftest_lora_enabled,
                 SelfTest_StateName(g_self_test.state));
}

/**
 * 功能说明
 */
void SelfTest_Stop(void)
{
    SelfTest_StopHardware(g_self_test.state);

    MOTER_ST0P();
    Buzzer_StopBeep();
    LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
    LedPWM_SetMode(&g_ledY, LED_MODE_OFF);

    g_self_test.state = SELF_TEST_IDLE;
    g_self_test.step = 0;
    g_self_test.led_phase = 0;
    g_self_test.motor_phase = 0;
    g_self_test.timer_100ms = 0;
    g_self_test.led_timer_100ms = 0;

    AlarmManager_SetSelfTestActive(0);
    SELFTEST_DBG("[SELFTEST] stop -> %s\r\n", SelfTest_StateName(g_self_test.state));
}

/**
 * 功能说明
 */
void SelfTest_Task(void)
{
    Buzzer_Task();
    if (s_last_debug_state != (uint8_t)g_self_test.state)
    {
        s_last_debug_state = (uint8_t)g_self_test.state;
        SELFTEST_DBG("[SELFTEST] state=%s step=%u t=%u ledt=%u\r\n",
                     SelfTest_StateName(g_self_test.state),
                     (unsigned)g_self_test.step,
                     (unsigned)g_self_test.timer_100ms,
                     (unsigned)g_self_test.led_timer_100ms);
    }

    /* 功能说明 */
    if (!s_selftest_lora_enabled && g_self_test.state == SELF_TEST_LORA)
    {
        g_self_test.state = SELF_TEST_COMPLETE;
        g_self_test.step = 0;
        AlarmManager_SetSelfTestActive(0);
        return;
    }

    switch (g_self_test.state)
    {
    case SELF_TEST_SPEAKER:
        SelfTest_Speaker();
        break;

    case SELF_TEST_VIBRATION:
        SelfTest_Vibration();
        break;

    case SELF_TEST_BUZZER:
        SelfTest_Buzzer();
        break;

    case SELF_TEST_ALARM_LED:
        SelfTest_AlarmLED();
        break;

    case SELF_TEST_LORA:
        SelfTest_LoRa();
        break;

    case SELF_TEST_COMPLETE:
    default:
        break;
    }
}

/**
 * 功能说明
 * 功能说明
 */
uint8_t SelfTest_IsComplete(void)
{
    return (g_self_test.state == SELF_TEST_COMPLETE);
}

/**
 * 功能说明
 * 功能说明
 */
uint8_t SelfTest_GetResult(void)
{
    return g_self_test.test_result;
}

/**
 * 功能说明
 */
void SelfTest_KeyConfirm(void)
{
    if (g_self_test.state == SELF_TEST_IDLE || g_self_test.state == SELF_TEST_COMPLETE)
        return;

    SELFTEST_DBG("[SELFTEST] confirm on %s\r\n", SelfTest_StateName(g_self_test.state));

    SelfTest_StopHardware(g_self_test.state);
    MOTER_ST0P();
    SelfTest_MarkPass(g_self_test.state);

    g_self_test.state = SelfTest_NextState(g_self_test.state);
    g_self_test.step = 0;
    g_self_test.timer_100ms = 0;
    g_self_test.led_timer_100ms = 0;
    g_self_test.motor_phase = 0;

    /* 功能说明 */
    if (!s_selftest_lora_enabled && g_self_test.state == SELF_TEST_LORA)
    {
        g_self_test.state = SELF_TEST_COMPLETE;
    }

    if (g_self_test.state == SELF_TEST_COMPLETE)
        AlarmManager_SetSelfTestActive(0);
}

/**
 * 功能说明
 * 功能说明
 */
uint8_t SelfTest_IsWaitingForKey(void)
{
    return 0;
}

/**
 * 功能说明
 */
static void SelfTest_Speaker(void)
{
    switch (g_self_test.step)
    {
    case 0:
                // 功能说明
        SELFTEST_DBG("[SELFTEST] speaker step0 enter\r\n");
        g_self_test.timer_100ms = 0;
        g_self_test.step = 1;
        SELFTEST_DBG("[SELFTEST] speaker prep wait start\r\n");
        break;

    case 1:
        if (++g_self_test.timer_100ms >= 5)
        {
            WT588F_GPIO_Init();
            g_self_test.timer_100ms = 0;
            g_self_test.step = 2;
            SELFTEST_DBG("[SELFTEST] speaker gpio ready\r\n");
        }
        break;

    case 2:
        if (++g_self_test.timer_100ms >= 1)
        {
            WT588F_Play(0x00);
            g_self_test.timer_100ms = 0;
            g_self_test.step = 3;
            SELFTEST_DBG("[SELFTEST] speaker play sent\r\n");
        }
        break;

    case 3:
        if (++g_self_test.timer_100ms >= 50)
        {
            SelfTest_MarkPass(SELF_TEST_SPEAKER);
            g_self_test.state = SELF_TEST_VIBRATION;
            g_self_test.step = 0;
            g_self_test.motor_phase = 0;
            SELFTEST_DBG("[SELFTEST] speaker done -> vibration\r\n");
        }
        break;

    default:
        g_self_test.step = 0;
        break;
    }
}

/**
 * 功能说明
 */
static void SelfTest_Vibration(void)
{
    switch (g_self_test.step)
    {
    case 0:
        g_self_test.timer_100ms = 0;
        g_self_test.motor_phase = 0;
        MOTER_ST0P();
        g_self_test.step = 1;
        SELFTEST_DBG("[SELFTEST] speaker step->1\r\n");
        break;

    case 1:
        if (g_self_test.motor_phase >= 10)
            g_self_test.motor_phase = 0;

        if (g_self_test.motor_phase < 5)
            MOTER_START();
        else
            MOTER_ST0P();

        g_self_test.motor_phase++;
        if (g_self_test.motor_phase >= 10)
            g_self_test.motor_phase = 0;

        if (++g_self_test.timer_100ms >= 50)
        {
            MOTER_ST0P();
            g_self_test.motor_phase = 0;
            SelfTest_MarkPass(SELF_TEST_VIBRATION);
            g_self_test.state = SELF_TEST_BUZZER;
            g_self_test.step = 0;
        }
        break;

    default:
        g_self_test.step = 0;
        break;
    }
}

/**
 * 功能说明
 */
static void SelfTest_Buzzer(void)
{
    switch (g_self_test.step)
    {
    case 0:
        Buzzer_StartBeep(BUZZER_LONG_BEEP);
        g_self_test.timer_100ms = 0;
        g_self_test.step = 1;
        break;

    case 1:
        if (++g_self_test.timer_100ms >= 50)
        {
            Buzzer_StopBeep();
            SelfTest_MarkPass(SELF_TEST_BUZZER);
            g_self_test.state = SELF_TEST_ALARM_LED;
            g_self_test.step = 0;
        }
        break;

    default:
        g_self_test.step = 0;
        break;
    }
}

/**
 * 功能说明
 */
static void SelfTest_AlarmLED(void)
{
    switch (g_self_test.step)
    {
    case 0:
        g_self_test.timer_100ms = 0;
        g_self_test.led_timer_100ms = 0;
        g_self_test.led_phase = 0;
        g_self_test.step = 1;
        break;

    case 1:
        if (++g_self_test.led_timer_100ms >= 2)
        {
            g_self_test.led_timer_100ms = 0;
            g_self_test.led_phase ^= 1u;

            if (g_self_test.led_phase)
            {
                LedPWM_SetMode(&g_ledR, LED_MODE_ON);
                LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
            }
            else
            {
                LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
                LedPWM_SetMode(&g_ledY, LED_MODE_ON);
            }
        }

        if (++g_self_test.timer_100ms >= 50)
        {
            LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
            LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
            SelfTest_MarkPass(SELF_TEST_ALARM_LED);

            g_self_test.state = SelfTest_NextState(SELF_TEST_ALARM_LED);
            g_self_test.step = 0;
            if (g_self_test.state == SELF_TEST_COMPLETE)
            {
                AlarmManager_SetSelfTestActive(0);
            }
        }
        break;

    default:
        g_self_test.step = 0;
        break;
    }
}

/**
 * 功能说明
 * 功能说明
 */
static void SelfTest_LoRa(void)
{
    switch (g_self_test.step)
    {
    case 0:
        /* Give UI one short refresh window before blocking LoRa self-test. */
        g_self_test.timer_100ms = 0;
        g_self_test.step = 1;
        break;

    case 1:
        if (++g_self_test.timer_100ms < 2u)
        {
            break;
        }

        g_self_test.timer_100ms = 0;
        if (LoRa_SelfTest())
        {
            SelfTest_MarkPass(SELF_TEST_LORA);
        }

        g_self_test.step = 2;
        break;

    case 2:
        if (++g_self_test.timer_100ms < 2u)
        {
            break;
        }

        g_self_test.state = SELF_TEST_COMPLETE;
        g_self_test.step = 0;
        AlarmManager_SetSelfTestActive(0);
        break;

    default:
        g_self_test.state = SELF_TEST_COMPLETE;
        g_self_test.step = 0;
        AlarmManager_SetSelfTestActive(0);
        break;
    }
}

/*
LoRa 自检(当前不启用)建议：
- 最可靠：配套一个发射端/网关，在 5s 窗口内向本机发测试帧，本机收到后打勾。
- 仅单机：可只做“串口+射频模块在线”检测（读取版本/寄存器/AT 回应），但不能证明空口链路正常。
*/

