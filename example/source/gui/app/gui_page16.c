#include "gui_includes.h"
#include "adc_gase.h"

extern volatile uint8_t g_sensor_expired;
extern volatile uint8_t g_sensor_expired_mask;
extern volatile uint8_t g_sensor_life_prompt_shown;

static u8 ucPage = 0;
static u8 ucChannelSelect = 0;


static u8 ucCountdown = 180;
static u8 ucCountdownRunning = 0;
static u32 page16_last_rtc_sod = 0xFFFFFFFFu;

static int32_t page16_pending_std_raw = 0;
static u8 page16_pending_valid = 0;

#define PAGE16_RAW_SCALE            100
#define OXYGEN_DEFAULT_SPAN_GAS_VALUE 20.9f

#define PAGE16_STEP_MIN_DP2         1       /* 0.01 */
#define PAGE16_STEP_MIN_DP1         10      /* 0.1  */
#define PAGE16_STEP_MIN_DP0         100     /* 1    */
#define PAGE16_STEP_MAX             10000   /* 100  */

#define PAGE16_LONG_SWITCH_TICKS    3u

static int32_t s_page16_std_raw[5];
static uint8_t s_page16_std_raw_inited[5];

static int32_t s_page16_step_raw[5];
static uint8_t s_page16_step_inited[5];

static uint8_t s_page16_k1_long_last = 0;
static uint8_t s_page16_k3_long_last = 0;

static uint8_t s_saved_hint_100ms = 0;
static uint8_t s_page16_stdmsg_100ms = 0;
static const char *s_last_btn_inc_text = NULL;
static const char *s_last_btn_save_text = NULL;
static const char *s_last_btn_dec_text = NULL;

static void page16_refresh_sensor_life_expired_state(void)
{
    uint8_t ch;
    uint8_t mask = 0u;

    for (ch = 0u; ch < 5u; ch++)
    {
        if (SensorLife_IsExpired(ch))
        {
            mask |= (uint8_t)(1u << ch);
        }
    }

    g_sensor_expired_mask = mask;
    g_sensor_expired = (mask != 0u) ? 1u : 0u;
    g_sensor_life_prompt_shown = 0u;
}

static const char *szStandardGas[] = {
    "标气",
    "Standard gas",
};

static const char *szVent[] = {
    "通气电压",
    "Vent voltage",
};

static const char *szRange[] = {
    "标定倒计时",
    "Calibration countdown",
};

static const char *szIncrease[] = {
    "增大",
    "Increase",
};

static const char *szDecrease[] = {
    "减小",
    "Decrease",
};

static const char *szSave[] = {
    "保存",
    "Save",
};

static const char *szSaved[] = {
    "已保存",
    "Saved",
};

static const char *szPrevious[] = {
    "上一页",
    "Previous",
};

static const char *szNext[] = {
    "下一页",
    "Next",
};

static const char *szConfirm[] = {
    "确认",
    "Confirm",
};

static const char *szExit[] = {
    "退出",
    "Exit",
};

enum
{
    PAGE16_TXT_WARN = 1,
    PAGE16_IMG_POWER,
    PAGE16_TXT_STANDGAP,
    PAGE16_TXT_VENT,
    PAGE16_TXT_RANGE,
    PAGE16_BTN_INCREASE,
    PAGE16_BTN_SAVE,
    PAGE16_BTN_DECREASE,
    PAGE16_TXT_TIME,
    PAGE16_TXT_GAP,
    PAGE16_DATA_STANDGAP,
    PAGE16_DATA_VENT,
    PAGE16_DATA_RANGE,
};

static uint8_t gui_page16_decimal_places(uint8_t ch)
{
    uint8_t dp = 0;

    if (ch < 5)
        dp = g_struParam.struChannel[ch].dotState;

    if (dp > 2)
        dp = 2;

    return dp;
}

static uint8_t gui_page16_is_oxygen_channel(uint8_t ch)
{
    uint8_t gi;
    const char *name0;
    const char *name1;
    const char *runtime_name;

    if (ch >= 5)
        return 0;

    if (g_struParam.struChannel[ch].workModeIndex != WORK_MODE_OXYGEN)
        return 0;

    gi = g_struParam.struChannel[ch].gapIndex;
    if (gi < 92)
    {
        name0 = gc_szGapName[gi][0];
        name1 = gc_szGapName[gi][1];
        if (name0 && strcmp(name0, "氧气") == 0)
            return 1;
        if (name1 && strcmp(name1, "O2") == 0)
            return 1;
    }

    runtime_name = g_sensors[ch].gas_name;
    if (runtime_name)
    {
        if (strcmp(runtime_name, "氧气") == 0) return 1;
        if (strcmp(runtime_name, "O2") == 0) return 1;
        if (strcmp(runtime_name, "氧气,O2") == 0) return 1;
        if (strcmp(runtime_name, "氧气，O2") == 0) return 1;
    }

    return 0;
}

