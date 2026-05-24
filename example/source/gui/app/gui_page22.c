#include "gui_includes.h"

static const char *szVoiceStateOn[] = {
    "语音报警已开启",
    "Voice alarm is ON",
};

static const char *szVoiceStateOff[] = {
    "语音报警已关闭",
    "Voice alarm is OFF",
};

static const char *szOn[] = {
    "开启",
    "On",
};

static const char *szOff[] = {
    "关闭",
    "Off",
};

static const char *szExit[] = {
    "退出",
    "Exit",
};

enum
{
    PAGE22_TXT_WARN = 1,
    PAGE22_IMG_POWER,
    PAGE22_TXT_QUESTION,
    PAGE22_BTN_ON,
    PAGE22_BTN_EXIT,
    PAGE22_BTN_OFF,
    PAGE22_TXT_TIME,
};

/**  @fn void gui_page22_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page22_run(void)
{
    GuiKeyEvent_t key_evt = Gui_Key_ReadArbitrated();

    if (key_evt == GUI_KEY_LEFT) // 功能说明
    {
        g_struParam.ucVoiceAlarmState = 1;
        SystemSetting_SetVoiceAlarmEnable(1);
//        TestBoard_PB00_Enable();
        gui_set_page(5);
        gui_page5_config();
    }
    if (key_evt == GUI_KEY_RIGHT) // 功能说明
    {
        g_struParam.ucVoiceAlarmState = 0;
        SystemSetting_SetVoiceAlarmEnable(0);
//        TestBoard_PB00_Disable();
        gui_set_page(5);
        gui_page5_config();
    }
    if (key_evt == GUI_KEY_MID) // 功能说明
    {
        gui_set_page(5);
        gui_page5_config();
    }
}

void gui_page22_config(void)
{
    CALENDAR_T struCal;
    uint8_t voice_on;

    if_rtc_get(&struCal);
    voice_on = g_struParam.ucVoiceAlarmState ? 1u : 0u;
    tjc_txt_set_text_with_id(PAGE22_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE22_TXT_QUESTION,
                             voice_on ? szVoiceStateOn[g_struParam.ucLanguage]
                                      : szVoiceStateOff[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE22_BTN_OFF, szOff[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE22_BTN_ON, szOn[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE22_BTN_EXIT, szExit[g_struParam.ucLanguage]);
}
