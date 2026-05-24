#include "gui_includes.h"

static u8 ucChannelSelect = 0;
static u8 ucWorkMode = 0;
static u8 ucAlarmMode = 0;
static u8 ucChannelState = 0;
static uint8_t s_channelDirty[5];
static uint8_t s_saved_hint_100ms = 0;

static void gui_page18_update_buttons(void);

static uint8_t gui_page18_channel_count(void)
{
    return (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
}

static void gui_page18_refresh_channel_title(void);

static u8 gui_page18_normalize_workmode(u8 mode)
{
    return (mode <= WORK_MODE_OXYGEN) ? mode : WORK_MODE_UP;
}

static void gui_page18_save_channel_to_flash(uint8_t ch)
{
    if (ch >= 5)
        return;

    GasSensor_t cfg = g_sensors[ch];

    cfg.alarm_enable = ucAlarmMode ? 1 : 0;
    cfg.channel_enable = ucChannelState ? 1 : 0;
    ucWorkMode = gui_page18_normalize_workmode(ucWorkMode);

    if (ucWorkMode == WORK_MODE_UP)
        cfg.flag_updown = 1;
    else if (ucWorkMode == WORK_MODE_DOWN)
        cfg.flag_updown = 0;
    else
        cfg.flag_updown = ucWorkMode;

    CurrentSensor_SaveOne(ch, &cfg);
    g_sensors[ch] = cfg;
}


// 功能说明
static const char *gc_szSwitchState[][2] = {
    {"关闭", "OFF"},
    {"打开", "ON"}
};

static const char *szWorkMode[] = {
    "工作模式",
    "Work Mode",
};

static const char *szAlarmMode[] = {
    "报警模式",
    "Alarm Mode",
};

static const char *szChannelState[] = {
    "通道开关",
    "Channel State",
};

static const char *szSaveExit[] = {
    "保存/退出",
    "Save/Exit",
};

static const char *szPrevious[] = {
    "上一项",
    "Previous",
};

static const char *szNext[] = {
    "下一项",
    "Next",
};

static const char *szConfirm[] = {
    "确认",
    "Confirm",
};

static const char *szSave[] = {
    "保存",
    "Save",
};

static const char *szSaved[] = {
    "已保存",
    "Saved",
};

static const char *szExit[] = {
    "退出",
    "Exit",
};

enum
{
    PAGE18_TXT_WARN = 1,
    PAGE18_IMG_POWER,
    PAGE18_BTN_PERVIOUS,
    PAGE18_BTN_CONFIRM,
    PAGE18_BTN_NEXT,
    PAGE18_TXT_TIME,
    PAGE18_TXT_WORKMODE,
    PAGE18_TXT_ALARMMODE,
    PAGE18_TXT_CHANNELSTATE,
    PAGE18_TXT_CHANNEL,
    PAGE18_TXT_WORKMODE_INFO,
    PAGE18_TXT_ALARMMODE_INFO,
    PAGE18_TXT_CHANNELSTATE_INFO,
    PAGE18_TXT_SAVE_EXITS,
};

static void gui_page18_refresh_channel_title(void)
{
    char channel_title[32];

    if (ucChannelSelect >= gui_page18_channel_count())
        return;

    UI_GetChannelNameText(ucChannelSelect, channel_title, sizeof(channel_title));
    tjc_txt_set_text_with_id(PAGE18_TXT_CHANNEL, "%s", channel_title);
}

/**  @fn void gui_page18_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
static void gui_page18_update_buttons(void)
{
    if (PAGE18_TXT_SAVE_EXITS == (PAGE18_TXT_CHANNEL + ucItemSelect))
    {
        tjc_txt_set_text_with_id(PAGE18_BTN_PERVIOUS,
            (s_saved_hint_100ms > 0) ? szSaved[g_struParam.ucLanguage] : szSave[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE18_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE18_BTN_NEXT, szExit[g_struParam.ucLanguage]);
        return;
    }

    tjc_txt_set_text_with_id(PAGE18_BTN_PERVIOUS, szPrevious[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE18_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE18_BTN_NEXT, szNext[g_struParam.ucLanguage]);
}

void gui_page18_run(void)
{
    if (s_saved_hint_100ms > 0)
    {
        s_saved_hint_100ms--;
        if (s_saved_hint_100ms == 0 && PAGE18_TXT_SAVE_EXITS == (PAGE18_TXT_CHANNEL + ucItemSelect))
            gui_page18_update_buttons();
    }

    if (mid_key_read_1())
    {
        if (PAGE18_TXT_SAVE_EXITS == (PAGE18_TXT_CHANNEL + ucItemSelect))
        {
            if (ucChannelSelect < 5)
            {
                if (s_channelDirty[ucChannelSelect])
                {
                    g_struParam.struChannel[ucChannelSelect].workModeIndex = ucWorkMode;
                    g_struParam.struChannel[ucChannelSelect].alarmMode = ucAlarmMode;
                    g_struParam.struChannel[ucChannelSelect].channelState = ucChannelState;
                    gui_page18_save_channel_to_flash(ucChannelSelect);
                    s_channelDirty[ucChannelSelect] = 0;
                }

                s_saved_hint_100ms = 10u;
            }

            gui_page18_update_buttons();
            return;
        }

        if (0 == ucItemSelect)
        {
            if (0 == ucChannelSelect)
                return;
            ucChannelSelect--;
            gui_page18_refresh_channel_title();
            // 功能说明
            tjc_txt_set_text_with_id(PAGE18_TXT_WORKMODE_INFO, gc_szWorkMode[g_struParam.struChannel[ucChannelSelect].workModeIndex][g_struParam.ucLanguage]);
            tjc_txt_set_text_with_id(PAGE18_TXT_ALARMMODE_INFO, gc_szSwitchState[g_struParam.struChannel[ucChannelSelect].alarmMode][g_struParam.ucLanguage]);
            tjc_txt_set_text_with_id(PAGE18_TXT_CHANNELSTATE_INFO, gc_szSwitchState[g_struParam.struChannel[ucChannelSelect].channelState][g_struParam.ucLanguage]);
            // 功能说明
            ucWorkMode = gui_page18_normalize_workmode(g_struParam.struChannel[ucChannelSelect].workModeIndex);
            ucAlarmMode = g_struParam.struChannel[ucChannelSelect].alarmMode;
            ucChannelState = g_struParam.struChannel[ucChannelSelect].channelState;
        }
        else if (1 == ucItemSelect)
        {
            if (0 == ucWorkMode)
                return;
            ucWorkMode--;
            tjc_txt_set_text_with_id(PAGE18_TXT_WORKMODE_INFO, gc_szWorkMode[ucWorkMode][g_struParam.ucLanguage]);
            if (ucChannelSelect < 5)
                s_channelDirty[ucChannelSelect] = 1;
        }
        else if (2 == ucItemSelect)
        {
            ucAlarmMode = !ucAlarmMode;
            tjc_txt_set_text_with_id(PAGE18_TXT_ALARMMODE_INFO, gc_szSwitchState[ucAlarmMode][g_struParam.ucLanguage]);
            if (ucChannelSelect < 5)
                s_channelDirty[ucChannelSelect] = 1;
        }
        else if (3 == ucItemSelect)
        {
            ucChannelState = !ucChannelState;
            tjc_txt_set_text_with_id(PAGE18_TXT_CHANNELSTATE_INFO, gc_szSwitchState[ucChannelState][g_struParam.ucLanguage]);
            gui_page18_refresh_channel_title();
            if (ucChannelSelect < 5)
                s_channelDirty[ucChannelSelect] = 1;
        }

        gui_page18_update_buttons();
    }
    if (mid_key_read_3())
    {
        if (PAGE18_TXT_SAVE_EXITS == (PAGE18_TXT_CHANNEL + ucItemSelect))
        {
            gui_set_page(6);
            gui_page6_config();
            return;
        }

        if (0 == ucItemSelect)
        {
            if (4 == ucChannelSelect)
                return;
            ucChannelSelect++;
            gui_page18_refresh_channel_title();
            // 功能说明
            tjc_txt_set_text_with_id(PAGE18_TXT_WORKMODE_INFO, gc_szWorkMode[g_struParam.struChannel[ucChannelSelect].workModeIndex][g_struParam.ucLanguage]);
            tjc_txt_set_text_with_id(PAGE18_TXT_ALARMMODE_INFO, gc_szSwitchState[g_struParam.struChannel[ucChannelSelect].alarmMode][g_struParam.ucLanguage]);
            tjc_txt_set_text_with_id(PAGE18_TXT_CHANNELSTATE_INFO, gc_szSwitchState[g_struParam.struChannel[ucChannelSelect].channelState][g_struParam.ucLanguage]);
            // 功能说明
            ucWorkMode = gui_page18_normalize_workmode(g_struParam.struChannel[ucChannelSelect].workModeIndex);
            ucAlarmMode = g_struParam.struChannel[ucChannelSelect].alarmMode;
            ucChannelState = g_struParam.struChannel[ucChannelSelect].channelState;
        }
        else if (1 == ucItemSelect)
        {
            uint8_t modeMax = (WORK_MODE_OXYGEN + 1u);
            if (modeMax == 0 || (ucWorkMode + 1) >= modeMax)
                return;
            ucWorkMode++;
            tjc_txt_set_text_with_id(PAGE18_TXT_WORKMODE_INFO, gc_szWorkMode[ucWorkMode][g_struParam.ucLanguage]);
            if (ucChannelSelect < 5)
                s_channelDirty[ucChannelSelect] = 1;
        }
        else if (2 == ucItemSelect)
        {
            ucAlarmMode = !ucAlarmMode;
            tjc_txt_set_text_with_id(PAGE18_TXT_ALARMMODE_INFO, gc_szSwitchState[ucAlarmMode][g_struParam.ucLanguage]);
            if (ucChannelSelect < 5)
                s_channelDirty[ucChannelSelect] = 1;
        }
        else if (3 == ucItemSelect)
        {
            ucChannelState = !ucChannelState;
            tjc_txt_set_text_with_id(PAGE18_TXT_CHANNELSTATE_INFO, gc_szSwitchState[ucChannelState][g_struParam.ucLanguage]);
            gui_page18_refresh_channel_title();
            if (ucChannelSelect < 5)
                s_channelDirty[ucChannelSelect] = 1;
        }

        gui_page18_update_buttons();
    }
    if (mid_key_read_2())
    {
        tjc_set_bco((PAGE18_TXT_CHANNEL + ucItemSelect), TJC_COLOR_BLACK);

        if (ucItemSelect >= (PAGE18_TXT_SAVE_EXITS - PAGE18_TXT_CHANNEL))
            ucItemSelect = 0;
        else
            ucItemSelect++;

        tjc_set_bco((PAGE18_TXT_CHANNEL + ucItemSelect), TJC_COLOR_RED);
        gui_page18_update_buttons();
    }
}


void gui_page18_config(void)
{
    CALENDAR_T struCal;
    s_saved_hint_100ms = 0;
    if_rtc_get(&struCal);

    for (uint8_t i = 0; i < 5; i++)
    {
        s_channelDirty[i] = 0;
    }

    ucItemSelect = 0;
    ucChannelSelect = 0; // 功能说明

    ucWorkMode = gui_page18_normalize_workmode(g_struParam.struChannel[ucChannelSelect].workModeIndex);
    ucAlarmMode = g_struParam.struChannel[ucChannelSelect].alarmMode;
    ucChannelState = g_struParam.struChannel[ucChannelSelect].channelState;

    tjc_set_bco(PAGE18_TXT_CHANNEL, TJC_COLOR_RED);
    tjc_txt_set_text_with_id(PAGE18_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    gui_page18_refresh_channel_title();
    tjc_txt_set_text_with_id(PAGE18_TXT_WORKMODE, szWorkMode[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE18_TXT_WORKMODE_INFO, gc_szWorkMode[ucWorkMode][g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE18_TXT_ALARMMODE, szAlarmMode[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE18_TXT_ALARMMODE_INFO, gc_szSwitchState[ucAlarmMode][g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE18_TXT_CHANNELSTATE, szChannelState[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE18_TXT_CHANNELSTATE_INFO, gc_szSwitchState[ucChannelState][g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE18_TXT_SAVE_EXITS, szSaveExit[g_struParam.ucLanguage]);
    gui_page18_update_buttons();
}
