#include "alarm_manager.h"
#include "bsp_includes.h"
#include "interface.h"
#include "flash_manager.h"
#include "mid_key.h"
#include "tjc_gui_interface.h"
#include "adc_gase.h"

#ifndef MPU6050_DEBUG
#define MPU6050_DEBUG 0
#endif

#ifndef CHARGE_YELLOW_DEBUG
#define CHARGE_YELLOW_DEBUG 0
#endif
#ifndef O2_LORA_GUARD_DEBUG
#define O2_LORA_GUARD_DEBUG 0
#endif
#define CHARGE_YELLOW_UART  M0P_UART2

#if O2_LORA_GUARD_DEBUG
static void AM_O2LoraGuard_Debug(u8 ch)
{
    static u8 s_dbg_div[5] = {0};

    if (ch >= 5)
        return;

    if (++s_dbg_div[ch] >= 10)
    {
        s_dbg_div[ch] = 0;
        PrintfToUart(M0P_UART2, "O2G5 ch=%u\r\n", (unsigned)(ch + 1u));
    }
}
#else
#define AM_O2LoraGuard_Debug(ch) do { (void)(ch); } while (0)
#endif

// 功能说明
#define AM_LORA_RX_TIMEOUT_100MS   450u
#define AM_LORA_TX_INTERVAL_SEC        10u
#define AM_LORA_TX_QUICK_INTERVAL_SEC  8u
#define AM_LORA_TX_QUICK_FRAMES        1u

// 功能说明
#define AM_VOICE_LOOP_S            10u
#define AM_VOICE_GUARD_100MS       30u

// 功能说明
#define AM_AUDIO_BUZZER_PHASE_100MS  50u
#define AM_AUDIO_VOICE_HOLD_100MS    20u

/* 功能说明 */
#define AM_TEST_CONTINUOUS_BUZZER    0u

// 功能说明
#define VOICE_ID_GAS               0x01u
#define VOICE_ID_FALL              0x02u
#define VOICE_ID_SOS               0x03u
#define VOICE_ID_LORA              0x05u
#define VOICE_ID_LOWPOWER          0x04u

// 功能说明
#define LORA_ALARM_GAS             1u
#define LORA_ALARM_FALL            2u
#define LORA_ALARM_SOS             3u

typedef enum
{
    AM_RED_NONE = 0,
    AM_RED_GAS_LOW,
    AM_RED_GAS_OTHER,
    AM_RED_OTHER,
} am_red_profile_t;

#define AM_FLASH_ON_100MS          1u
#define AM_FLASH_OFF_GAS_LOW_100MS 4u
#define AM_FLASH_OFF_GAS_OTH_100MS 2u
#define AM_FLASH_OFF_OTH_100MS     1u

typedef struct
{
    // 功能说明
    u8 warn_state;

    // 功能说明
    u8 mute_latched;

    // 功能说明
    u8 gas_red;
    u8 gas_or_red;
    u8 fall_red;
    u8 lora_red;
    u8 sos_red;
    u8 gas_red_ch[5];

    u8 gas_log_active[5];
    u8 gas_log_last_type[5];

    // 功能说明
    u16 lora_rx_timeout_100ms;
    u16 lora_tx_timer_100ms;
    u8  lora_tx_cnt;
    u8  lora_tx_quick_left;

    // 功能说明
    u8  voice_tick_s;
    u16 voice_guard_100ms;

    // 功能说明
    u8  low_power_last;
    u8  low_voice_left;
    u8  low_voice_timer_s;

    // 功能说明
    u8  buzzer_should_on;
    u8  buzzer_mode;

    u8  red_profile_last;
    u8  led_on;
    u16 led_timer_100ms;

    // 功能说明
    u8  vib_phase;

    // 功能说明
    u8  audio_phase;
    u16 audio_timer_100ms;

    // 功能说明
    u8  last_warn_state;

    u8  boot_ready;
    u8  self_test_active;
} AlarmManagerState;

static AlarmManagerState g_am;

static u8 s_suppressed = 0;
static u8 s_any_key_pressed_last = 0;
static u8 s_lora_last_alarm_type = 0u;

static void am_clear_gas_red_ch(void)
{
    memset(g_am.gas_red_ch, 0, sizeof(g_am.gas_red_ch));
}

// 功能说明
static u8 am_any_key_pressed(void)
{
    return (u8)(bsp_key1_get() || bsp_key2_get() || bsp_key3_get());
}

