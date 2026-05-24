#include "gui_includes.h"

static u8 ucPage = 0;
static u8 ucChannelSelect = 0;
static uint8_t s_channelDirty[5];
static uint8_t s_saved_hint_100ms = 0;
static const char *s_last_btn_prev_text = NULL;
static const char *s_last_btn_select_text = NULL;
static const char *s_last_btn_next_text = NULL;

static uint8_t s_page11_k1_long_last = 0;
static uint8_t s_page11_k3_long_last = 0;

static void gui_page11_update_buttons(void);
static void gui_page11_refresh_channel(uint8_t channel);

#define PAGE11_ALARM_RAW_MAX (65535L * 100L)
#define PAGE11_RAW_SCALE            100
#define PAGE11_STEP_MIN_DP2         1       /* 0.01 */
#define PAGE11_STEP_MIN_DP1         10      /* 0.1  */
#define PAGE11_STEP_MIN_DP0         100     /* 1    */
#define PAGE11_STEP_MAX             10000   /* 100  */

static int32_t s_page11_step_raw[5];
static uint8_t s_page11_step_inited[5];

static uint8_t page11_dp(uint8_t ch)
{
    uint8_t dp = 0;

    if (ch < 5)
        dp = g_struParam.struChannel[ch].dotState;

    if (dp > 2)
        dp = 2;

    return dp;
}

static int32_t page11_float_to_raw(float v)
{
    if (v < 0.0f) v = 0.0f;
    if (v > 65535.0f) v = 65535.0f;
    return (int32_t)(v * 100.0f + 0.5f);
}

static float page11_raw_to_float(int32_t raw)
{
    return (float)raw / 100.0f;
}

static int32_t page11_quantize_raw_to_dp(int32_t raw, uint8_t dp)
{
    if (dp == 0)
        return (int32_t)(((raw + 50) / 100) * 100);
    if (dp == 1)
        return (int32_t)(((raw + 5) / 10) * 10);
    return raw;
}

static int32_t page11_get_min_step_raw(uint8_t ch)
{
    uint8_t dp = page11_dp(ch);

    if (dp == 0)
        return PAGE11_STEP_MIN_DP0;
    else if (dp == 1)
        return PAGE11_STEP_MIN_DP1;
    else
        return PAGE11_STEP_MIN_DP2;
}