static int32_t gui_page16_quantize_raw_to_dp(int32_t raw, uint8_t dp)
{
    int32_t step = 1;

    if (dp == 0)
        step = PAGE16_RAW_SCALE;
    else if (dp == 1)
        step = PAGE16_RAW_SCALE / 10;
    else
        step = 1;

    if (step <= 1)
        return raw;

    if (raw >= 0)
        return ((raw + step / 2) / step) * step;

    return ((raw - step / 2) / step) * step;
}

static int32_t gui_page16_get_std_raw(uint8_t ch)
{
    int32_t raw;
    int32_t range_raw;

    if (ch >= 5)
        return 0;

    if (!s_page16_std_raw_inited[ch])
    {
        s_page16_std_raw_inited[ch] = 1;
        if (gui_page16_is_oxygen_channel(ch))
            raw = (int32_t)(OXYGEN_DEFAULT_SPAN_GAS_VALUE * (float)PAGE16_RAW_SCALE + 0.5f);
        else
            raw = (int32_t)g_struParam.struChannel[ch].struGap.ucStandard * PAGE16_RAW_SCALE;

        range_raw = (int32_t)g_struParam.struChannel[ch].struGap.Range * PAGE16_RAW_SCALE;
        if (range_raw < 0)
            range_raw = 0;
        if (raw < 0)
            raw = 0;
        if (raw > range_raw)
            raw = range_raw;

        s_page16_std_raw[ch] = raw;
    }

    return s_page16_std_raw[ch];
}

static void gui_page16_set_standard_txt(int32_t raw, uint8_t dp)
{
    int32_t ip = 0;
    int32_t frac = 0;

    if (raw < 0)
        raw = 0;

    ip = raw / PAGE16_RAW_SCALE;
    frac = raw % PAGE16_RAW_SCALE;

    if (dp == 0)
        tjc_txt_set_text_with_id(PAGE16_DATA_STANDGAP, "%d", ip);
    else if (dp == 1)
        tjc_txt_set_text_with_id(PAGE16_DATA_STANDGAP, "%d.%01d", ip, frac / 10);
    else
        tjc_txt_set_text_with_id(PAGE16_DATA_STANDGAP, "%d.%02d", ip, frac);
}

static void gui_page16_refresh_standard_value(void)
{
    uint8_t dp = gui_page16_decimal_places(ucChannelSelect);
    int32_t raw = gui_page16_get_std_raw(ucChannelSelect);

    raw = gui_page16_quantize_raw_to_dp(raw, dp);
    raw = gui_page16_clamp_raw_to_range(ucChannelSelect, raw);
    s_page16_std_raw[ucChannelSelect] = raw;

    gui_page16_set_standard_txt(raw, dp);
}

static void gui_page16_show_std_result(uint8_t code)
{
    s_page16_stdmsg_100ms = 15u; /* 1.5绉?*/

    if (code == 0)
    {
        tjc_txt_set_text_with_id(PAGE16_DATA_STANDGAP, "%s",
            szSaved[g_struParam.ucLanguage]);
    }
    else
    {
        tjc_txt_set_text_with_id(PAGE16_DATA_STANDGAP, "E%u", code);
    }
}

static int32_t gui_page16_get_min_step_raw(uint8_t ch)
{
    uint8_t dp = gui_page16_decimal_places(ch);

    if (dp == 0)
        return PAGE16_STEP_MIN_DP0;   /* 1 */
    else if (dp == 1)
        return PAGE16_STEP_MIN_DP1;   /* 0.1 */
    else
        return PAGE16_STEP_MIN_DP2;   /* 0.01 */
}

static int32_t gui_page16_get_default_step_raw(uint8_t ch)
{
    int32_t min_step = gui_page16_get_min_step_raw(ch);
    int32_t steps[8];
    uint8_t count = 0;
    int32_t v = min_step;
    uint8_t idx;

    while (count < (uint8_t)(sizeof(steps) / sizeof(steps[0])))
    {
        steps[count++] = v;
        if (v >= PAGE16_STEP_MAX)
            break;
        if (v > PAGE16_STEP_MAX / 10)
            v = PAGE16_STEP_MAX;
        else
            v *= 10;
    }

    if (count == 0)
        return min_step;

    idx = (uint8_t)(count / 2u);
    if (idx >= count)
        idx = (uint8_t)(count - 1u);

    return steps[idx];
}

