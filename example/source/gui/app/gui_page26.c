#include "gui_includes.h"

static const char *szTurnOff[] = {
    "设备关机中...",
    "Device is shutting down...",
};

enum
{
    PAGE26_TXT_WARN = 1,
    PAGE26_IMG_POWER,
    PAGE26_TXT_TURNOFF,
    PAGE26_TXT_TIME,
};

/**  @fn void gui_page26_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page26_run(void)
{
    // 功能说明
}

void gui_page26_config(void)
{
	  CALENDAR_T struCal;
    if_rtc_get(&struCal);
    tjc_txt_set_text_with_id(PAGE26_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE26_TXT_TURNOFF, szTurnOff[g_struParam.ucLanguage]);
}