// 功能说明
static u8 am_is_red(void)
{
    return (u8)(g_am.gas_red || g_am.gas_or_red || g_am.fall_red || g_am.lora_red || g_am.sos_red);
}

// 功能说明
static u8 am_is_lora_only_red(void)
{
    return (u8)(g_am.lora_red && !g_am.gas_red && !g_am.gas_or_red && !g_am.fall_red && !g_am.sos_red);
}

// 功能说明
static u8 am_pick_voice_id(void)
{
    if (g_am.gas_red || g_am.gas_or_red)  return VOICE_ID_GAS;
    if (g_am.fall_red) return VOICE_ID_FALL;
    if (g_am.sos_red)  return VOICE_ID_SOS;
    if (g_am.lora_red) return VOICE_ID_LORA;
    return VOICE_ID_GAS;
}

// 功能说明
static u8 am_pick_lora_alarm_type(void)
{
    if (g_am.gas_red || g_am.gas_or_red)  return LORA_ALARM_GAS;
    if (g_am.fall_red) return LORA_ALARM_FALL;
    if (g_am.sos_red)  return LORA_ALARM_SOS;
    return LORA_ALARM_GAS;
}

static am_red_profile_t am_pick_red_profile(void)
{
    if (g_am.fall_red || g_am.lora_red || g_am.sos_red)
        return AM_RED_OTHER;

    if (g_am.gas_or_red)
        return AM_RED_GAS_OTHER;

    u8 has_low = 0;
    u8 has_other = 0;

    for (u8 i = 0; i < 5; i++)
    {
        if (!g_am.gas_log_active[i])
            continue;

        if (g_am.gas_log_last_type[i] == ALARM_TYPE_LOW)
            has_low = 1;
        else
            has_other = 1;
    }

    if (has_other)
        return AM_RED_GAS_OTHER;

    if (has_low)
        return AM_RED_GAS_LOW;

    if (g_am.gas_red)
        return AM_RED_GAS_OTHER;

    return AM_RED_OTHER;
}

static u16 am_flash_off_ticks(am_red_profile_t p)
{
    switch (p)
    {
    case AM_RED_GAS_LOW:
        return AM_FLASH_OFF_GAS_LOW_100MS;
    case AM_RED_GAS_OTHER:
        return AM_FLASH_OFF_GAS_OTH_100MS;
    case AM_RED_OTHER:
    default:
        return AM_FLASH_OFF_OTH_100MS;
    }
}

static void am_apply_led(u8 warn_state, am_red_profile_t profile)
{
    static u8 s_ledy_last = 0xFFu;

    if (warn_state != 2)
    {
        g_am.red_profile_last = AM_RED_NONE;
        g_am.led_on = 0;
        g_am.led_timer_100ms = 0;

        LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
        LedPWM_SetMode(&g_ledY, (warn_state == 1) ? LED_MODE_ON : LED_MODE_OFF);
#if CHARGE_YELLOW_DEBUG
        if (s_ledy_last != ((warn_state == 1) ? 1u : 0u))
        {
            s_ledy_last = (warn_state == 1) ? 1u : 0u;
            PrintfToUart(CHARGE_YELLOW_UART, "YLED=%u ws=%u\r\n",
                         (unsigned)s_ledy_last,
                         (unsigned)warn_state);
        }
#endif
        return;
    }

    LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
#if CHARGE_YELLOW_DEBUG
    if (s_ledy_last != 0u)
    {
        s_ledy_last = 0u;
        PrintfToUart(CHARGE_YELLOW_UART, "YLED=0 ws=2\r\n");
    }
#endif

    if (g_am.last_warn_state != 2 || g_am.red_profile_last != (u8)profile)
    {
        g_am.red_profile_last = (u8)profile;
        g_am.led_on = 1;
        g_am.led_timer_100ms = AM_FLASH_ON_100MS;
        LedPWM_SetMode(&g_ledR, LED_MODE_ON);
        return;
    }

    if (g_am.led_timer_100ms > 0)
        g_am.led_timer_100ms--;

    if (g_am.led_timer_100ms == 0)
    {
        if (g_am.led_on)
        {
            g_am.led_on = 0;
            g_am.led_timer_100ms = am_flash_off_ticks(profile);
            LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
        }
        else
        {
            g_am.led_on = 1;
            g_am.led_timer_100ms = AM_FLASH_ON_100MS;
            LedPWM_SetMode(&g_ledR, LED_MODE_ON);
        }
    }
}