static int32_t page11_get_default_step_raw(uint8_t ch)
{
    int32_t min_step = page11_get_min_step_raw(ch);
    int32_t steps[8];
    uint8_t count = 0;
    int32_t v = min_step;
    uint8_t idx;

    while (count < (uint8_t)(sizeof(steps) / sizeof(steps[0])))
    {
        steps[count++] = v;
        if (v >= PAGE11_STEP_MAX)
            break;
        if (v > PAGE11_STEP_MAX / 10)
            v = PAGE11_STEP_MAX;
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

static int32_t page11_get_step_raw(uint8_t ch)
{
    if (ch >= 5)
        return PAGE11_STEP_MIN_DP0;

    if (!s_page11_step_inited[ch])
    {
        s_page11_step_inited[ch] = 1;
        s_page11_step_raw[ch] = page11_get_default_step_raw(ch);
    }

    return s_page11_step_raw[ch];
}

static void page11_step_up(uint8_t ch)
{
    int32_t step;
    int32_t min_step;

    if (ch >= 5)
        return;

    step = page11_get_step_raw(ch);
    min_step = page11_get_min_step_raw(ch);

    if (step < PAGE11_STEP_MAX)
        step *= 10;

    if (step < min_step)
        step = min_step;
    if (step > PAGE11_STEP_MAX)
        step = PAGE11_STEP_MAX;

    s_page11_step_raw[ch] = step;
}

static void page11_step_down(uint8_t ch)
{
    int32_t step;
    int32_t min_step;

    if (ch >= 5)
        return;

    step = page11_get_step_raw(ch);
    min_step = page11_get_min_step_raw(ch);

    if (step > min_step)
        step /= 10;

    if (step < min_step)
        step = min_step;
    if (step > PAGE11_STEP_MAX)
        step = PAGE11_STEP_MAX;

    s_page11_step_raw[ch] = step;
}

static void page11_set_alarm_txt(u8 txt_id, int32_t raw, uint8_t dp)
{
    int32_t q = page11_quantize_raw_to_dp(raw, dp);

    if (q < 0)
        q = 0;

    if (dp == 0)
    {
        long v0 = (long)((q + 50) / 100);
        tjc_txt_set_text_with_id(txt_id, "%ld", v0);
        return;
    }

    if (dp == 1)
    {
        long t = (long)((q + 5) / 10);
        long ip = t / 10;
        long fp = t % 10;
        if (fp < 0) fp = -fp;
        tjc_txt_set_text_with_id(txt_id, "%ld.%01ld", ip, fp);
        return;
    }

    {
        long ip = (long)(q / 100);
        long fp = (long)(q % 100);
        if (fp < 0) fp = -fp;
        tjc_txt_set_text_with_id(txt_id, "%ld.%02ld", ip, fp);
    }
}

static int32_t page11_get_max_alarm_raw_under_range(uint8_t ch, uint8_t dp)
{
    int32_t range_raw;

    if (ch >= 5)
        return 0;

    range_raw = (int32_t)g_struParam.struChannel[ch].struGap.Range * PAGE11_RAW_SCALE;
    if (range_raw < 0)
        range_raw = 0;

    return page11_quantize_raw_to_dp(range_raw, dp);
}

static uint8_t page11_is_twa_enabled(void)
{
    return READ_BIT(g_sysFlag, SYS_TWA) ? 1u : 0u;
}

static uint8_t page11_is_stel_enabled(void)
{
    return READ_BIT(g_sysFlag, SYS_STEL) ? 1u : 0u;
}

static float page11_clamp_value_to_range(uint8_t ch, float value)
{
    float range;

    if (ch >= 5)
        return 0.0f;

    range = (float)g_struParam.struChannel[ch].struGap.Range;
    if (range < 0.0f)
        range = 0.0f;

    if (value < 0.0f)
        value = 0.0f;
    if (value > range)
        value = range;

    return value;
}

static uint8_t page11_alarm_apply_delta(uint8_t ch, uint8_t which, int32_t delta_raw, u8 txt_id)
{
    float cur;
    int32_t raw;
    int32_t max_alarm_raw;
    uint8_t dp;
    float nf;

    if (ch >= 5)
        return 0;

    switch (which)
    {
    case 1: cur = g_sensors[ch].low_alarm;  break;
    case 2: cur = g_sensors[ch].high_alarm; break;
    case 3:
        if (!page11_is_twa_enabled())
            return 0;
        cur = g_sensors[ch].twa;
        break;
    case 4:
        if (!page11_is_stel_enabled())
            return 0;
        cur = g_sensors[ch].stel;
        break;
    default:
        return 0;
    }

    dp = page11_dp(ch);

    raw = page11_float_to_raw(cur);
    raw += delta_raw;

    if (raw < 0)
        raw = 0;
    if (raw > PAGE11_ALARM_RAW_MAX)
        raw = PAGE11_ALARM_RAW_MAX;

    raw = page11_quantize_raw_to_dp(raw, dp);

    max_alarm_raw = page11_get_max_alarm_raw_under_range(ch, dp);
    if (raw > max_alarm_raw)
        raw = max_alarm_raw;

    nf = page11_raw_to_float(raw);

    switch (which)
    {
    case 1:
        g_sensors[ch].low_alarm = nf;
        g_struParam.struChannel[ch].struGap.lowWarn = (u16)(nf + 0.5f);
        break;
    case 2:
        g_sensors[ch].high_alarm = nf;
        g_struParam.struChannel[ch].struGap.highWarn = (u16)(nf + 0.5f);
        break;
    case 3:
        g_sensors[ch].twa = nf;
        g_struParam.struChannel[ch].struGap.TWA = (u16)(nf + 0.5f);
        break;
    case 4:
        g_sensors[ch].stel = nf;
        g_struParam.struChannel[ch].struGap.STEL = (u16)(nf + 0.5f);
        break;
    default:
        return 0;
    }

    page11_set_alarm_txt(txt_id, raw, dp);
    s_channelDirty[ch] = 1;
    return 1;
}

static void gui_page11_save_alarm_range_to_flash(uint8_t channel)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));

    if (channel >= uiChMax || channel >= 5)
    {
        return;
    }

    GasSensor_t cfg = g_sensors[channel];

    cfg.range = (float)g_struParam.struChannel[channel].struGap.Range;
    cfg.low_alarm = page11_clamp_value_to_range(channel, cfg.low_alarm);
    cfg.high_alarm = page11_clamp_value_to_range(channel, cfg.high_alarm);
    if (page11_is_twa_enabled())
        cfg.twa = page11_clamp_value_to_range(channel, cfg.twa);
    if (page11_is_stel_enabled())
        cfg.stel = page11_clamp_value_to_range(channel, cfg.stel);

    g_sensors[channel].low_alarm = cfg.low_alarm;
    g_sensors[channel].high_alarm = cfg.high_alarm;
    g_struParam.struChannel[channel].struGap.lowWarn = (u16)(cfg.low_alarm + 0.5f);
    g_struParam.struChannel[channel].struGap.highWarn = (u16)(cfg.high_alarm + 0.5f);
    if (page11_is_twa_enabled())
    {
        g_sensors[channel].twa = cfg.twa;
        g_struParam.struChannel[channel].struGap.TWA = (u16)(cfg.twa + 0.5f);
    }
    if (page11_is_stel_enabled())
    {
        g_sensors[channel].stel = cfg.stel;
        g_struParam.struChannel[channel].struGap.STEL = (u16)(cfg.stel + 0.5f);
    }

    CurrentSensor_SaveOne(channel, &cfg);
    g_sensors[channel] = cfg;
}

