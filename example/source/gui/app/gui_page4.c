#include "gui_includes.h"
#include "alarm_manager.h"
#include "tjc_gui_interface.h"
#include <string.h>

#include "adc_gase.h"
#define PAGE4_KEY_DEBUG 0
#define PAGE4_REFRESH_DEBUG 0

extern volatile uint32_t g_tick_10ms;

extern uint8_t WakeTraceWindowActive(void);
extern uint8_t WakeTracePage4Active(void);
extern void WakeTracePage4Done(void);

extern volatile uint8_t g_sensor_expired;
extern volatile uint8_t g_sensor_expired_mask;
extern volatile uint8_t g_sensor_life_prompt_shown;
extern volatile uint8_t g_sensor_fault_detection_disabled;

  uint8_t s_page4_entered_once = 0;
static uint8_t s_need_sensor_life_prompt = 0;

#define PAGE4_SOS_LONG_TICKS 30u
#define OXYGEN_NORMAL_DISPLAY_VALUE       20.9f
#define OXYGEN_NORMAL_DISPLAY_DEADBAND    0.45f

static uint16_t s_page4_sos_long_cnt = 0;
static uint8_t s_page4_sos_long_handled = 0;
static uint8_t s_page4_sos_state = 0;
static uint8_t s_page4_first_1s_logged = 0;
static uint8_t s_page4_sos_long_latched = 0;
static uint32_t s_page4_key_guard_until_10ms = 0;
static uint32_t s_page4_popup_block_until_10ms = 0;
static uint8_t s_page4_popup_wait_key_release = 0;
static volatile uint8_t s_page4_tick_100ms = 0;
static uint8_t s_page4_heavy_refresh_ticks = 0;
static uint8_t s_page4_heavy_refresh_suppress_100ms = 0;
static uint8_t s_page4_last_eto_warmup_mask = 0xFFu;

static const char *szAirPump[] = {
    "SOS",
    "SOS",
};

static const char *szMenu[] = {
    "菜单",
    "Menu",
};

static const char *szBeepOn[] = {
    "有声",
    "Sound",
};

static const char *szBeepMute[] = {
    "静音",
    "Mute",
};

static const char *szPreheat[] = {
    "预热",
    "Preheat",
};

enum
{
    PAGE4_TXT_WARN = 1,
    PAGE4_IMG_POWER,
    PAGE4_BTN_AIRPUMP,
    PAGE4_BTN_MENU,
    PAGE4_BTN_BEEP,
    PAGE4_TXT_GAP1,
    PAGE4_TXT_GAP2,
    PAGE4_TXT_GAP3,
    PAGE4_TXT_GAP4,
    PAGE4_TXT_GAP5,
    PAGE4_FLOAT_CONCENTRATION1,
    PAGE4_FLOAT_CONCENTRATION2,
    PAGE4_FLOAT_CONCENTRATION3,
    PAGE4_FLOAT_CONCENTRATION4,
    PAGE4_FLOAT_CONCENTRATION5,
    PAGE4_TXT_UNIT1,
    PAGE4_TXT_UNIT2,
    PAGE4_TXT_UNIT3,
    PAGE4_TXT_UNIT4,
    PAGE4_TXT_UNIT5,
    PAGE4_TXT_TIME,
};
static u8 page4_calc_int_digits_from_range(u16 range)
{
    if (range == 0)
        return 2;

    u8 digits = 1;
    while (range >= 10)
    {
        range /= 10;
        digits++;
    }

    if (digits < 2)
        digits = 2;
    if (digits > 5)
        digits = 5;

    return digits;
}

static float page4_clamp_conc_to_range(float conc, u16 range)
{
    if (range == 0)
        return conc;

    if (conc > (float)range)
        return (float)range;

    return conc;
}

static u8 gui_page4_get_int_digits(float value)
{
    if (!(value == value))
        return 1;

    if (value < 0.0f)
        value = -value;

    if (value < 10.0f)       return 1;
    if (value < 100.0f)      return 2;
    if (value < 1000.0f)     return 3;
    if (value < 10000.0f)    return 4;
    if (value < 100000.0f)   return 5;
    return 6;
}

static void gui_page4_refresh_beep_text(void)
{
    const char *text = AlarmManager_IsMuteLatched() ?
                       szBeepMute[g_struParam.ucLanguage] :
                       szBeepOn[g_struParam.ucLanguage];

    tjc_txt_set_text_with_id(PAGE4_BTN_BEEP, text);
}

