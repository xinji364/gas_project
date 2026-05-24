#include "gui_includes.h"
#include <stdio.h>
#include <string.h>

#ifndef BOOTFLOW_DEBUG
#define BOOTFLOW_DEBUG 0
#endif

extern volatile uint32_t g_tick_10ms;
static u8 ucPage = 0;
static uint8_t s_page2_boot_flow = 0u;
static uint32_t s_page2_enter_tick_ms = 0u;

static const char *szChannel[] = {
    "通道",
    "Channel",
};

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

static const char *szExit[] = {
    "退出",
    "Exit",
};

static uint8_t gui_page2_get_decimals(uint8_t ch)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
    uint8_t dp = 0u;

    if (ch < uiChMax)
        dp = g_struParam.struChannel[ch].dotState;

    if (dp > 3u)
        dp = 3u;

    return dp;
}

static uint8_t gui_page2_channel_is_enabled(uint8_t ch)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));

    if (ch >= uiChMax)
        return 0u;

    if (g_struParam.struChannel[ch].channelState == 0u)
        return 0u;

    if (g_sensors[ch].channel_enable == 0u)
        return 0u;

    return 1u;
}

static void gui_page2_format_value_5char(uint8_t ch, float value, char *buf, uint16_t buf_len)
{
    int8_t d;
    uint8_t dp;
    char tmp[16];

    if (buf == NULL || buf_len == 0u)
        return;

    if ((value != value) || (value > 99999.0f) || (value < -9999.0f))
    {
        (void)snprintf(buf, buf_len, "-----");
        return;
    }

    dp = gui_page2_get_decimals(ch);
    if (dp > 3u)
        dp = 3u;

    for (d = (int8_t)dp; d >= 0; d--)
    {
        switch (d)
        {
        case 3:
            (void)snprintf(tmp, sizeof(tmp), "%.3f", value);
            break;
        case 2:
            (void)snprintf(tmp, sizeof(tmp), "%.2f", value);
            break;
        case 1:
            (void)snprintf(tmp, sizeof(tmp), "%.1f", value);
            break;
        default:
            (void)snprintf(tmp, sizeof(tmp), "%.0f", value);
            break;
        }

        if (strlen(tmp) <= 5u)
        {
            (void)snprintf(buf, buf_len, "%s", tmp);
            return;
        }
    }

    (void)snprintf(buf, buf_len, "-----");
}

static void gui_page2_set_channel_float(u8 txt_id, uint8_t ch, float value)
{
    char value_buf[8];

    gui_page2_format_value_5char(ch, value, value_buf, sizeof(value_buf));
    tjc_txt_set_text_with_id(txt_id, "%s", value_buf);
}

enum
{
    PAGE2_TXT_WARN = 1,
    PAGE2_IMG_POWER,
    PAGE2_TXT_GAP1,
    PAGE2_TXT_GAP2,
    PAGE2_TXT_GAP3,
    PAGE2_TXT_GAP4,
    PAGE2_TXT_GAP5,
    PAGE2_TXT_GAP1_LA, // 功能说明
    PAGE2_TXT_GAP1_HA, // 功能说明
    PAGE2_TXT_GAP1_TWA, // 功能说明
    PAGE2_TXT_GAP1_STEL, // 功能说明
    PAGE2_TXT_GAP1_RANGE, // 功能说明
    PAGE2_TXT_GAP2_LA,
    PAGE2_TXT_GAP2_HA,
    PAGE2_TXT_GAP2_TWA,
    PAGE2_TXT_GAP2_STEL,
    PAGE2_TXT_GAP2_RANGE,
    PAGE2_TXT_GAP3_LA,
    PAGE2_TXT_GAP3_HA,
    PAGE2_TXT_GAP3_TWA,
    PAGE2_TXT_GAP3_STEL,
    PAGE2_TXT_GAP3_RANGE,
    PAGE2_TXT_GAP4_LA,
    PAGE2_TXT_GAP4_HA,
    PAGE2_TXT_GAP4_TWA,
    PAGE2_TXT_GAP4_STEL,
    PAGE2_TXT_GAP4_RANGE,
    PAGE2_TXT_GAP5_LA,
    PAGE2_TXT_GAP5_HA,
    PAGE2_TXT_GAP5_TWA,
    PAGE2_TXT_GAP5_STEL,
    PAGE2_TXT_GAP5_RANGE,
    PAGE2_BTN_EXIT,
    PAGE2_TXT_LA,
    PAGE2_TXT_HA,
    PAGE2_TXT_TWA,
    PAGE2_TXT_STEL,
    PAGE2_TXT_RANGE,
    PAGE2_TXT_CHANNEL, // 功能说明
    PAGE2_TXT_TIME,
};

static uint32_t gui_page2_now_ms(void)
{
    return g_tick_10ms * 10u;
}