static int32_t gui_page16_get_range_raw(uint8_t ch)
{
    int32_t range_raw;

    if (ch < 5)
        range_raw = (int32_t)g_struParam.struChannel[ch].struGap.Range * PAGE16_RAW_SCALE;
    else
        range_raw = 0;
    if (range_raw < 0)
        range_raw = 0;
    return range_raw;
}

static int32_t gui_page16_clamp_raw_to_range(uint8_t ch, int32_t raw)
{
    int32_t range_raw = gui_page16_get_range_raw(ch);

    if (raw < 0)
        raw = 0;
    if (raw > range_raw)
        raw = range_raw;

    return raw;
}

static int32_t gui_page16_get_step_raw(uint8_t ch)
{
    if (ch >= 5)
        return PAGE16_STEP_MIN_DP0;

    if (!s_page16_step_inited[ch])
    {
        s_page16_step_inited[ch] = 1;
        s_page16_step_raw[ch] = gui_page16_get_default_step_raw(ch);
    }

    return s_page16_step_raw[ch];
}

static void gui_page16_step_up(uint8_t ch)
{
    int32_t step;
    int32_t min_step;

    if (ch >= 5)
        return;

    step = gui_page16_get_step_raw(ch);
    min_step = gui_page16_get_min_step_raw(ch);

    if (step < PAGE16_STEP_MAX)
        step *= 10;

    if (step < min_step)
        step = min_step;
    if (step > PAGE16_STEP_MAX)
        step = PAGE16_STEP_MAX;

    s_page16_step_raw[ch] = step;
}

static void gui_page16_step_down(uint8_t ch)
{
    int32_t step;
    int32_t min_step;

    if (ch >= 5)
        return;

    step = gui_page16_get_step_raw(ch);
    min_step = gui_page16_get_min_step_raw(ch);

    if (step > min_step)
        step /= 10;

    if (step < min_step)
        step = min_step;
    if (step > PAGE16_STEP_MAX)
        step = PAGE16_STEP_MAX;

    s_page16_step_raw[ch] = step;
}

static void gui_page16_refresh_channel_data(void)
{
    char name_buf[32];
    ucCountdown = 180;
    ucCountdownRunning = 0;
    page16_last_rtc_sod = 0xFFFFFFFFu;
    page16_pending_valid = 0;
    s_page16_stdmsg_100ms = 0;

    UI_GetChannelNameText(ucChannelSelect, name_buf, sizeof(name_buf));
    tjc_txt_set_text_with_id(PAGE16_TXT_GAP, "%s", name_buf);
    gui_page16_refresh_standard_value();
    tjc_int_set_value(PAGE16_DATA_VENT, g_struParam.struChannel[ucChannelSelect].struGap.ucVent);
    tjc_int_set_value(PAGE16_DATA_RANGE, ucCountdown);
}

static void gui_page16_update_buttons(void)
{
    const char *inc_text;
    const char *save_text;
    const char *dec_text;

    if (0 == ucItemSelect)
    {
        inc_text = szPrevious[g_struParam.ucLanguage];
        save_text = szConfirm[g_struParam.ucLanguage];
        dec_text = szNext[g_struParam.ucLanguage];
    }
    else if (1 == ucItemSelect)
    {
        inc_text = szIncrease[g_struParam.ucLanguage];
        save_text = szConfirm[g_struParam.ucLanguage];
        dec_text = szDecrease[g_struParam.ucLanguage];
    }
    else
    {
        inc_text = (s_saved_hint_100ms > 0) ? szSaved[g_struParam.ucLanguage] : szSave[g_struParam.ucLanguage];
        save_text = szConfirm[g_struParam.ucLanguage];
        dec_text = szExit[g_struParam.ucLanguage];
    }

    if (s_last_btn_inc_text != inc_text)
    {
        s_last_btn_inc_text = inc_text;
        tjc_txt_set_text_with_id(PAGE16_BTN_INCREASE, inc_text);
    }

    if (s_last_btn_save_text != save_text)
    {
        s_last_btn_save_text = save_text;
        tjc_txt_set_text_with_id(PAGE16_BTN_SAVE, save_text);
    }

    if (s_last_btn_dec_text != dec_text)
    {
        s_last_btn_dec_text = dec_text;
        tjc_txt_set_text_with_id(PAGE16_BTN_DECREASE, dec_text);
    }
}