static const char *szLowAlarm[] = {
    "低报",
    "LowAlarm",
};

static const char *szHighAlarm[] = {
    "高报",
    "HighAlarm",
};

static const char *szTWA[] = {
    "TWA",
    "TWA",
};

static const char *szSTEL[] = {
    "STEL",
    "STEL",
};

static const char *szRange[] = {
    "量程",
    "Range",
};

static const char *szSaveExit[] = {
    "保存/退出",
    "Save/Exit",
};

static const char *szPrevious[] = {
    "上一页",
    "Previous",
};

static const char *szNext[] = {
    "下一页",
    "Next",
};

static const char *szSelect[] = {
    "选择",
    "Select",
};

static const char *szDecrease[] = {
    "减小",
    "Decrease",
};

static const char *szIncrease[] = {
    "增大",
    "Increase",
};

static const char *szSave[] = {
    "保存",
    "Save",
};

static const char *szSaved[] = {
    "已保存",
    "Saved",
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
    PAGE11_TXT_WARN = 1,
    PAGE11_IMG_POWER,
    PAGE11_TXT_LA_UNIT,
    PAGE11_TXT_HA_UNIT,
    PAGE11_TXT_TWA_UNIT,
    PAGE11_TXT_STEL_UNIT,
    PAGE11_TXT_RANGE_UNIT,
    PAGE11_TXT_LA,
    PAGE11_TXT_HA,
    PAGE11_TXT_TWA,
    PAGE11_BTN_PERVIOUS,
    PAGE11_BTN_SELECT,
    PAGE11_BTN_NEXT,
    PAGE11_TXT_STEL,
    PAGE11_TXT_RANGE,
    PAGE11_TXT_TIME,
    PAGE11_TXT_GAP,
    PAGE11_TXT_LA_INFO,
    PAGE11_TXT_HA_INFO,
    PAGE11_TXT_TWA_INFO,
    PAGE11_TXT_STEL_INFO,
    PAGE11_TXT_RANGE_INFO,
    PAGE11_TXT_SAVE_EXIT,
};

static void page11_show_twa(uint8_t ch, int32_t max_alarm_raw, uint8_t dp)
{
    int32_t raw;

    if (!page11_is_twa_enabled())
    {
        tjc_txt_set_text_with_id(PAGE11_TXT_TWA_INFO, "--");
        tjc_txt_set_text_with_id(PAGE11_TXT_TWA_UNIT, "--");
        return;
    }

    raw = page11_quantize_raw_to_dp(page11_float_to_raw(g_sensors[ch].twa), dp);
    if (raw > max_alarm_raw)
        raw = max_alarm_raw;
    g_sensors[ch].twa = page11_raw_to_float(raw);
    g_struParam.struChannel[ch].struGap.TWA = (u16)(g_sensors[ch].twa + 0.5f);
    page11_set_alarm_txt(PAGE11_TXT_TWA_INFO, raw, dp);
    tjc_txt_set_text_with_id(PAGE11_TXT_TWA_UNIT, "%s", gc_szUnit[g_struParam.struChannel[ch].unitIndex]);
}