/**  @fn void gui_page22_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page2_run(void)
{
    if (s_page2_boot_flow)
    {
        uint32_t now = gui_page2_now_ms();
        if ((now - s_page2_enter_tick_ms) >= 5000u)
        {
            s_page2_boot_flow = 0u;
#if BOOTFLOW_DEBUG
            PrintfToUart(M0P_UART2, "[BOOTFLOW] info timeout -> preheat\r\n");
#endif
            gui_set_page(3);
            gui_page3_config();
            return;
        }
    }

    if (mid_key_read_2()) // 功能说明
    {
        if (s_page2_boot_flow || 1 == ucPage)
        {
            s_page2_boot_flow = 0u;
#if BOOTFLOW_DEBUG
            PrintfToUart(M0P_UART2, "[BOOTFLOW] info exit key -> preheat\r\n");
#endif
            gui_set_page(3);
            gui_page3_config();
        }
        else if (5 == ucPage || 6 == ucPage)
        {
            gui_set_page(ucPage);
            pageConfig[ucPage]();
        }
        return;
    }
}

void gui_page2_config(u8 page)
{
    u8 i = 0;
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
    char name_buf[32];
    static const u8 la_ids[5] = {PAGE2_TXT_GAP1_LA, PAGE2_TXT_GAP2_LA, PAGE2_TXT_GAP3_LA, PAGE2_TXT_GAP4_LA, PAGE2_TXT_GAP5_LA};
    static const u8 ha_ids[5] = {PAGE2_TXT_GAP1_HA, PAGE2_TXT_GAP2_HA, PAGE2_TXT_GAP3_HA, PAGE2_TXT_GAP4_HA, PAGE2_TXT_GAP5_HA};
    static const u8 twa_ids[5] = {PAGE2_TXT_GAP1_TWA, PAGE2_TXT_GAP2_TWA, PAGE2_TXT_GAP3_TWA, PAGE2_TXT_GAP4_TWA, PAGE2_TXT_GAP5_TWA};
    static const u8 stel_ids[5] = {PAGE2_TXT_GAP1_STEL, PAGE2_TXT_GAP2_STEL, PAGE2_TXT_GAP3_STEL, PAGE2_TXT_GAP4_STEL, PAGE2_TXT_GAP5_STEL};
    static const u8 range_ids[5] = {PAGE2_TXT_GAP1_RANGE, PAGE2_TXT_GAP2_RANGE, PAGE2_TXT_GAP3_RANGE, PAGE2_TXT_GAP4_RANGE, PAGE2_TXT_GAP5_RANGE};
    ucPage = page;
    if (1u == ucPage)
    {
        s_page2_boot_flow = 1u;
        s_page2_enter_tick_ms = gui_page2_now_ms();
#if BOOTFLOW_DEBUG
        PrintfToUart(M0P_UART2, "[BOOTFLOW] enter info page\r\n");
#endif
    }
    else
    {
        s_page2_boot_flow = 0u;
        s_page2_enter_tick_ms = 0u;
    }
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    tjc_txt_set_text_with_id(PAGE2_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE2_TXT_CHANNEL, szChannel[g_struParam.ucLanguage]);
    for (i = 0; i < 5; i++)
    {
        if (i < uiChMax)
        {
            if (gui_page2_channel_is_enabled(i))
            {
                UI_GetChannelGasNameOnlyText(i, name_buf, sizeof(name_buf));
                tjc_txt_set_text_with_id(PAGE2_TXT_GAP1 + i, "%s", name_buf);
            }
            else
            {
                tjc_txt_set_text_with_id(PAGE2_TXT_GAP1 + i, "--");
            }
        }
        else
        {
            tjc_txt_set_text_with_id(PAGE2_TXT_GAP1 + i, "--");
        }
    }
    tjc_txt_set_text_with_id(PAGE2_TXT_LA, szLowAlarm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE2_TXT_HA, szHighAlarm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE2_TXT_TWA, szTWA[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE2_TXT_STEL, szSTEL[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE2_TXT_RANGE, szRange[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE2_BTN_EXIT, szExit[g_struParam.ucLanguage]);
    // 功能说明
    for (i = 0; i < 5; i++)
    {
        if (i >= uiChMax)
        {
            tjc_txt_set_text_with_id(la_ids[i], "--");
            tjc_txt_set_text_with_id(ha_ids[i], "--");
            tjc_txt_set_text_with_id(twa_ids[i], "--");
            tjc_txt_set_text_with_id(stel_ids[i], "--");
            tjc_txt_set_text_with_id(range_ids[i], "--");
            continue;
        }

        if (!gui_page2_channel_is_enabled(i))
        {
            tjc_txt_set_text_with_id(la_ids[i], "--");
            tjc_txt_set_text_with_id(ha_ids[i], "--");
            tjc_txt_set_text_with_id(twa_ids[i], "--");
            tjc_txt_set_text_with_id(stel_ids[i], "--");
            tjc_txt_set_text_with_id(range_ids[i], "--");
            continue;
        }

        gui_page2_set_channel_float(la_ids[i], i, g_sensors[i].low_alarm);
        gui_page2_set_channel_float(ha_ids[i], i, g_sensors[i].high_alarm);
        gui_page2_set_channel_float(range_ids[i], i, g_sensors[i].range);

        if (READ_BIT(g_sysFlag, SYS_TWA))
            gui_page2_set_channel_float(twa_ids[i], i, g_sensors[i].twa);
        else
            tjc_txt_set_text_with_id(twa_ids[i], "--");

        if (READ_BIT(g_sysFlag, SYS_STEL))
            gui_page2_set_channel_float(stel_ids[i], i, g_sensors[i].stel);
        else
            tjc_txt_set_text_with_id(stel_ids[i], "--");
    }
}