static uint8_t gui_page16_apply_standard_step(int32_t delta_raw)
{
    uint8_t dp;
    int32_t raw;

    if (delta_raw == 0)
        return 0;

    dp = gui_page16_decimal_places(ucChannelSelect);
    raw = gui_page16_get_std_raw(ucChannelSelect);

    if (delta_raw > 0)
    {
        if (raw > (INT32_MAX - delta_raw))
            raw = INT32_MAX;
        else
            raw += delta_raw;
    }
    else
    {
        if (raw < (-delta_raw))
            raw = 0;
        else
            raw += delta_raw;
    }

    raw = gui_page16_quantize_raw_to_dp(raw, dp);
    raw = gui_page16_clamp_raw_to_range(ucChannelSelect, raw);
    s_page16_std_raw[ucChannelSelect] = raw;
    gui_page16_set_standard_txt(raw, dp);

    return 1;
}

/**  @fn void gui_page16_run(void)
 * 功能说明
 *  @return none
 */
void gui_page16_run(void)
{
    if (s_saved_hint_100ms > 0)
    {
        s_saved_hint_100ms--;
        if (s_saved_hint_100ms == 0 && 2 == ucItemSelect)
            gui_page16_update_buttons();
    }

    if (s_page16_stdmsg_100ms > 0)
    {
        s_page16_stdmsg_100ms--;
        if (s_page16_stdmsg_100ms == 0)
            gui_page16_refresh_standard_value();
    }

    if (!mid_key_long_state_1())
    {
        s_page16_k1_long_last = 0;
    }

    if (!mid_key_long_state_3())
    {
        s_page16_k3_long_last = 0;
    }

    if (0 == ucItemSelect)
    {
        if (mid_key_read_1())
        {
            if (0 == ucChannelSelect)
                return;

            ucChannelSelect--;
            gui_page16_refresh_channel_data();
            return;
        }

        if (mid_key_read_3())
        {
            if ((5 - 1) == ucChannelSelect)
                return;

            ucChannelSelect++;
            gui_page16_refresh_channel_data();
            return;
        }

        if (mid_key_read_2())
        {
            tjc_set_bco(PAGE16_TXT_GAP, TJC_COLOR_BLACK);
            ucItemSelect = 1;
            tjc_set_bco(PAGE16_DATA_STANDGAP, TJC_COLOR_RED);
            gui_page16_update_buttons();
            return;
        }
    }
    else if (1 == ucItemSelect)
    {
        if (mid_key_read_1())
        {
            gui_page16_apply_standard_step(gui_page16_get_step_raw(ucChannelSelect));
            return;
        }

        if (mid_key_read_3())
        {
            gui_page16_apply_standard_step(-gui_page16_get_step_raw(ucChannelSelect));
            return;
        }

        if (mid_key_long_state_1())
        {
            if (!s_page16_k1_long_last)
            {
                s_page16_k1_long_last = 1;
                gui_page16_step_up(ucChannelSelect);
                return;
            }
        }

        if (mid_key_long_state_3())
        {
            if (!s_page16_k3_long_last)
            {
                s_page16_k3_long_last = 1;
                gui_page16_step_down(ucChannelSelect);
                return;
            }
        }

        if (mid_key_read_2())
        {
            int32_t raw = gui_page16_get_std_raw(ucChannelSelect);
            raw = gui_page16_clamp_raw_to_range(ucChannelSelect, raw);
            if (raw == 0)
            {
                /* 量程为0时标气值被钳位到0，无法进入标定流程，退回通道选择 */
                tjc_set_bco(PAGE16_DATA_STANDGAP, TJC_COLOR_BLACK);
                ucItemSelect = 0;
                tjc_set_bco(PAGE16_TXT_GAP, TJC_COLOR_RED);
                gui_page16_update_buttons();
                return;
            }

            page16_pending_std_raw = raw;
            page16_pending_valid = 1;

            ucCountdown = 180;
            ucCountdownRunning = 1;
            page16_last_rtc_sod = 0xFFFFFFFFu;
            tjc_int_set_value(PAGE16_DATA_RANGE, ucCountdown);

            tjc_int_set_value(PAGE16_DATA_VENT, GasSensor_GetVoltage_mV(ucChannelSelect));

            tjc_set_bco(PAGE16_DATA_STANDGAP, TJC_COLOR_BLACK);
            ucItemSelect = 2;
            tjc_set_bco(PAGE16_DATA_VENT, TJC_COLOR_RED);
            gui_page16_update_buttons();
            return;
        }
    }
    else
    {
        if (ucCountdownRunning)
        {
            CALENDAR_T cal;
            if (0 == if_rtc_get(&cal))
            {
                u32 cur_sod = (u32)cal.hour * 3600u + (u32)cal.minute * 60u + (u32)cal.second;

                if (0xFFFFFFFFu == page16_last_rtc_sod)
                {
                    page16_last_rtc_sod = cur_sod;
                }
                else
                {
                    u32 diff = (cur_sod + 86400u - page16_last_rtc_sod) % 86400u;
                    if (diff)
                    {
                        page16_last_rtc_sod = cur_sod;

                        tjc_int_set_value(PAGE16_DATA_VENT, GasSensor_GetVoltage_mV(ucChannelSelect));

                        if (ucCountdown > 0)
                        {
                            u32 dec = diff;
                            if (dec > ucCountdown)
                                dec = ucCountdown;
                            ucCountdown = (u8)(ucCountdown - (u8)dec);
                        }

                        tjc_int_set_value(PAGE16_DATA_RANGE, ucCountdown);

                        if (0 == ucCountdown)
                            ucCountdownRunning = 0;
                    }
                }
            }
        }

        if (mid_key_read_1())
        {
            int32_t raw = page16_pending_valid ? page16_pending_std_raw : gui_page16_get_std_raw(ucChannelSelect);
            uint8_t ret;

            raw = gui_page16_clamp_raw_to_range(ucChannelSelect, raw);
            if (raw == 0)
                return;


            ret = GasSensor_SpanCalibration(
                ucChannelSelect,
                (float)raw / (float)PAGE16_RAW_SCALE
            );

            if (ret == 0)
            {
                if (SensorLife_ExtendFromNow(ucChannelSelect) == 0)
                {
                    PrintfToUart(M0P_UART2, "[LIFE] ch=%u extend life by calibration success\r\n", (uint8_t)(ucChannelSelect + 1u));
                    page16_refresh_sensor_life_expired_state();
                }
                else
                {
                    PrintfToUart(M0P_UART2, "[LIFE] ch=%u extend life by calibration save failed\r\n", (uint8_t)(ucChannelSelect + 1u));
                }

                s_saved_hint_100ms = 10u;
                gui_page16_show_std_result(0);
            }
            else
            {
                gui_page16_show_std_result(ret);
            }

            gui_page16_update_buttons();
            return;
        }

        if (mid_key_read_2())
        {
            ucCountdownRunning = 0;
            page16_pending_valid = 0;
            s_saved_hint_100ms = 0;
            s_page16_stdmsg_100ms = 0;

            tjc_set_bco(PAGE16_DATA_VENT, TJC_COLOR_BLACK);
            ucItemSelect = 0;
            tjc_set_bco(PAGE16_TXT_GAP, TJC_COLOR_RED);
            gui_page16_refresh_standard_value();
            gui_page16_update_buttons();
            return;
        }

        if (mid_key_read_3())
        {
            gui_set_page(ucPage);
            pageConfig[ucPage]();
            return;
        }
    }
}