static void gui_page4_set_channel_gas_name(uint8_t ch)
{
    const char *text;
    static char name_buf[GAS_NAME_SIZE];

    if (EtoWarmup_IsActive(ch))
    {
        text = szPreheat[g_struParam.ucLanguage];
    }
    else
    {
        UI_GetChannelGasNameOnlyText(ch, name_buf, sizeof(name_buf));
        text = name_buf;
    }

    tjc_txt_set_text_with_id(PAGE4_TXT_GAP1 + ch, "%s", text);
}

static u8 page4_is_oxygen_mode(uint8_t ch)
{
    return (u8)(g_struParam.struChannel[ch].workModeIndex == WORK_MODE_OXYGEN);
}

static u8 page4_is_name_token_o2(const char *name)
{
    const char *p;

    if (name == NULL)
        return 0u;

    /* Accept standalone token O2 only, avoid CO2/SO2/NO2 false positives. */
    p = strstr(name, "O2");
    while (p != NULL)
    {
        char prev = (p == name) ? '\0' : *(p - 1);
        char next = *(p + 2);
        uint8_t prev_is_cn_comma = (uint8_t)((p - name >= 3) &&
            (unsigned char)*(p - 3) == 0xEFu &&
            (unsigned char)*(p - 2) == 0xBCu &&
            (unsigned char)*(p - 1) == 0x8Cu);
        u8 prev_ok = (u8)((prev == '\0') || (prev == ',') || (prev == ' ') || prev_is_cn_comma);
        uint8_t next_is_cn_comma = (uint8_t)((unsigned char)next == 0xEFu &&
            *(p + 3) != '\0' && (unsigned char)*(p + 3) == 0xBCu &&
            *(p + 4) != '\0' && (unsigned char)*(p + 4) == 0x8Cu);
        u8 next_ok = (u8)((next == '\0') || (next == ',') || (next == ' ') || next_is_cn_comma);
        if (prev_ok && next_ok)
            return 1u;
        p = strstr(p + 2, "O2");
    }

    return 0u;
}

static u8 page4_is_oxygen_name(uint8_t ch)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
    const char *name = NULL;

    if (ch >= uiChMax)
        return 0u;

    name = g_sensors[ch].gas_name;
    if (name == NULL || name[0] == '\0')
        name = gc_szGapName[g_struParam.struChannel[ch].gapIndex][0];

    if (name == NULL)
        return 0u;

    if (strstr(name, "氧气") != NULL)
        return 1u;

    return page4_is_name_token_o2(name);
}

static u8 gui_page4_is_oxygen_channel(uint8_t ch)
{
    return (u8)(page4_is_oxygen_mode(ch) && page4_is_oxygen_name(ch));
}

static float gui_page4_get_display_concentration(uint8_t ch, float conc)
{
    if (gui_page4_is_oxygen_channel(ch))
    {
        if ((conc >= (OXYGEN_NORMAL_DISPLAY_VALUE - OXYGEN_NORMAL_DISPLAY_DEADBAND)) &&
            (conc <= (OXYGEN_NORMAL_DISPLAY_VALUE + OXYGEN_NORMAL_DISPLAY_DEADBAND)))
        {
            return OXYGEN_NORMAL_DISPLAY_VALUE;
        }
    }

    return conc;
}

static u8 page4_is_display_red(uint8_t ch)
{
    return AlarmManager_IsGasChannelRed(ch);
}

static void gui_page4_refresh_expired_channels_on_enter(void)
{
    uint8_t mask = 0U;

    for (uint8_t ch = 0; ch < 5; ch++)
    {
        /* 兼容多来源使能位：任一为启用即参与到期提示 */
        if ((g_struParam.struChannel[ch].channelState == 0U) &&
            (g_sensors[ch].channel_enable == 0U) &&
            (g_sensors[ch].work_enable == 0U))
        {
            continue;
        }

        if (SensorLife_IsExpired(ch))
        {
            mask |= (uint8_t)(1U << ch);
        }
    }

    g_sensor_expired_mask = mask;
    g_sensor_expired = (mask != 0U) ? 1U : 0U;
}

void gui_page4_reset_prompt_state(void)
{
    s_page4_entered_once = 0;
    s_need_sensor_life_prompt = 0;
    s_page4_sos_long_cnt = 0;
    s_page4_sos_long_handled = 0;
    s_page4_first_1s_logged = 0;
    s_page4_sos_long_latched = 0;
}