static void am_apply_vibration(u8 red_on)
{
    if (!red_on)
    {
        MOTER_ST0P();
        g_am.vib_phase = 0;
        return;
    }

    /* 功能说明 */
    if (g_am.vib_phase == 0)
        MOTER_START();
    else if (g_am.vib_phase == 5)
        MOTER_ST0P();

    g_am.vib_phase++;
    if (g_am.vib_phase >= 10)
        g_am.vib_phase = 0;
}

// 功能说明
// 功能说明
// 功能说明
// 功能说明
static void am_apply_buzzer(u8 red_on, am_red_profile_t profile)
{
    buzzer_mode_t mode;
    u8 low_power_beep = (u8)(g_low_power_debounced && !red_on);

    if (profile == AM_RED_GAS_LOW)
        mode = BUZZER_ALARM_GAS_LOW;
    else if (profile == AM_RED_GAS_OTHER)
        mode = BUZZER_ALARM_GAS_OTHER;
    else
        mode = BUZZER_ALARM_OTHER;

    if (!red_on)
    {
        if (low_power_beep && !g_am.mute_latched)
        {
            if (!g_am.buzzer_should_on || g_am.buzzer_mode != BUZZER_LOW_POWER_1HZ)
            {
                Buzzer_StartBeep(BUZZER_LOW_POWER_1HZ);
                g_am.buzzer_should_on = 1;
                g_am.buzzer_mode = BUZZER_LOW_POWER_1HZ;
            }
            g_am.audio_phase = 0;
            g_am.audio_timer_100ms = 0;
            return;
        }

        if (g_am.buzzer_should_on)
        {
            Buzzer_StopBeep();
            g_am.buzzer_should_on = 0;
        }
        g_am.buzzer_mode = BUZZER_IDLE;
        g_am.audio_phase = 0;
        g_am.audio_timer_100ms = 0;
        return;
    }

    if (g_am.mute_latched)
    {
        if (g_am.buzzer_should_on)
        {
            Buzzer_StopBeep();
            g_am.buzzer_should_on = 0;
        }
        g_am.buzzer_mode = BUZZER_IDLE;
        g_am.audio_timer_100ms = 0;
        return;
    }

#if AM_TEST_CONTINUOUS_BUZZER
    if (!g_am.buzzer_should_on || g_am.buzzer_mode != (u8)mode)
    {
        Buzzer_StartBeep(mode);
        g_am.buzzer_should_on = 1;
        g_am.buzzer_mode = (u8)mode;
    }
    g_am.audio_phase = 0;
    g_am.audio_timer_100ms = 0;
    return;
#endif

    if (!g_struParam.ucVoiceAlarmState)
    {
        g_am.audio_phase = 0;
        g_am.audio_timer_100ms = 0;

        if (!g_am.buzzer_should_on || g_am.buzzer_mode != (u8)mode)
        {
            Buzzer_StartBeep(mode);
            g_am.buzzer_should_on = 1;
            g_am.buzzer_mode = (u8)mode;
        }
        return;
    }

    if (g_am.last_warn_state != 2)
    {
        g_am.audio_phase = 0;
        g_am.audio_timer_100ms = AM_AUDIO_BUZZER_PHASE_100MS;
    }

    if (g_am.audio_timer_100ms > 0)
        g_am.audio_timer_100ms--;

    if (g_am.audio_phase == 0)
    {
        if (!g_am.buzzer_should_on || g_am.buzzer_mode != (u8)mode)
        {
            Buzzer_StartBeep(mode);
            g_am.buzzer_should_on = 1;
            g_am.buzzer_mode = (u8)mode;
        }

        if (g_am.audio_timer_100ms == 0 && g_am.voice_guard_100ms == 0)
        {
            WT588F_Play(am_pick_voice_id());
            g_am.voice_guard_100ms = AM_VOICE_GUARD_100MS;

            if (g_am.buzzer_should_on)
            {
                Buzzer_StopBeep();
                g_am.buzzer_should_on = 0;
                g_am.buzzer_mode = BUZZER_IDLE;
            }
            g_am.buzzer_mode = BUZZER_IDLE;

            g_am.audio_phase = 1;
            g_am.audio_timer_100ms = AM_AUDIO_VOICE_HOLD_100MS;
        }
    }
    else
    {
        if (g_am.buzzer_should_on)
        {
            Buzzer_StopBeep();
            g_am.buzzer_should_on = 0;
        }
        g_am.buzzer_mode = BUZZER_IDLE;

        if (g_am.audio_timer_100ms == 0)
        {
            g_am.audio_phase = 0;
            g_am.audio_timer_100ms = AM_AUDIO_BUZZER_PHASE_100MS;
        }
    }
}