static void page11_show_stel(uint8_t ch, int32_t max_alarm_raw, uint8_t dp)
{
    int32_t raw;

    if (!page11_is_stel_enabled())
    {
        tjc_txt_set_text_with_id(PAGE11_TXT_STEL_INFO, "--");
        tjc_txt_set_text_with_id(PAGE11_TXT_STEL_UNIT, "--");
        return;
    }

    raw = page11_quantize_raw_to_dp(page11_float_to_raw(g_sensors[ch].stel), dp);
    if (raw > max_alarm_raw)
        raw = max_alarm_raw;
    g_sensors[ch].stel = page11_raw_to_float(raw);
    g_struParam.struChannel[ch].struGap.STEL = (u16)(g_sensors[ch].stel + 0.5f);
    page11_set_alarm_txt(PAGE11_TXT_STEL_INFO, raw, dp);
    tjc_txt_set_text_with_id(PAGE11_TXT_STEL_UNIT, "%s", gc_szUnit[g_struParam.struChannel[ch].unitIndex]);
}

static uint8_t page11_item_enabled(uint8_t item)
{
    if (item == 3u)
        return READ_BIT(g_sysFlag, SYS_TWA) ? 1u : 0u;
    if (item == 4u)
        return READ_BIT(g_sysFlag, SYS_STEL) ? 1u : 0u;
    return 1u;
}

static uint8_t page11_next_enabled_item(uint8_t cur)
{
    uint8_t max_item = (uint8_t)(PAGE11_TXT_SAVE_EXIT - PAGE11_TXT_GAP);
    uint8_t next = cur;
    uint8_t i;

    for (i = 0; i <= max_item; i++)
    {
        next = (next >= max_item) ? 0u : (uint8_t)(next + 1u);
        if (page11_item_enabled(next))
            break;
    }

    return next;
}