void gui_page4_block_key_after_popup(uint16_t ms)
{
    uint32_t ticks = (uint32_t)((ms + 9u) / 10u);
    if (ticks == 0u)
        ticks = 1u;
    s_page4_popup_block_until_10ms = g_tick_10ms + ticks;
    s_page4_popup_wait_key_release = 1u;
}

void gui_page4_suppress_heavy_refresh_100ms(uint8_t ticks)
{
    s_page4_heavy_refresh_suppress_100ms = ticks;
    s_page4_heavy_refresh_ticks = 0u;
    s_page4_tick_100ms = 0u;
}

void gui_page4_tick_100ms(void)
{
    if (s_page4_tick_100ms < 20u)
    {
        s_page4_tick_100ms++;
    }

    if (s_page4_heavy_refresh_suppress_100ms > 0u)
    {
        s_page4_heavy_refresh_suppress_100ms--;
    }
}
/* 功能说明 */
static void gui_page4_update_values(void)
{
    for (u8 i = 0; i < 5; i++)
    {
        if (g_struParam.struChannel[i].channelState == 0)
        {
            tjc_float_set_value(PAGE4_FLOAT_CONCENTRATION1 + i, 0.0f, 0);
            tjc_set_bco(PAGE4_FLOAT_CONCENTRATION1 + i, TJC_COLOR_BLACK);
            tjc_txt_set_text_with_id(PAGE4_TXT_UNIT1 + i, "");
            continue;
        }

        u8 dot = g_struParam.struChannel[i].dotState;
        if (dot > 2) dot = 2;

        u16 range = g_struParam.struChannel[i].struGap.Range;
        float display_value = page4_clamp_conc_to_range(g_struSys.gapConcentration[i], range);
        display_value = gui_page4_get_display_concentration(i, display_value);
        u8 over_range = (u8)(g_struParam.struChannel[i].alarmMode && GasSensor_IsOverRange(i));

        tjc_float_set_int_digits(PAGE4_FLOAT_CONCENTRATION1 + i, gui_page4_get_int_digits(display_value));
        tjc_float_set_value(PAGE4_FLOAT_CONCENTRATION1 + i, display_value, dot);

        u8 red = page4_is_display_red(i);
        tjc_set_bco(PAGE4_FLOAT_CONCENTRATION1 + i, red ? TJC_COLOR_RED : TJC_COLOR_BLACK);

        if (over_range)
            tjc_txt_set_text_with_id(PAGE4_TXT_UNIT1 + i, "OL");
        else
            tjc_txt_set_text_with_id(PAGE4_TXT_UNIT1 + i, "%s", gc_szUnit[g_struParam.struChannel[i].unitIndex]);
    }
}

static void gui_page4_update_eto_warmup_names_if_changed(void)
{
    uint8_t curr_mask = EtoWarmup_GetActiveMask();

    if (curr_mask != s_page4_last_eto_warmup_mask)
    {
        uint8_t diff = (uint8_t)(curr_mask ^ s_page4_last_eto_warmup_mask);

        for (uint8_t ch = 0u; ch < 5u; ch++)
        {
            if ((diff & (uint8_t)(1u << ch)) != 0u)
            {
                gui_page4_set_channel_gas_name(ch);
            }
        }

        s_page4_last_eto_warmup_mask = curr_mask;
    }
}

