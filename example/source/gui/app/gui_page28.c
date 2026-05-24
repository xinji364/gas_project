#include "gui_includes.h"

#include "adc_gase.h"
extern volatile uint8_t g_sensor_expired_mask; // 功能说明
#define PAGE28_DEBUG 0
#define PAGE28_KEY_DEBUG 0
extern volatile uint8_t g_sensor_fault_mask; // 功能说明
extern volatile uint8_t g_charge_prompt_active;
extern volatile uint8_t g_charge_full;

static u8 ucPageInitFlag = 0;
static u8 s_mode = 0;
static u8 s_charge_full = 0;
static u8 s_fault_return_page = 4;
static uint16_t s_lora_rx_node_id = 0;
static uint8_t s_lora_rx_alarm_type = 0;
static uint8_t s_lora_rx_cnt = 0;
static uint8_t s_apply_cache_valid = 0;
static uint8_t s_apply_cache_mode = 0xFFu;
static uint8_t s_apply_cache_full = 0xFFu;
static uint8_t s_apply_dup_logged = 0;

static const char *szSensorLifeExpired[] = {
    "传感器寿命到期",
    "Sensor life expired",
};

static const char *szSensorFault[] = {
    "传感器故障",
    "Sensor fault",
};

static const char *szLoraFault[] = {
    "LoRa故障",
    "LoRa fault",
};

static const char *szLoraRxAlarmTitle[] = {
    "收到报警",
    "Alarm received",
};

static const char *szLocalNodeIdTitle[] = {
    "本机ID",
    "Node ID",
};

static const char *szFallAlarm[] = {
    "报警",
    "Alarm",
};

static const char *szFallAlarmHint[] = {
    "跌倒报警",
    "Fall alarm",
};

static const char *szCharging[] = {
    "充电中",
    "Charging",
};

static const char *szChargedFull[] = {
    "已充满",
    "Charged",
};

static const char *szChargeDisconnected[] = {
    "充电已断开",
    "Charge disconnected",
};

enum
{
    PAGE28_TXT_WARN = 1,
    PAGE28_IMG_POWER,
    PAGE28_TXT_BACK,
    PAGE28_TXT_TOPIC,
    PAGE28_TXT_COUNT,
};

/**
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */
static int gui_page28_build_channels_text(uint8_t mask, char *buf, int buf_size)
{
    int len = 0;
    int first = 1;
    int channel_count = 0;
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));

    for (uint8_t ch = 0; ch < uiChMax; ch++)
    {
        if (mask & (1U << ch))
            channel_count++;
    }

    if (channel_count == 0)
    {
        buf[0] = '\0';
        return 0;
    }

    for (uint8_t ch = 0; ch < uiChMax; ch++)
    {
        if (mask & (1U << ch))
        {
            if (!first)
            {
                if (len < buf_size - 1)
                {
                    buf[len++] = ',';
                    if (len < buf_size - 1)
                        buf[len++] = ' ';
                }
            }
            first = 0;

            char ch_name_buf[32];
            const char *ch_name;
            int ch_name_len = 0;

            if (EtoWarmup_IsActive(ch))
            {
                (void)snprintf(ch_name_buf, sizeof(ch_name_buf), "%s",
                               (g_struParam.ucLanguage == 0u) ? "预热" : "Preheat");
            }
            else
            {
                UI_GetChannelNameText(ch, ch_name_buf, sizeof(ch_name_buf));
            }
            ch_name = ch_name_buf;
            while (ch_name[ch_name_len] != '\0' && ch_name_len < 20)
                ch_name_len++;

            if (len + ch_name_len < buf_size - 1)
            {
                for (int i = 0; i < ch_name_len; i++)
                    buf[len++] = ch_name[i];
            }
        }
    }

    buf[len] = '\0';
    return len;
}

static uint8_t gui_page28_filter_enabled_channels(uint8_t mask)
{
    uint8_t out = 0u;
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));

    for (uint8_t ch = 0; ch < uiChMax; ch++)
    {
        if ((mask & (1u << ch)) == 0u)
            continue;

        /* 与主页一致：兼容多来源使能位，任一为启用即参与显示 */
        if ((g_struParam.struChannel[ch].channelState == 0u) &&
            (g_sensors[ch].channel_enable == 0u) &&
            (g_sensors[ch].work_enable == 0u))
            continue;

        out |= (uint8_t)(1u << ch);
    }

    return out;
}