/**  @fn void gui_page11_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
static void gui_page11_update_buttons(void)
{
    const char *prev_text;
    const char *select_text;
    const char *next_text;

    if (PAGE11_TXT_SAVE_EXIT == (PAGE11_TXT_GAP + ucItemSelect))
    {
        prev_text = (s_saved_hint_100ms > 0) ? szSaved[g_struParam.ucLanguage] : szSave[g_struParam.ucLanguage];
        select_text = szConfirm[g_struParam.ucLanguage];
        next_text = szExit[g_struParam.ucLanguage];
    }
    else if (0 == ucItemSelect)
    {
        prev_text = szPrevious[g_struParam.ucLanguage];
        select_text = szSelect[g_struParam.ucLanguage];
        next_text = szNext[g_struParam.ucLanguage];
    }
    else
    {
        prev_text = szIncrease[g_struParam.ucLanguage];
        select_text = szSelect[g_struParam.ucLanguage];
        next_text = szDecrease[g_struParam.ucLanguage];
    }

    if (s_last_btn_prev_text != prev_text)
    {
        s_last_btn_prev_text = prev_text;
        tjc_txt_set_text_with_id(PAGE11_BTN_PERVIOUS, prev_text);
    }

    if (s_last_btn_select_text != select_text)
    {
        s_last_btn_select_text = select_text;
        tjc_txt_set_text_with_id(PAGE11_BTN_SELECT, select_text);
    }

    if (s_last_btn_next_text != next_text)
    {
        s_last_btn_next_text = next_text;
        tjc_txt_set_text_with_id(PAGE11_BTN_NEXT, next_text);
    }
}

static void gui_page11_refresh_channel(uint8_t channel)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
    uint8_t dp;
    int32_t max_alarm_raw;
    int32_t raw;
    char name_buf[32];

    if (channel >= uiChMax)
        return;

    dp = page11_dp(channel);

    UI_GetChannelNameText(channel, name_buf, sizeof(name_buf));
    tjc_txt_set_text_with_id(PAGE11_TXT_GAP, "%s", name_buf);

    max_alarm_raw = page11_get_max_alarm_raw_under_range(channel, dp);

    raw = page11_quantize_raw_to_dp(page11_float_to_raw(g_sensors[channel].low_alarm), dp);
    if (raw > max_alarm_raw)
        raw = max_alarm_raw;
    g_sensors[channel].low_alarm = page11_raw_to_float(raw);
    g_struParam.struChannel[channel].struGap.lowWarn = (u16)(g_sensors[channel].low_alarm + 0.5f);
    page11_set_alarm_txt(PAGE11_TXT_LA_INFO, raw, dp);
    tjc_txt_set_text_with_id(PAGE11_TXT_LA_UNIT, "%s", gc_szUnit[g_struParam.struChannel[channel].unitIndex]);

    raw = page11_quantize_raw_to_dp(page11_float_to_raw(g_sensors[channel].high_alarm), dp);
    if (raw > max_alarm_raw)
        raw = max_alarm_raw;
    g_sensors[channel].high_alarm = page11_raw_to_float(raw);
    g_struParam.struChannel[channel].struGap.highWarn = (u16)(g_sensors[channel].high_alarm + 0.5f);
    page11_set_alarm_txt(PAGE11_TXT_HA_INFO, raw, dp);
    tjc_txt_set_text_with_id(PAGE11_TXT_HA_UNIT, "%s", gc_szUnit[g_struParam.struChannel[channel].unitIndex]);

    tjc_txt_set_text_with_id(PAGE11_TXT_RANGE_INFO, "%d", g_struParam.struChannel[channel].struGap.Range);
    tjc_txt_set_text_with_id(PAGE11_TXT_RANGE_UNIT, "%s", gc_szUnit[g_struParam.struChannel[channel].unitIndex]);

    page11_show_twa(channel, max_alarm_raw, dp);
    page11_show_stel(channel, max_alarm_raw, dp);
}

static uint8_t gui_page11_apply_step(int32_t delta_raw)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
    uint32_t v;
    int32_t delta;
    uint8_t dp;
    int32_t max_alarm_raw;
    int32_t low_raw;
    int32_t high_raw;
    int32_t twa_raw;
    int32_t stel_raw;

    if (ucChannelSelect >= uiChMax || ucChannelSelect >= 5)
        return 0;

    if (delta_raw == 0)
        return 0;

    if (delta_raw > 0)
        delta = (delta_raw + (PAGE11_RAW_SCALE - 1)) / PAGE11_RAW_SCALE;
    else
        delta = -(((-delta_raw) + (PAGE11_RAW_SCALE - 1)) / PAGE11_RAW_SCALE);

    /* Range only (integer), keep g_struParam and g_sensors in sync */
    if (ucItemSelect != 5)
        return 0;

    v = (uint32_t)g_struParam.struChannel[ucChannelSelect].struGap.Range;

    if (delta > 0)
    {
        uint32_t inc = (uint32_t)delta;
        if (v >= 65535u)
            return 0;
        v = (v + inc > 65535u) ? 65535u : (v + inc);
    }
    else
    {
        uint32_t dec = (uint32_t)(-delta);
        if (v == 0u)
            return 0;
        v = (dec > v) ? 0u : (v - dec);
    }

    g_struParam.struChannel[ucChannelSelect].struGap.Range = (u16)v;
    g_sensors[ucChannelSelect].range = (float)v;
    tjc_txt_set_text_with_id(PAGE11_TXT_RANGE_INFO, "%u", (unsigned)v);

    dp = page11_dp(ucChannelSelect);
    max_alarm_raw = page11_get_max_alarm_raw_under_range(ucChannelSelect, dp);

    low_raw = page11_quantize_raw_to_dp(page11_float_to_raw(g_sensors[ucChannelSelect].low_alarm), dp);
    if (low_raw > max_alarm_raw)
        low_raw = max_alarm_raw;
    g_sensors[ucChannelSelect].low_alarm = page11_raw_to_float(low_raw);
    g_struParam.struChannel[ucChannelSelect].struGap.lowWarn = (u16)(g_sensors[ucChannelSelect].low_alarm + 0.5f);
    page11_set_alarm_txt(PAGE11_TXT_LA_INFO, low_raw, dp);

    high_raw = page11_quantize_raw_to_dp(page11_float_to_raw(g_sensors[ucChannelSelect].high_alarm), dp);
    if (high_raw > max_alarm_raw)
        high_raw = max_alarm_raw;
    g_sensors[ucChannelSelect].high_alarm = page11_raw_to_float(high_raw);
    g_struParam.struChannel[ucChannelSelect].struGap.highWarn = (u16)(g_sensors[ucChannelSelect].high_alarm + 0.5f);
    page11_set_alarm_txt(PAGE11_TXT_HA_INFO, high_raw, dp);

    if (page11_is_twa_enabled())
    {
        twa_raw = page11_quantize_raw_to_dp(page11_float_to_raw(g_sensors[ucChannelSelect].twa), dp);
        if (twa_raw > max_alarm_raw)
            twa_raw = max_alarm_raw;
        g_sensors[ucChannelSelect].twa = page11_raw_to_float(twa_raw);
        g_struParam.struChannel[ucChannelSelect].struGap.TWA = (u16)(g_sensors[ucChannelSelect].twa + 0.5f);
    }
    page11_show_twa(ucChannelSelect, max_alarm_raw, dp);

    if (page11_is_stel_enabled())
    {
        stel_raw = page11_quantize_raw_to_dp(page11_float_to_raw(g_sensors[ucChannelSelect].stel), dp);
        if (stel_raw > max_alarm_raw)
            stel_raw = max_alarm_raw;
        g_sensors[ucChannelSelect].stel = page11_raw_to_float(stel_raw);
        g_struParam.struChannel[ucChannelSelect].struGap.STEL = (u16)(g_sensors[ucChannelSelect].stel + 0.5f);
    }
    page11_show_stel(ucChannelSelect, max_alarm_raw, dp);

    s_channelDirty[ucChannelSelect] = 1;
    return 1;
}