// 功能说明
// 功能说明
// 功能说明
// 功能说明
// 功能说明
static void am_update_warn_state(void)
{
    u8 red = am_is_red();

    if (red)
        g_am.warn_state = 2;
    else
        g_am.warn_state = if_has_channel_warn() ? 1 : 0;

    if (g_am.warn_state != 2)
    {
        g_am.voice_tick_s = 0;
    }

}

static void am_update_gas_or_red(void)
{
    u8 red = 0;

    for (u8 i = 0; i < 5; i++)
    {
        if (g_struParam.struChannel[i].channelState == 0)
            continue;

        if (g_struParam.struChannel[i].alarmMode == 0)
            continue;

        if (EtoWarmup_IsActive(i))
            continue;

        if (GasSensor_IsOxygenRuntimeChannel(i) && LoraAdcGuard_RecentlyActive())
        {
            AM_O2LoraGuard_Debug(i);
            continue;
        }

        if (GasSensor_IsOverRange(i))
        {
            red = 1;
            g_am.gas_red_ch[i] = 1;
        }
    }

    g_am.gas_or_red = red;
}

static u8 am_is_oxygen_mode(uint8_t i)
{
    return (u8)(g_sensors[i].flag_updown == WORK_MODE_OXYGEN);
}

static u8 am_is_gas_threshold_abnormal(uint8_t i, float v, u8 *type_out)
{
    float hi = g_sensors[i].high_alarm;
    float lo = g_sensors[i].low_alarm;

    if (am_is_oxygen_mode(i))
    {
        if (v >= hi)
        {
            if (type_out) *type_out = ALARM_TYPE_HIGH;
            return 1;
        }

        if (v <= lo)
        {
            if (type_out) *type_out = ALARM_TYPE_LOW;
            return 1;
        }

        return 0;
    }

    if (v >= hi)
    {
        if (type_out) *type_out = ALARM_TYPE_HIGH;
        return 1;
    }

    if (v >= lo)
    {
        if (type_out) *type_out = ALARM_TYPE_LOW;
        return 1;
    }

    return 0;
}

// 功能说明
// 功能说明
// 功能说明
// 功能说明
static void am_update_gas_red(void)
{
    u8 red = 0;
    u8 prev_red_ch[5];

    memcpy(prev_red_ch, g_am.gas_red_ch, sizeof(prev_red_ch));
    am_clear_gas_red_ch();

    for (u8 i = 0; i < 5; i++)
    {
        if (g_struParam.struChannel[i].channelState == 0)
            continue;

        if (g_struParam.struChannel[i].alarmMode == 0)
            continue;

        if (EtoWarmup_IsActive(i))
            continue;

        if (GasSensor_IsOxygenRuntimeChannel(i) && LoraAdcGuard_RecentlyActive())
        {
            AM_O2LoraGuard_Debug(i);
            if (prev_red_ch[i])
            {
                red = 1;
                g_am.gas_red_ch[i] = 1;
            }
            continue;
        }

        float v = g_struSys.gapConcentration[i];
        if (am_is_gas_threshold_abnormal(i, v, NULL))
        {
            red = 1;
            g_am.gas_red_ch[i] = 1;
            continue;
        }

        if (READ_BIT(g_sysFlag, SYS_TWA))
        {
            float twa = GasSensor_GetTwa(i);
            if (twa > g_sensors[i].twa)
            {
                red = 1;
                g_am.gas_red_ch[i] = 1;
                continue;
            }
        }

        if (READ_BIT(g_sysFlag, SYS_STEL))
        {
            float stel = GasSensor_GetStel(i);
            if (stel > g_sensors[i].stel)
            {
                red = 1;
                g_am.gas_red_ch[i] = 1;
                continue;
            }
        }
    }

    g_am.gas_red = red;
}

u8 AlarmManager_IsGasChannelRed(u8 ch)
{
    if (ch >= 5)
        return 0;

    return g_am.gas_red_ch[ch] ? 1 : 0;
}

