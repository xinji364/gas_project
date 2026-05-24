#include "gui_includes.h"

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

static const char *szTimeSet[] = {
    "时间显示",
    "Time Display",
};

static const char *szPswdManager[] = {
    "密码管理",
    "Password manager",
};

static const char *szReset[] = {
    "恢复出厂",
    "Factory reset",
};

static const char *szOtherSet[] = {
    "其他设置",
    "Other setting",
};

static const char *szVoiceAlarm[] = {
    "语音报警",
    "Voice Alarm",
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
    PAGE5_TXT_WARN = 1,
    PAGE5_IMG_POWER,
    PAGE5_BTN_PREVIOUS = 15,
    PAGE5_BTN_CONFIRM,
    PAGE5_BTN_NEXT,
    PAGE5_TXT_ALARMINFO,
    PAGE5_TXT_ALARMSET,
    PAGE5_TXT_ZEROSET,
    PAGE5_TXT_METERCALI,
    PAGE5_TXT_CHECK,
    PAGE5_TXT_INFODISPLAY,
    PAGE5_TXT_TIMESET,
    PAGE5_TXT_PSWDMANAGER,
    PAGE5_TXT_RESET,
    PAGE5_TXT_OTHERSET,
    PAGE5_TXT_VOICEALARM,
    PAGE5_TXT_EXIT,
    PAGE5_TXT_TIME,
};

void gui_page5_run(void)
{
    GuiKeyEvent_t key_evt = Gui_Key_ReadArbitrated();

    if (key_evt == GUI_KEY_LEFT)
    {
        if (PAGE5_TXT_ALARMINFO == ucItemSelect)
            return;
        tjc_txt_set_bco(ucItemSelect, TJC_COLOR_BLACK);
        ucItemSelect--;
        tjc_txt_set_bco(ucItemSelect, TJC_COLOR_RED);
    }
    if (key_evt == GUI_KEY_RIGHT)
    {
        if (PAGE5_TXT_EXIT == ucItemSelect)
            return;
        tjc_txt_set_bco(ucItemSelect, TJC_COLOR_BLACK);
        ucItemSelect++;
        tjc_txt_set_bco(ucItemSelect, TJC_COLOR_RED);
    }
    if (key_evt == GUI_KEY_MID)
    {
        switch (ucItemSelect)
        {
        case PAGE5_TXT_ALARMINFO:
            g_ucAlarmEntry = ALARM_ENTRY_NORMAL;
            gui_set_page(7);
            gui_page7_config();
            break;
        case PAGE5_TXT_ALARMSET:
            gui_set_page(11);
            gui_page11_config_cached(5);
            break;
        case PAGE5_TXT_ZEROSET:
            gui_set_page(12);
            gui_page12_config_cached(5);
            break;
        case PAGE5_TXT_METERCALI:
            gui_set_page(16);
            gui_page16_config_cached(5);
            break;
        case PAGE5_TXT_CHECK:
            gui_set_page(1);
            gui_page1_config_cached(5);
            break;
        case PAGE5_TXT_INFODISPLAY:
            gui_set_page(2);
            gui_page2_config_cached(5);
            break;
        case PAGE5_TXT_TIMESET:
            gui_set_page(24);
            gui_page24_config();
            break;
        case PAGE5_TXT_PSWDMANAGER:
            gui_set_page(27);
            gui_page27_config_cached(5, PSWD_MANAGE);
            break;
        case PAGE5_TXT_RESET:
            gui_set_page(27);
            gui_page27_config_cached(5, RESTORE);
            break;
        case PAGE5_TXT_OTHERSET:
            gui_set_page(19);
            gui_page19_config();
            break;
        case PAGE5_TXT_VOICEALARM:
            gui_set_page(22);
            gui_page22_config();
            break;
        case PAGE5_TXT_EXIT:
            gui_set_page(4);
            gui_page4_config();
            break;
        }
    }
}

void gui_page5_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    ucItemSelect = PAGE5_TXT_ALARMINFO;
    tjc_txt_set_bco(PAGE5_TXT_ALARMINFO, TJC_COLOR_RED);
    tjc_txt_set_text_with_id(PAGE5_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE5_TXT_ALARMINFO, szAlarmInfo[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_ALARMSET, szAlarmSet[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_ZEROSET, szZeroSet[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_METERCALI, szMeterCali[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_CHECK, szCheck[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_INFODISPLAY, szInfoDisplay[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_TIMESET, szTimeSet[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_PSWDMANAGER, szPswdManager[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_RESET, szReset[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_OTHERSET, szOtherSet[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_VOICEALARM, szVoiceAlarm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_TXT_EXIT, szExit[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_BTN_PREVIOUS, szPrevious[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE5_BTN_NEXT, szNext[g_struParam.ucLanguage]);
}