void gui_page11_run(void)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));

    if (uiChMax == 0)
        return;

    if (ucChannelSelect >= uiChMax)
        ucChannelSelect = (uint8_t)(uiChMax - 1);

    if (s_saved_hint_100ms > 0)
    {
        s_saved_hint_100ms--;
        if (s_saved_hint_100ms == 0 && PAGE11_TXT_SAVE_EXIT == (PAGE11_TXT_GAP + ucItemSelect))
            gui_page11_update_buttons();
    }

    if (!mid_key_long_state_1())
    {
        s_page11_k1_long_last = 0;
    }
    if (!mid_key_long_state_3())
    {
        s_page11_k3_long_last = 0;
    }

    if (mid_key_read_1())
    {
        if (PAGE11_TXT_SAVE_EXIT == (PAGE11_TXT_GAP + ucItemSelect))
        {
            if (ucChannelSelect < uiChMax && ucChannelSelect < 5 && s_channelDirty[ucChannelSelect])
            {
                gui_page11_save_alarm_range_to_flash(ucChannelSelect);
                s_channelDirty[ucChannelSelect] = 0;
            }

            if (ucChannelSelect < 5)
            {
                s_saved_hint_100ms = 10u;
            }

            gui_page11_update_buttons();
            return;
        }

        if (0 == ucItemSelect)
        {
            if (0 == ucChannelSelect)
                return;
            ucChannelSelect--;
            gui_page11_refresh_channel(ucChannelSelect);
            gui_page11_update_buttons();
            return;
        }
        else if (1 == ucItemSelect)
        {
            int32_t step_raw = page11_get_step_raw(ucChannelSelect);
            page11_alarm_apply_delta(ucChannelSelect, 1, step_raw, PAGE11_TXT_LA_INFO);
        }
        else if (2 == ucItemSelect)
        {
            int32_t step_raw = page11_get_step_raw(ucChannelSelect);
            page11_alarm_apply_delta(ucChannelSelect, 2, step_raw, PAGE11_TXT_HA_INFO);
        }
        else if (3 == ucItemSelect)
        {
            if (READ_BIT(g_sysFlag, SYS_TWA))
            {
                int32_t step_raw = page11_get_step_raw(ucChannelSelect);
                page11_alarm_apply_delta(ucChannelSelect, 3, step_raw, PAGE11_TXT_TWA_INFO);
            }
        }
        else if (4 == ucItemSelect)
        {
            if (READ_BIT(g_sysFlag, SYS_STEL))
            {
                int32_t step_raw = page11_get_step_raw(ucChannelSelect);
                page11_alarm_apply_delta(ucChannelSelect, 4, step_raw, PAGE11_TXT_STEL_INFO);
            }
        }
        else if (5 == ucItemSelect)
        {
            gui_page11_apply_step(page11_get_step_raw(ucChannelSelect));
        }

        gui_page11_update_buttons();
    }

    if (mid_key_read_3())
    {
        if (PAGE11_TXT_SAVE_EXIT == (PAGE11_TXT_GAP + ucItemSelect))
        {
            gui_set_page(ucPage);
            pageConfig[ucPage]();
            return;
        }

        if (0 == ucItemSelect)
        {
            if ((uint8_t)(uiChMax - 1) == ucChannelSelect)
                return;
            ucChannelSelect++;
            gui_page11_refresh_channel(ucChannelSelect);
            gui_page11_update_buttons();
            return;
        }
        else if (1 == ucItemSelect)
        {
            int32_t step_raw = page11_get_step_raw(ucChannelSelect);
            page11_alarm_apply_delta(ucChannelSelect, 1, -step_raw, PAGE11_TXT_LA_INFO);
        }
        else if (2 == ucItemSelect)
        {
            int32_t step_raw = page11_get_step_raw(ucChannelSelect);
            page11_alarm_apply_delta(ucChannelSelect, 2, -step_raw, PAGE11_TXT_HA_INFO);
        }
        else if (3 == ucItemSelect)
        {
            if (READ_BIT(g_sysFlag, SYS_TWA))
            {
                int32_t step_raw = page11_get_step_raw(ucChannelSelect);
                page11_alarm_apply_delta(ucChannelSelect, 3, -step_raw, PAGE11_TXT_TWA_INFO);
            }
        }
        else if (4 == ucItemSelect)
        {
            if (READ_BIT(g_sysFlag, SYS_STEL))
            {
                int32_t step_raw = page11_get_step_raw(ucChannelSelect);
                page11_alarm_apply_delta(ucChannelSelect, 4, -step_raw, PAGE11_TXT_STEL_INFO);
            }
        }
        else if (5 == ucItemSelect)
        {
            gui_page11_apply_step(-page11_get_step_raw(ucChannelSelect));
        }

        gui_page11_update_buttons();
    }

    if (mid_key_long_state_1() && ucItemSelect >= 1 && ucItemSelect <= 5)
    {
        if (!s_page11_k1_long_last)
        {
            s_page11_k1_long_last = 1;
            page11_step_up(ucChannelSelect);
            return;
        }
    }

    if (mid_key_long_state_3() && ucItemSelect >= 1 && ucItemSelect <= 5)
    {
        if (!s_page11_k3_long_last)
        {
            s_page11_k3_long_last = 1;
            page11_step_down(ucChannelSelect);
            return;
        }
    }

    if (mid_key_read_2())
    {
        tjc_set_bco((PAGE11_TXT_GAP + ucItemSelect), TJC_COLOR_BLACK);

        if (ucItemSelect >= (PAGE11_TXT_SAVE_EXIT - PAGE11_TXT_GAP))
            ucItemSelect = 0;
        else
            ucItemSelect++;

        if (!page11_item_enabled(ucItemSelect))
            ucItemSelect = page11_next_enabled_item(ucItemSelect);

        tjc_set_bco((PAGE11_TXT_GAP + ucItemSelect), TJC_COLOR_RED);
        gui_page11_update_buttons();
    }
}

