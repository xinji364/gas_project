#include "gui_includes.h"

static const char *szQuestion[] = {
    "是否清除报警信息？",
    "Do you want to clear the alarm message?",
};

static const char *szYes[] = {
    "全部清除",
    "Clear All",
};

static const char *szNo[] = {
    "清除此条",
    "Clear One",
};

static const char *szExit[] = {
    "退出",
    "Exit",
};

enum
{
    PAGE9_TXT_WARN = 1,
    PAGE9_IMG_POWER,
    PAGE9_TXT_QUESTION,
    PAGE9_BTN_YES,
    PAGE9_BTN_EXIT,
    PAGE9_BTN_NO,
    PAGE9_TXT_TIME,
};

/**  @fn void gui_page9_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page9_run(void)
{
    if (mid_key_read_1())
    {
        g_ucAlarmDeleteAction = ALARM_DELETE_ALL;
        gui_set_page(10);
        gui_page10_config();
        return;
    }

    if (mid_key_read_3())
    {
        g_ucAlarmDeleteAction = ALARM_DELETE_ONE;
        g_uiAlarmDeleteOrder = (g_struSys.uiCurrentLog > 0) ? (u32)(g_struSys.uiCurrentLog - 1) : 0;
        gui_set_page(10);
        gui_page10_config();
        return;
    }

    if (mid_key_read_2())
    {
        gui_set_page(6);
        gui_page6_config();
        return;
    }
}

void gui_page9_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    tjc_txt_set_text_with_id(PAGE9_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE9_TXT_QUESTION, szQuestion[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE9_BTN_NO, szNo[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE9_BTN_YES, szYes[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE9_BTN_EXIT, szExit[g_struParam.ucLanguage]);
}