static void am_update_gas_alarm_log(void)
{
    CALENDAR_T cal;
    if (if_rtc_get(&cal) != 0)
        memset(&cal, 0, sizeof(cal));

    for (u8 i = 0; i < 5; i++)
    {
        if (g_struParam.struChannel[i].channelState == 0)
            continue;

        if (g_struParam.struChannel[i].alarmMode == 0)
            continue;

        if (EtoWarmup_IsActive(i))
            continue;

        if (GasSensor_IsOxygenRuntimeChannel(i) && LoraAdcGuard_RecentlyActive())
        {
            AM_O2LoraGuard_Debug(i);
            continue;
        }

        float v = g_struSys.gapConcentration[i];

        u8 abnormal = 0;
        u8 type = 0;
        float log_v = v;

        if (GasSensor_IsOverRange(i))
        {
            abnormal = 1;
            type = ALARM_TYPE_OR;
        }

#if 0
        const float hyst = 0.5f;
        if (!abnormal && v > (hi + hyst))
        {
            abnormal = 1;
            type = ALARM_TYPE_HIGH;
        }
        else if (!abnormal && v < (lo - hyst))
        {
            abnormal = 1;
            type = ALARM_TYPE_LOW;
        }
#else
        if (!abnormal && am_is_gas_threshold_abnormal(i, v, &type))
        {
            abnormal = 1;
        }
#endif

        if (!abnormal && READ_BIT(g_sysFlag, SYS_STEL))
        {
            float stel = GasSensor_GetStel(i);
            if (stel > g_sensors[i].stel)
            {
                abnormal = 1;
                type = ALARM_TYPE_STEL;
                log_v = stel;
            }
        }

        if (!abnormal && READ_BIT(g_sysFlag, SYS_TWA))
        {
            float twa = GasSensor_GetTwa(i);
            if (twa > g_sensors[i].twa)
            {
                abnormal = 1;
                type = ALARM_TYPE_TWA;
                log_v = twa;
            }
        }

        if (!abnormal)
        {
            g_am.gas_log_active[i] = 0;
            g_am.gas_log_last_type[i] = 0;
            continue;
        }

        if (!g_am.gas_log_active[i] || g_am.gas_log_last_type[i] != type)
        {
            Alarm_Push(i, type, log_v,
                       cal.year, cal.month, cal.day,
                       cal.hour, cal.minute, cal.second);
            g_am.gas_log_active[i] = 1;
            g_am.gas_log_last_type[i] = type;
        }
    }
}

// 功能说明
// 功能说明
// 功能说明
// 功能说明
static void am_handle_low_power_voice(void)
{
    u8 p = g_low_power_debounced ? 1u : 0u;

    if (p == 1 && g_am.warn_state != 2)
    {
        if (g_am.low_power_last != 1)
        {
            g_am.low_voice_left = 3;
            g_am.low_voice_timer_s = 0;
        }

        if (g_am.low_voice_timer_s > 0)
        {
            g_am.low_voice_timer_s--;
        }
        else
        {
            if (g_am.low_voice_left > 0 && g_am.voice_guard_100ms == 0 && !g_am.mute_latched)
            {
                WT588F_Play(VOICE_ID_LOWPOWER);
                g_am.voice_guard_100ms = AM_VOICE_GUARD_100MS;
                g_am.low_voice_left--;
                g_am.low_voice_timer_s = AM_VOICE_LOOP_S;
                Buzzer_StopBeep();
                g_am.buzzer_should_on = 0;
            }
        }
    }
    else
    {
        if (p != 1)
        {
            g_am.low_voice_left = 0;
            g_am.low_voice_timer_s = 0;
        }
    }

    g_am.low_power_last = p;
}


// 功能说明
void AlarmManager_Init(void)
{
    memset(&g_am, 0, sizeof(g_am));
    s_suppressed = 0;
    s_any_key_pressed_last = 0;
    s_lora_last_alarm_type = 0u;
    g_am.lora_tx_timer_100ms = 0;
    g_am.lora_tx_quick_left = 0u;
    g_am.last_warn_state = 0;
}

void AlarmManager_SetSuppressed(u8 on)
{
    u8 want = on ? 1 : 0;
    if (s_suppressed == want)
        return;

    s_suppressed = want;

    if (s_suppressed)
    {
        Buzzer_StopBeep();
        g_am.buzzer_should_on = 0;
        g_am.buzzer_mode = BUZZER_IDLE;
        MOTER_ST0P();
        LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
        LedPWM_SetMode(&g_ledY, LED_MODE_OFF);

        g_am.warn_state = 0;
        g_am.last_warn_state = 0;
        g_am.mute_latched = 0;

        g_am.gas_red = 0;
        g_am.gas_or_red = 0;
        am_clear_gas_red_ch();
        g_am.fall_red = 0;
        g_am.lora_red = 0;
        g_am.sos_red = 0;

        g_am.lora_rx_timeout_100ms = 0;
        g_am.lora_tx_timer_100ms = 0;
        g_am.lora_tx_quick_left = 0u;
        s_lora_last_alarm_type = 0u;

        g_am.voice_guard_100ms = 0;
        g_am.audio_phase = 0;
        g_am.audio_timer_100ms = 0;
        g_am.vib_phase = 0;
        g_am.red_profile_last = AM_RED_NONE;
        g_am.led_on = 0;
        g_am.led_timer_100ms = 0;

        memset(g_am.gas_log_active, 0, sizeof(g_am.gas_log_active));
        memset(g_am.gas_log_last_type, 0, sizeof(g_am.gas_log_last_type));
    }
    else
    {
        g_am.last_warn_state = 0xFFu;
    }
}