void gui_page11_config(u8 page)
{
    ucPage = page;
    ucChannelSelect = 0;
    ucItemSelect = 0;
    s_last_btn_prev_text = NULL;
    s_last_btn_select_text = NULL;
    s_last_btn_next_text = NULL;
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    tjc_set_bco(PAGE11_TXT_GAP, TJC_COLOR_RED);
    tjc_txt_set_text_with_id(PAGE11_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    {
        char name_buf[32];
        UI_GetChannelNameText(0, name_buf, sizeof(name_buf));
        tjc_txt_set_text_with_id(PAGE11_TXT_GAP, "%s", name_buf);
    }
// 功能说明

    tjc_txt_set_text_with_id(PAGE11_TXT_LA, szLowAlarm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE11_TXT_HA, szHighAlarm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE11_TXT_RANGE, szRange[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE11_TXT_TWA, szTWA[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE11_TXT_STEL, szSTEL[g_struParam.ucLanguage]);

    gui_page11_refresh_channel(0);

    for (uint8_t i = 0; i < 5; i++)
    {
        s_channelDirty[i] = 0;
        s_page11_step_inited[i] = 0;
        s_page11_step_raw[i] = 0;
    }

    tjc_txt_set_text_with_id(PAGE11_TXT_SAVE_EXIT, szSaveExit[g_struParam.ucLanguage]);
    tjc_set_bco(PAGE11_TXT_GAP, TJC_COLOR_RED);
    gui_page11_update_buttons();
}
