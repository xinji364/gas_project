#include "gui_includes.h"

static const char *szFallStateOn[] = {
    "跌倒报警已开启",
    "Fall alarm is ON",
};

static const char *szFallStateOff[] = {
    "跌倒报警已关闭",
    "Fall alarm is OFF",
};

static const char *szYes[] = {
    "开启",
    "ON",
};

static const char *szNo[] = {
    "关闭",
    "OFF",
};

static const char *szExit[] = {
    "退出",
    "Exit",
};

enum
{
    PAGE21_TXT_WARN = 1,
    PAGE21_IMG_POWER,
    PAGE21_TXT_QUESTION,
    PAGE21_BTN_YES,
    PAGE21_BTN_EXIT,
    PAGE21_BTN_NO,
    PAGE21_TXT_TIME,
};

/**  @fn void gui_page21_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page21_run(void)
{
    GuiKeyEvent_t key_evt = Gui_Key_ReadArbitrated();

    if (key_evt == GUI_KEY_LEFT) // 功能说明
    {
        g_struParam.ucFallAlarmState = 0;
        SystemSetting_SetFallAlarmEnable(0);
        gui_set_page(5);
        gui_page5_config();
    }
    if (key_evt == GUI_KEY_RIGHT) // 功能说明
    {
        g_struParam.ucFallAlarmState = 1;
        SystemSetting_SetFallAlarmEnable(1);
        gui_set_page(5);
        gui_page5_config();
    }
    if (key_evt == GUI_KEY_MID) // 功能说明
    {
        gui_set_page(5);
        gui_page5_config();
    }
}

void gui_page21_config(void)
{
    CALENDAR_T struCal;
    uint8_t fall_on;
    if_rtc_get(&struCal);
    fall_on = g_struParam.ucFallAlarmState ? 1u : 0u;
    tjc_txt_set_text_with_id(PAGE21_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE21_TXT_QUESTION,
                             fall_on ? szFallStateOn[g_struParam.ucLanguage]
                                     : szFallStateOff[g_struParam.ucLanguage]);
    /* 仅交换显示位置：开启/关闭互换，不改按键业务逻辑 */
    tjc_txt_set_text_with_id(PAGE21_BTN_NO, szYes[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE21_BTN_YES, szNo[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE21_BTN_EXIT, szExit[g_struParam.ucLanguage]);
}