void gui_page16_config(u8 page)
{
    uint8_t i;
    CALENDAR_T struCal;

    ucPage = page;
    s_saved_hint_100ms = 0;
    s_page16_stdmsg_100ms = 0;

    if_rtc_get(&struCal);

    ucItemSelect = 0;
    ucChannelSelect = 0;
    ucCountdown = 180;
    ucCountdownRunning = 0;
    page16_last_rtc_sod = 0xFFFFFFFFu;
    page16_pending_std_raw = 0;
    page16_pending_valid = 0;
    s_last_btn_inc_text = NULL;
    s_last_btn_save_text = NULL;
    s_last_btn_dec_text = NULL;

    for (i = 0; i < 5; i++)
    {
        s_page16_step_inited[i] = 0;
        s_page16_step_raw[i] = 0;
    }

    s_page16_k1_long_last = 0;
    s_page16_k3_long_last = 0;

    tjc_set_bco(PAGE16_TXT_GAP, TJC_COLOR_RED);
    tjc_set_bco(PAGE16_DATA_STANDGAP, TJC_COLOR_BLACK);
    tjc_set_bco(PAGE16_DATA_VENT, TJC_COLOR_BLACK);
    tjc_set_bco(PAGE16_DATA_RANGE, TJC_COLOR_BLACK);

    tjc_txt_set_text_with_id(PAGE16_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);

    gui_page16_refresh_channel_data();

    tjc_txt_set_text_with_id(PAGE16_TXT_STANDGAP, szStandardGas[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE16_TXT_VENT, szVent[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE16_TXT_RANGE, szRange[g_struParam.ucLanguage]);

    gui_page16_update_buttons();
}
