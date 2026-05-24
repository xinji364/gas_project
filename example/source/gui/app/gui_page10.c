#include "gui_includes.h"
#include "flash_manager.h"

static const char *szTopic[] = {
    "清除记录中...",
    "Clearing records...",
};

enum
{
    PAGE10_TXT_WARN = 1,
    PAGE10_IMG_POWER,
    PAGE10_BAR,
    PAGE10_TXT_TOPIC,
    PAGE10_TXT_TIME,
};
static u8 cnt_zero = 0;
static u8 duty = 0;
/**  @fn void gui_page10_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page10_run(void)
{
    cnt_zero++;
    if (cnt_zero >= 10)
    {
        cnt_zero = 0;

        if (duty < 100)
            duty = (u8)(duty + 20);

        if (duty > 100)
            duty = 100;

        tjc_bar_set_value(PAGE10_BAR, duty);
        if (duty >= 100)
        {
            gui_set_page(6);
            gui_page6_config();
            return;
        }
    }
}

void gui_page10_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);

    cnt_zero = 0;
    duty = 0;

    tjc_txt_set_text_with_id(PAGE10_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE10_TXT_TOPIC, szTopic[g_struParam.ucLanguage]);
    tjc_bar_set_value(PAGE10_BAR, 0);

    if (g_ucAlarmDeleteAction == ALARM_DELETE_ALL)
    {
        (void)Alarm_ClearAll();
    }
    else if (g_ucAlarmDeleteAction == ALARM_DELETE_ONE)
    {
        (void)Alarm_DeleteByOrder((uint32_t)g_uiAlarmDeleteOrder);
    }

    g_ucAlarmDeleteAction = ALARM_DELETE_NONE;
}