u8 AlarmManager_IsSuppressed(void)
{
    return s_suppressed;
}

// 功能说明
// 功能说明
// 功能说明
// 功能说明
// 功能说明
// 功能说明
void AlarmManager_Tick100ms(void)
{
    if (g_am.self_test_active)
    {
        am_clear_gas_red_ch();

        if (g_am.voice_guard_100ms > 0)
            g_am.voice_guard_100ms--;

        am_update_warn_state();
        g_am.last_warn_state = g_am.warn_state;
        return;
    }

    if (s_suppressed)
    {
        am_clear_gas_red_ch();

        Buzzer_StopBeep();
        g_am.buzzer_should_on = 0;
        g_am.buzzer_mode = BUZZER_IDLE;
        MOTER_ST0P();
        LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
        LedPWM_SetMode(&g_ledY, LED_MODE_OFF);

        if (g_am.voice_guard_100ms > 0)
            g_am.voice_guard_100ms--;

        if (g_am.lora_red)
        {
            if (g_am.lora_rx_timeout_100ms > 0)
            {
                g_am.lora_rx_timeout_100ms--;
                if (g_am.lora_rx_timeout_100ms == 0)
                    g_am.lora_red = 0;
            }
            else
            {
                g_am.lora_red = 0;
            }
        }

        am_update_warn_state();
        g_am.last_warn_state = g_am.warn_state;
        return;
    }

    if (!g_am.boot_ready)
    {
        Buzzer_StopBeep();
        g_am.buzzer_should_on = 0;
        g_am.buzzer_mode = BUZZER_IDLE;
        MOTER_ST0P();
        LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
        LedPWM_SetMode(&g_ledY, LED_MODE_OFF);

        g_am.warn_state = 0;
        g_am.last_warn_state = 0;
        g_am.mute_latched = 0;

        g_am.gas_red = 0;
        g_am.gas_or_red = 0;
        am_clear_gas_red_ch();
        g_am.fall_red = 0;
        g_am.lora_red = 0;
        g_am.sos_red = 0;

        g_am.lora_rx_timeout_100ms = 0;
        g_am.lora_tx_timer_100ms = 0;
        g_am.lora_tx_quick_left = 0u;
        s_lora_last_alarm_type = 0u;

        g_am.voice_guard_100ms = 0;
        g_am.audio_phase = 0;
        g_am.audio_timer_100ms = 0;
        g_am.vib_phase = 0;
        g_am.red_profile_last = AM_RED_NONE;
        g_am.led_on = 0;
        g_am.led_timer_100ms = 0;

        memset(g_am.gas_log_active, 0, sizeof(g_am.gas_log_active));
        memset(g_am.gas_log_last_type, 0, sizeof(g_am.gas_log_last_type));
        return;
    }

    if (g_am.voice_guard_100ms > 0)
        g_am.voice_guard_100ms--;

    if (g_am.lora_red)
    {
        if (g_am.lora_rx_timeout_100ms > 0)
        {
            g_am.lora_rx_timeout_100ms--;
            if (g_am.lora_rx_timeout_100ms == 0)
                g_am.lora_red = 0;
        }
        else
        {
            g_am.lora_red = 0;
        }
    }

    u8 any_key_pressed = am_any_key_pressed();
    u8 any_key_pressed_edge = (u8)(any_key_pressed && !s_any_key_pressed_last);
    s_any_key_pressed_last = any_key_pressed;

    if (!g_am.gas_red && any_key_pressed_edge)
    {
        u8 cleared = 0;

        if (g_am.fall_red)
        {
            g_am.fall_red = 0;
            cleared = 1;
        }

        if (g_am.lora_red)
        {
            g_am.lora_red = 0;
            g_am.lora_rx_timeout_100ms = 0;
            cleared = 1;
        }

        if (cleared)
        {
            /* 功能说明 */
        }
    }

    am_update_warn_state();

    if (g_am.warn_state == 0 && g_am.last_warn_state != 0)
    {
        memset(g_am.gas_log_active, 0, sizeof(g_am.gas_log_active));
        memset(g_am.gas_log_last_type, 0, sizeof(g_am.gas_log_last_type));
    }

    if (g_am.warn_state == 2)
    {
        u8 lora_alarm_type = am_pick_lora_alarm_type();

        if (g_am.last_warn_state != 2)
        {
            g_am.lora_tx_timer_100ms = 0;
            g_am.lora_tx_quick_left = 0u;
            s_lora_last_alarm_type = 0u;
        }

        if (!am_is_lora_only_red())
        {
            /* 最小优化：首次进入红色报警态，或报警类型变化时，立即发送一帧。 */
            if (s_lora_last_alarm_type != lora_alarm_type)
            {
                u8 next_cnt = (u8)(g_am.lora_tx_cnt + 1u);
                u8 sent = LoRa_Send_Alarm(LoRa_GetNodeId(), lora_alarm_type, next_cnt);
                if (sent)
                {
                    g_am.lora_tx_cnt = next_cnt;
                    g_am.lora_tx_timer_100ms = AM_LORA_TX_QUICK_INTERVAL_SEC;
                    g_am.lora_tx_quick_left = (AM_LORA_TX_QUICK_FRAMES > 0u) ? (AM_LORA_TX_QUICK_FRAMES - 1u) : 0u;
                    s_lora_last_alarm_type = lora_alarm_type;
                }
                else
                {
                    g_am.lora_tx_timer_100ms = 0u;
                }
            }
            else
            if (g_am.lora_tx_timer_100ms > 0)
            {
                g_am.lora_tx_timer_100ms--;
            }
            else
            {
                u8 next_cnt = (u8)(g_am.lora_tx_cnt + 1u);
                u8 sent = LoRa_Send_Alarm(LoRa_GetNodeId(), lora_alarm_type, next_cnt);
                if (sent)
                {
                    g_am.lora_tx_cnt = next_cnt;
                    s_lora_last_alarm_type = lora_alarm_type;

                    if (g_am.lora_tx_quick_left > 0u)
                    {
                        g_am.lora_tx_timer_100ms = AM_LORA_TX_QUICK_INTERVAL_SEC;
                        g_am.lora_tx_quick_left--;
                    }
                    else
                    {
                        g_am.lora_tx_timer_100ms = AM_LORA_TX_INTERVAL_SEC;
                    }
                }
                else
                {
                    g_am.lora_tx_timer_100ms = 0u;
                }
            }
        }
    }
    else
    {
        g_am.lora_tx_timer_100ms = 0;
        g_am.lora_tx_quick_left = 0u;
        s_lora_last_alarm_type = 0u;
    }

    am_red_profile_t profile = AM_RED_NONE;
    if (g_am.warn_state == 2)
        profile = am_pick_red_profile();

    am_apply_led(g_am.warn_state, profile);
    am_apply_buzzer((u8)(g_am.warn_state == 2), profile);
    am_apply_vibration((u8)(g_am.warn_state == 2));

    g_am.last_warn_state = g_am.warn_state;
}

