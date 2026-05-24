#include "gui_includes.h"

extern volatile uint8_t g_sensor_expired;
extern volatile uint8_t g_sensor_expired_mask;
extern volatile uint8_t g_sensor_life_prompt_shown;

static const char *szAlarmInfo[] = {
    "报警信息",
    "Alarm Info",
};

static const char *szAlarmSet[] = {
    "报警设置",
    "Alarm setting",
};

static const char *szZeroSet[] = {
    "零点设置",
    "Zero setting",
};

static const char *szMeterCali[] = {
    "仪表标定",
    "Meter Cali",
};

static const char *szCheck[] = {
    "自检",
    "Check",
};

static const char *szInfoDisplay[] = {
    "信息显示",
    "Info display",
};

static const char *szLanguageSet[] = {
    "语言设置",
    "Language setting",
};

static const char *szPswdManager[] = {
    "密码管理",
    "Password manager",
};

static const char *szReset[] = {
    "恢复出厂",
    "Factory reset",
};

static const char *szChannelSet[] = {
    "通道设置",
    "Channel setting",
};

static const char *szWorkMode[] = {
    "工作模式",
    "Work Mode",
};

static const char *szExit[] = {
    "退出",
    "Exit",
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

enum
{
    PAGE6_TXT_WARN = 1,
    PAGE6_IMG_POWER,
    PAGE6_BTN_PREVIOUS = 15,
    PAGE6_BTN_CONFIRM,
    PAGE6_BTN_NEXT,
    PAGE6_TXT_ALARMINFO,
    PAGE6_TXT_ALARMSET,
    PAGE6_TXT_ZEROSET,
    PAGE6_TXT_METERCALI,
    PAGE6_TXT_CHECK,
    PAGE6_TXT_INFODISPLAY,
    PAGE6_TXT_TIMESET,
    PAGE6_TXT_PSWDMANAGER,
    PAGE6_TXT_RESET,
    PAGE6_TXT_CHANNELSET,
    PAGE6_TXT_WORKMODE,
    PAGE6_TXT_EXIT,
    PAGE6_TXT_TIME,
};

#define PAGE6_LIFE_R_TRIPLE_HIT_CNT      3u
#define PAGE6_LIFE_R_TRIPLE_WINDOW_SEC   2u

static uint8_t s_page6_exit_r_click_cnt = 0u;
static uint32_t s_page6_exit_r_click_sod = 0xFFFFFFFFu;

static uint32_t page6_get_rtc_second_of_day(void)
{
    CALENDAR_T cal = {0};
    if (if_rtc_get(&cal) != 0)
    {
        return 0xFFFFFFFFu;
    }
    return ((uint32_t)cal.hour * 3600u + (uint32_t)cal.minute * 60u + (uint32_t)cal.second);
}

static void page6_reset_exit_right_triple_click(void)
{
    s_page6_exit_r_click_cnt = 0u;
    s_page6_exit_r_click_sod = 0xFFFFFFFFu;
}

static void page6_refresh_sensor_life_expired_state(void)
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

/**  @fn void gui_page6_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page6_run(void)
{
    GuiKeyEvent_t key_evt = Gui_Key_ReadArbitrated();

    if (key_evt == GUI_KEY_LEFT) // 功能说明
    {
        if (PAGE6_TXT_ALARMINFO == ucItemSelect)
            return;
        page6_reset_exit_right_triple_click();
        tjc_txt_set_bco(ucItemSelect, TJC_COLOR_BLACK);
        ucItemSelect--;
        tjc_txt_set_bco(ucItemSelect, TJC_COLOR_RED);
    }
    if (key_evt == GUI_KEY_RIGHT) // 功能说明
    {
        if (PAGE6_TXT_EXIT == ucItemSelect)
        {
            uint32_t now_sod = page6_get_rtc_second_of_day();
            uint8_t window_ok = 0u;

            if ((s_page6_exit_r_click_sod != 0xFFFFFFFFu) && (now_sod != 0xFFFFFFFFu))
            {
                uint32_t diff = (now_sod + 86400u - s_page6_exit_r_click_sod) % 86400u;
                if (diff <= PAGE6_LIFE_R_TRIPLE_WINDOW_SEC)
                {
                    window_ok = 1u;
                }
            }

            if (!window_ok)
            {
                s_page6_exit_r_click_cnt = 0u;
            }

            s_page6_exit_r_click_sod = now_sod;
            if (s_page6_exit_r_click_cnt < 0xFFu)
            {
                s_page6_exit_r_click_cnt++;
            }

            PrintfToUart(M0P_UART2, "[LIFE] exit item right click %u/3\r\n", s_page6_exit_r_click_cnt);

            if (s_page6_exit_r_click_cnt >= PAGE6_LIFE_R_TRIPLE_HIT_CNT)
            {
                int rc = SensorLife_ExtendExpiredAllFromNow();
                if (rc >= 0)
                {
                    PrintfToUart(M0P_UART2, "[LIFE] clear all expired by exit item right triple\r\n");
                    page6_refresh_sensor_life_expired_state();
                }
                else
                {
                    PrintfToUart(M0P_UART2, "[LIFE] clear all expired save failed\r\n");
                }

                page6_reset_exit_right_triple_click();
            }
            return;
        }
        page6_reset_exit_right_triple_click();
        tjc_txt_set_bco(ucItemSelect, TJC_COLOR_BLACK);
        ucItemSelect++;
        tjc_txt_set_bco(ucItemSelect, TJC_COLOR_RED);
    }
    if (key_evt == GUI_KEY_MID) // 功能说明
    {
        switch (ucItemSelect)
        {
        case PAGE6_TXT_ALARMINFO:
            g_ucAlarmEntry = ALARM_ENTRY_ADVANCED;
            gui_set_page(7);
            gui_page7_config();
            break;
        case PAGE6_TXT_ALARMSET:
            gui_set_page(11);
            gui_page11_config_cached(6);
            break;
        case PAGE6_TXT_ZEROSET:
            gui_set_page(12);
            gui_page12_config_cached(6);
            break;
        case PAGE6_TXT_METERCALI:
            gui_set_page(16);
            gui_page16_config_cached(6);
            break;
        case PAGE6_TXT_CHECK:
            gui_set_page(1);
            gui_page1_config_cached(6);
            break;
        case PAGE6_TXT_INFODISPLAY:
            gui_set_page(2);
            gui_page2_config_cached(6);
            break;
        case PAGE6_TXT_TIMESET:
            gui_set_page(29);
            gui_page29_config();
            break;
        case PAGE6_TXT_PSWDMANAGER:
            gui_set_page(27);
            gui_page27_config_cached(6, PSWD_MANAGE);
            break;
        case PAGE6_TXT_RESET:
            gui_set_page(27);
            gui_page27_config_cached(6, RESTORE);
            break;
        case PAGE6_TXT_CHANNELSET:
            gui_set_page(17);
            gui_page17_config();
            break;
        case PAGE6_TXT_WORKMODE:
            gui_set_page(27);
            gui_page27_config_cached(6, WORKMODE);
            break;
        case PAGE6_TXT_EXIT:
            gui_set_page(4);
            gui_page4_config();
            break;
        }
    }
}

void gui_page6_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    page6_reset_exit_right_triple_click();
    ucItemSelect = PAGE6_TXT_ALARMINFO;
    tjc_txt_set_bco(ucItemSelect, TJC_COLOR_RED);
    tjc_txt_set_text_with_id(PAGE6_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE6_TXT_ALARMINFO, szAlarmInfo[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_ALARMSET, szAlarmSet[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_ZEROSET, szZeroSet[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_METERCALI, szMeterCali[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_CHECK, szCheck[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_INFODISPLAY, szInfoDisplay[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_TIMESET, szLanguageSet[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_PSWDMANAGER, szPswdManager[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_RESET, szReset[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_CHANNELSET, szChannelSet[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_WORKMODE, szWorkMode[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_TXT_EXIT, szExit[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_BTN_PREVIOUS, szPrevious[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE6_BTN_NEXT, szNext[g_struParam.ucLanguage]);
}