/**  @fn void gui_page22_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page4_run(void)
{
    GuiKeyEvent_t key_evt;
    uint8_t k1_long;
    uint8_t multi_key_pressed;
    uint8_t k1_lvl, k2_lvl, k3_lvl;
    uint8_t pending_100ms;

    if (WakeTracePage4Active())
    {
    }

    gui_page4_refresh_beep_text();

    /* 兜底：避免仅靠config一次置位导致首轮开机漏弹。 */
    if (!s_need_sensor_life_prompt && g_sensor_expired && !g_sensor_life_prompt_shown)
    {
        s_need_sensor_life_prompt = 1;
    }
    pending_100ms = s_page4_tick_100ms;
    s_page4_tick_100ms = 0u;

    while (pending_100ms-- > 0u)
    {
        if (s_page4_heavy_refresh_suppress_100ms == 0u)
        {
            if (s_page4_heavy_refresh_ticks < 10u)
            {
                s_page4_heavy_refresh_ticks++;
            }
        }
    }

    k1_lvl = (uint8_t)(bsp_key1_get() ? 1u : 0u);
    k2_lvl = (uint8_t)(bsp_key2_get() ? 1u : 0u);
    k3_lvl = (uint8_t)(bsp_key3_get() ? 1u : 0u);

    if (s_page4_popup_wait_key_release)
    {
        uint8_t any_down = (uint8_t)(k1_lvl || k2_lvl || k3_lvl);
        uint8_t time_block = (uint8_t)(((int32_t)(g_tick_10ms - s_page4_popup_block_until_10ms) < 0) ? 1u : 0u);
        (void)Gui_Key_ReadArbitrated(); /* 丢弃残留短按事件 */
        k1_long = 0u;

        if (time_block || any_down)
        {
#if PAGE4_KEY_DEBUG
            if (any_down)
            {
                uint32_t remain = (s_page4_popup_block_until_10ms > g_tick_10ms) ?
                                  (s_page4_popup_block_until_10ms - g_tick_10ms) : 0u;
                PrintfToUart(M0P_UART2, "[P4KEY] blocked after popup k1=%u k2=%u k3=%u remain=%lu\r\n",
                             (unsigned)k1_lvl, (unsigned)k2_lvl, (unsigned)k3_lvl,
                             (unsigned long)remain);
            }
#endif
            return;
        }

        s_page4_popup_wait_key_release = 0u;
#if PAGE4_KEY_DEBUG
        PrintfToUart(M0P_UART2, "[P4KEY] block released\r\n");
#endif
    }

    /* 同一轮只保留一个按键事件：中键 > 左键 > 右键 */
    key_evt = Gui_Key_ReadArbitrated();
    k1_long = mid_key_long_state_1();
    if ((int32_t)(g_tick_10ms - s_page4_key_guard_until_10ms) < 0)
    {
#if PAGE4_KEY_DEBUG
        PrintfToUart(M0P_UART2, "[P4KEY] guard active now=%lu until=%lu page=%u\r\n",
                     (unsigned long)g_tick_10ms,
                     (unsigned long)s_page4_key_guard_until_10ms,
                     (unsigned)g_ucPageNum);
#endif
        key_evt = GUI_KEY_NONE;
        k1_long = 0u;
    }
    multi_key_pressed = (uint8_t)(((bsp_key1_get() ? 1u : 0u) +
                                   (bsp_key2_get() ? 1u : 0u) +
                                   (bsp_key3_get() ? 1u : 0u)) >= 2u);

    /* 主页多键冲突保护：多键同时按下时，禁止左键长按分支参与本轮处理。 */
    if (multi_key_pressed)
    {
#if PAGE4_KEY_DEBUG
        PrintfToUart(M0P_UART2, "[P4KEY] multi pressed k1=%u k2=%u k3=%u page=%u\r\n",
                     (unsigned)bsp_key1_get(),
                     (unsigned)bsp_key2_get(),
                     (unsigned)bsp_key3_get(),
                     (unsigned)g_ucPageNum);
#endif
        k1_long = 0u;
        s_page4_sos_long_latched = 0u;
        mid_key_block_until_release();
        return;
    }

    if (s_need_sensor_life_prompt)
    {
        s_need_sensor_life_prompt = 0;
        g_sensor_life_prompt_shown = 1;
        gui_request_page28(PAGE28_REQ_SENSOR_LIFE, 0);
        return;
    }

    if (k1_long)
    {
        if (!s_page4_sos_long_latched)
        {
            s_page4_sos_long_latched = 1;
            s_page4_sos_state = s_page4_sos_state ? 0 : 1;
            AlarmManager_SetSos(s_page4_sos_state);
        }
    }
    else
    {
        s_page4_sos_long_latched = 0;
    }

    if (s_page4_heavy_refresh_suppress_100ms > 0u)
    {
#if PAGE4_REFRESH_DEBUG
        if (s_page4_heavy_refresh_ticks != 0u)
        {
            PrintfToUart(M0P_UART2, "P413\r\n");
        }
#endif
        s_page4_heavy_refresh_ticks = 0u;
    }

    if (s_page4_heavy_refresh_ticks >= 5u) // 功能说明
    {
#if PAGE4_REFRESH_DEBUG
        PrintfToUart(M0P_UART2, "P411\r\n");
#endif
        if (WakeTracePage4Active())
        {
        }
			
        s_page4_heavy_refresh_ticks = 0u;
        gui_page4_update_eto_warmup_names_if_changed();
        gui_page4_update_values();

        if (!s_page4_first_1s_logged)
        {
            s_page4_first_1s_logged = 1;
        }
#if PAGE4_REFRESH_DEBUG
        PrintfToUart(M0P_UART2, "P412\r\n");
#endif
    }
    if (WakeTracePage4Active())
    {
    }
    WakeTracePage4Done();

    /* SOS键短按：弹窗显示本机ID。 */
    if (key_evt == GUI_KEY_LEFT)
    {
#if PAGE4_KEY_DEBUG
        PrintfToUart(M0P_UART2, "[P4KEY] LEFT action page=%u\r\n", (unsigned)g_ucPageNum);
#endif
        s_page4_key_guard_until_10ms = g_tick_10ms + 20u;
        mid_key_block_until_release();
        gui_request_page28(PAGE28_REQ_LOCAL_NODE_ID, 4);
        return;
    }

    if (key_evt == GUI_KEY_MID) // 功能说明
    {
#if PAGE4_KEY_DEBUG
        PrintfToUart(M0P_UART2, "[P4KEY] MID before jump page=%u\r\n", (unsigned)g_ucPageNum);
#endif
        s_page4_key_guard_until_10ms = g_tick_10ms + 20u;
        mid_key_block_until_release();
        MOTER_ST0P();
        gui_set_page(27);
#if PAGE4_KEY_DEBUG
        PrintfToUart(M0P_UART2, "[P4KEY] MID after gui_set_page page=%u\r\n", (unsigned)g_ucPageNum);
#endif
        gui_page27_config_cached(4, 0);
#if PAGE4_KEY_DEBUG
        PrintfToUart(M0P_UART2, "[P4KEY] MID after page27_config page=%u\r\n", (unsigned)g_ucPageNum);
#endif
        return;
    }
    if (key_evt == GUI_KEY_RIGHT)
    {
#if PAGE4_KEY_DEBUG
        PrintfToUart(M0P_UART2, "[P4KEY] RIGHT action page=%u\r\n", (unsigned)g_ucPageNum);
#endif
        AlarmManager_ToggleMuteLatched();
    }
}