// 功能说明
// 功能说明
// 功能说明
// 功能说明
// 功能说明
void AlarmManager_Tick1s(void)
{
    if (!g_am.boot_ready)
    {
        am_clear_gas_red_ch();
        (void)MPU6050_PopFallEvent();
        return;
    }

    if (g_am.self_test_active)
    {
        am_clear_gas_red_ch();
        (void)MPU6050_PopFallEvent();
        am_update_warn_state();
        g_am.last_warn_state = g_am.warn_state;
        return;
    }

    if (s_suppressed)
    {
        am_update_gas_red();
        am_update_gas_or_red();
        am_clear_gas_red_ch();
        am_update_gas_alarm_log();

        if (g_struParam.ucFallAlarmState)
        {
            u8 ev = MPU6050_PopFallEvent();
#if MPU6050_DEBUG
            PrintfToUart(M0P_UART2, "[FALL] POP event=%u enable=%u\r\n",
                (unsigned)ev, (unsigned)g_struParam.ucFallAlarmState);
#endif
            if (ev)
                g_am.fall_red = 1;
        }
        else
        {
            (void)MPU6050_PopFallEvent();
        }

        am_update_warn_state();
        g_am.last_warn_state = g_am.warn_state;
        return;
    }

    am_update_gas_red();
    am_update_gas_or_red();
    am_update_gas_alarm_log();

    if (g_struParam.ucFallAlarmState)
    {
        u8 ev = MPU6050_PopFallEvent();
#if MPU6050_DEBUG
        PrintfToUart(M0P_UART2, "[FALL] POP event=%u enable=%u\r\n",
            (unsigned)ev, (unsigned)g_struParam.ucFallAlarmState);
#endif
        if (ev)
            g_am.fall_red = 1;
    }

    am_update_warn_state();

    if (!g_am.self_test_active)
        am_handle_low_power_voice();
}