static const char *gui_page28_lora_alarm_type_text(uint8_t alarm_type)
{
    if (g_struParam.ucLanguage == 0)
    {
        if (alarm_type == 1u) return "气体报警";
        if (alarm_type == 2u) return "跌倒报警";
        if (alarm_type == 3u) return "SOS报警";
        return "未知报警";
    }

    if (alarm_type == 1u) return "Gas alarm";
    if (alarm_type == 2u) return "Fall alarm";
    if (alarm_type == 3u) return "SOS alarm";
    return "Unknown alarm";
}

static void gui_page28_apply(void)
{
#if PAGE28_DEBUG
    PrintfToUart(M0P_UART2, "[Page28] apply mode=%u full=%u page=%u\r\n",
                 (unsigned)s_mode, (unsigned)s_charge_full, (unsigned)g_ucPageNum);
#endif
    if (s_mode == 1)
    {
        if (s_apply_cache_valid &&
            s_apply_cache_mode == 1u &&
            s_apply_cache_full == s_charge_full &&
            g_ucPageNum == 28u)
        {
#if PAGE28_DEBUG
            if (!s_apply_dup_logged)
            {
                PrintfToUart(M0P_UART2, "[Page28] apply skip duplicate mode=%u arg=%u\r\n",
                             (unsigned)s_mode, (unsigned)s_charge_full);
                s_apply_dup_logged = 1u;
            }
#endif
            Wdt_Feed();
            return;
        }
        s_apply_cache_valid = 1u;
        s_apply_cache_mode = 1u;
        s_apply_cache_full = s_charge_full;
        s_apply_dup_logged = 0u;

#if PAGE28_DEBUG
        PrintfToUart(M0P_UART2, "[Page28] charge text=%s full=%u\r\n",
                     s_charge_full ? "charged" : "charging",
                     (unsigned)s_charge_full);
#endif
        Wdt_Feed();
        tjc_txt_set_text_with_id(PAGE28_TXT_TOPIC,
                                 s_charge_full ? szChargedFull[g_struParam.ucLanguage]
                                               : szCharging[g_struParam.ucLanguage]);
        Wdt_Feed();
        tjc_txt_set_text_with_id(PAGE28_TXT_COUNT, "");
        Wdt_Feed();
#if PAGE28_DEBUG
        PrintfToUart(M0P_UART2, "[Page28] text set done\r\n");
#endif
        return;
    }

    char channel_text[64];

    if (s_mode == 2)
    {
        gui_page28_build_channels_text(g_sensor_fault_mask, channel_text, sizeof(channel_text));
        tjc_txt_set_text_with_id(PAGE28_TXT_TOPIC, szSensorFault[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE28_TXT_COUNT, channel_text);
        return;
    }

    if (s_mode == 5)
    {
        tjc_txt_set_text_with_id(PAGE28_TXT_TOPIC, szChargeDisconnected[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE28_TXT_COUNT, "");
#if PAGE28_DEBUG
        PrintfToUart(M0P_UART2, "[Page28] disconnect text set done\r\n");
#endif
        return;
    }

    if (s_mode == 3)
    {
        tjc_txt_set_text_with_id(PAGE28_TXT_TOPIC, szLoraFault[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE28_TXT_COUNT, "");
        return;
    }

    if (s_mode == 4)
    {
        char text[80];
        snprintf(text, sizeof(text), "编号:%u\r\n报警类型:%s\r\n计数:%u",
                 (unsigned)s_lora_rx_node_id,
                 gui_page28_lora_alarm_type_text(s_lora_rx_alarm_type),
                 (unsigned)s_lora_rx_cnt);
        tjc_txt_set_text_with_id(PAGE28_TXT_TOPIC, szLoraRxAlarmTitle[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE28_TXT_COUNT, text);
        return;
    }

    if (s_mode == 6)
    {
        char text[32];
        snprintf(text, sizeof(text), "编号:%u", (unsigned)LoRa_GetNodeId());
        tjc_txt_set_text_with_id(PAGE28_TXT_TOPIC, szLocalNodeIdTitle[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE28_TXT_COUNT, text);
        return;
    }

    if (s_mode == 7)
    {
        tjc_txt_set_text_with_id(PAGE28_TXT_TOPIC, szFallAlarm[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE28_TXT_COUNT, szFallAlarmHint[g_struParam.ucLanguage]);
        return;
    }

    gui_page28_build_channels_text(gui_page28_filter_enabled_channels(g_sensor_expired_mask),
                                   channel_text,
                                   sizeof(channel_text));
    tjc_txt_set_text_with_id(PAGE28_TXT_TOPIC, szSensorLifeExpired[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE28_TXT_COUNT, channel_text);
}
void gui_page28_run(void)
{
    u8 key_evt;
    GuiKeyEvent_t gui_key_evt;

    if (!ucPageInitFlag)
    {
        gui_page28_apply();
        ucPageInitFlag = 1;
    }

    if (s_mode == 1)
    {
        (void)Gui_Key_ReadArbitrated();
        return;
    }

    gui_key_evt = Gui_Key_ReadArbitrated();
    key_evt = (u8)(gui_key_evt != GUI_KEY_NONE);

    /* Fault/Lora fault popup must always be dismissible by key. */
    if ((s_mode == 2) || (s_mode == 3) || (s_mode == 4) || (s_mode == 5) || (s_mode == 6) || (s_mode == 7))
    {
        if (key_evt)
        {
            u8 back = s_fault_return_page;
            if (back > 30)
                back = 4;
            /* 避免退出弹窗同轮按键残留到目标页导致重复动作/卡死 */
            mid_key_block_until_release();
            gui_set_page(back);
            pageConfig[back]();
            if (back == 4u)
            {
                gui_page4_suppress_heavy_refresh_100ms(5u);
                gui_page4_block_key_after_popup(500u);
            }
        }
        return;
    }

    if (g_charge_prompt_active)
        return;

    if (key_evt)
    {
        /* 避免退出弹窗同轮按键残留到主页导致重复动作/卡死 */
        mid_key_block_until_release();
        gui_set_page(4);
        gui_page4_config();
        gui_page4_suppress_heavy_refresh_100ms(5u);
        gui_page4_block_key_after_popup(500u);
        return;
    }
}

void gui_page28_config(void)
{
#if PAGE28_DEBUG
    PrintfToUart(M0P_UART2, "[Page28] config default cur=%u charge=%u full=%u\r\n",
                 (unsigned)g_ucPageNum,
                 (unsigned)g_charge_prompt_active,
                 (unsigned)g_charge_full);
#endif
    ucPageInitFlag = 0;
    if (g_charge_prompt_active)
    {
        s_mode = 1;
        s_charge_full = g_charge_full ? 1 : 0;
        gui_page28_apply();
        return;
    }
    s_mode = 0;
    gui_page28_apply();
}

void gui_page28_config_charge(u8 full)
{
#if PAGE28_DEBUG
    PrintfToUart(M0P_UART2, "[Page28] config charge full=%u cur=%u\r\n",
                 (unsigned)full, (unsigned)g_ucPageNum);
#endif
    ucPageInitFlag = 0;
    s_mode = 1;
    s_charge_full = full ? 1 : 0;
    gui_page28_apply();
}

void gui_page28_clear_apply_cache(void)
{
    s_apply_cache_valid = 0u;
    s_apply_cache_mode = 0xFFu;
    s_apply_cache_full = 0xFFu;
    s_apply_dup_logged = 0u;
}

void gui_page28_refresh_current_popup(void)
{
    ucPageInitFlag = 0u;
    gui_page28_clear_apply_cache();
    gui_page28_apply();
}

void gui_page28_config_charge_disconnected(u8 return_page)
{
#if PAGE28_DEBUG
    PrintfToUart(M0P_UART2, "[Page28] config disconnect ret=%u cur=%u\r\n",
                 (unsigned)return_page, (unsigned)g_ucPageNum);
#endif
    ucPageInitFlag = 0;
    s_mode = 5;
    s_fault_return_page = (return_page <= 30) ? return_page : 4;
    gui_page28_apply();
}

void gui_page28_config_fault(u8 return_page)
{
    ucPageInitFlag = 0;
    s_mode = 2;
    s_fault_return_page = (return_page <= 30) ? return_page : 4;
    gui_page28_apply();
}

void gui_page28_config_lora_fault(u8 return_page)
{
    ucPageInitFlag = 0;
    s_mode = 3;
    s_fault_return_page = (return_page <= 30) ? return_page : 4;
    gui_page28_apply();
}

void gui_page28_config_lora_rx_alarm(uint16_t node_id, uint8_t alarm_type, uint8_t cnt, u8 return_page)
{
    ucPageInitFlag = 0;
    s_mode = 4;
    s_lora_rx_node_id = node_id;
    s_lora_rx_alarm_type = alarm_type;
    s_lora_rx_cnt = cnt;
    s_fault_return_page = (return_page <= 30) ? return_page : 4;
    gui_page28_apply();
}

void gui_page28_config_local_node_id(u8 return_page)
{
    ucPageInitFlag = 0;
    s_mode = 6;
    s_fault_return_page = (return_page <= 30) ? return_page : 4;
    gui_page28_apply();
}

void gui_page28_config_fall_alarm(u8 return_page)
{
    ucPageInitFlag = 0;
    s_mode = 7;
    s_fault_return_page = (return_page <= 30) ? return_page : 4;
    gui_page28_apply();
}