void gui_page4_config(void)
{
    g_sensor_fault_detection_disabled = 0;
    CALENDAR_T struCal;
    if_rtc_get(&struCal);

#if PAGE4_REFRESH_DEBUG
    PrintfToUart(M0P_UART2, "P401\r\n");
#endif

    s_page4_sos_long_cnt = 0;
    s_page4_sos_long_handled = 0;
    s_page4_first_1s_logged = 0;
    s_page4_sos_long_latched = 0;
    s_page4_key_guard_until_10ms = 0;
    s_page4_popup_block_until_10ms = 0;
    s_page4_popup_wait_key_release = 0;
    gui_page4_suppress_heavy_refresh_100ms(5u);

    /* 每次开机流程进入主页时重新检查一次“启用且到期”的通道掩码 */
    gui_page4_refresh_expired_channels_on_enter();

    s_page4_entered_once = 1;
    if (g_sensor_expired && !g_sensor_life_prompt_shown)
    {
        s_need_sensor_life_prompt = 1;
    }

    AlarmManager_SetBootReady(1);

    tjc_txt_set_text_with_id(PAGE4_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE4_BTN_AIRPUMP, szAirPump[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE4_BTN_MENU, szMenu[g_struParam.ucLanguage]);
    gui_page4_refresh_beep_text();
    for (u8 i = 0; i < 5; i++)
    {
        if (g_struParam.struChannel[i].channelState == 0)
        {
            tjc_txt_set_text_with_id(PAGE4_TXT_GAP1 + i, "");
            tjc_float_set_dot(PAGE4_FLOAT_CONCENTRATION1 + i, 0);
            tjc_txt_set_pco(PAGE4_FLOAT_CONCENTRATION1 + i, TJC_COLOR_BLACK);
            continue;
        }

        gui_page4_set_channel_gas_name(i);
        tjc_txt_set_pco(PAGE4_FLOAT_CONCENTRATION1 + i, TJC_COLOR_WHITE);
        u8 dot = g_struParam.struChannel[i].dotState;
        if (dot > 2) dot = 2;
        tjc_float_set_dot(PAGE4_FLOAT_CONCENTRATION1 + i, dot);
    }
    s_page4_last_eto_warmup_mask = EtoWarmup_GetActiveMask();
    gui_page4_update_values();

#if PAGE4_REFRESH_DEBUG
    PrintfToUart(M0P_UART2, "P402\r\n");
#endif
}