u8 AlarmManager_GetWarnState(void)
{
    if (!g_am.boot_ready)
        return 0;

    return g_am.warn_state;
}

u8 AlarmManager_IsFallRed(void)
{
    if (!g_am.boot_ready)
        return 0u;

    return g_am.fall_red ? 1u : 0u;
}

u8 AlarmManager_IsSelfTestActive(void)
{
    return g_am.self_test_active ? 1u : 0u;
}

void AlarmManager_SetBootReady(u8 ready)
{
    if (ready)
    {
        if (g_am.boot_ready)
            return;

        g_am.boot_ready = 1;
        g_am.warn_state = 0;
        g_am.last_warn_state = 0;
        g_am.mute_latched = 0;

        g_am.gas_red = 0;
        g_am.gas_or_red = 0;
        am_clear_gas_red_ch();
        g_am.fall_red = 0;
        g_am.lora_red = 0;
        g_am.sos_red = 0;

        g_am.lora_rx_timeout_100ms = 0;
        g_am.lora_tx_timer_100ms = 0;
        g_am.lora_tx_quick_left = 0u;

        g_am.voice_guard_100ms = 0;
        g_am.audio_phase = 0;
        g_am.audio_timer_100ms = 0;
        g_am.vib_phase = 0;

        Buzzer_StopBeep();
        g_am.buzzer_should_on = 0;
        g_am.buzzer_mode = BUZZER_IDLE;
        MOTER_ST0P();
        LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
        LedPWM_SetMode(&g_ledY, LED_MODE_OFF);

        memset(g_am.gas_log_active, 0, sizeof(g_am.gas_log_active));
        memset(g_am.gas_log_last_type, 0, sizeof(g_am.gas_log_last_type));
        return;
    }

    g_am.boot_ready = 0;
    am_clear_gas_red_ch();
}

void AlarmManager_SetSelfTestActive(u8 on)
{
    if (on)
    {
        g_am.self_test_active = 1;
        am_clear_gas_red_ch();

        Buzzer_StopBeep();
        g_am.buzzer_should_on = 0;
        MOTER_ST0P();
        g_am.vib_phase = 0;
        LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
        LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
        g_am.audio_phase = 0;
        g_am.audio_timer_100ms = 0;
        g_am.voice_guard_100ms = 0;
        g_am.buzzer_mode = BUZZER_IDLE;
        g_am.red_profile_last = AM_RED_NONE;
        g_am.led_on = 0;
        g_am.led_timer_100ms = 0;
        return;
    }

    if (g_am.self_test_active)
    {
        g_am.self_test_active = 0;
        g_am.last_warn_state = 0xFFu;
    }
}

// 功能说明
void AlarmManager_SetMuteLatched(u8 on)
{
    g_am.mute_latched = on ? 1 : 0;

    if (g_am.mute_latched)
    {
        Buzzer_StopBeep();
        g_am.buzzer_should_on = 0;
        g_am.buzzer_mode = BUZZER_IDLE;
    }
}

void AlarmManager_ToggleMuteLatched(void)
{
    g_am.mute_latched = g_am.mute_latched ? 0 : 1;
}

u8 AlarmManager_IsMuteLatched(void)
{
    return g_am.mute_latched;
}

// 功能说明
void AlarmManager_OnLoRaRx(const AlarmMsg_t *msg)
{
    if (!g_am.boot_ready)
        return;

    if (!msg)
        return;

    if (msg->alarm == 0)
        return;

    g_am.lora_red = 1;
    g_am.lora_rx_timeout_100ms = AM_LORA_RX_TIMEOUT_100MS;
}

void AlarmManager_SetSos(u8 on)
{
    if (!g_am.boot_ready)
    {
        g_am.sos_red = 0;
        return;
    }

    g_am.sos_red = on ? 1 : 0;
}


