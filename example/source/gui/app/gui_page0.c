#include "gui_includes.h"

extern uint8_t WakeTraceWindowActive(void);

 char *szLogo[] = {
    "诺尔科技",
    "Nuoer Technology",
};

static const char *szSV[] = {
    "软件版本号",
    "Software version",
};

enum
{
    PAGE0_TXT_WARN = 1,
    PAGE0_IMG_POWER,
    PAGE0_TXT_TOPIC,
    PAGE0_TXT_SV_TOPIC,
    PAGE0_TXT_SV_INFO,
    PAGE0_TXT_TIME,
};

void gui_page0_run(void)
{
    if (WakeTraceWindowActive())
    {
    }
    gui_page0_config();
    if (WakeTraceWindowActive())
    {
    }   /* 恢复原有运行态相关配置，保证首页显示完整 */

    if (if_get_check_state())
    {
        gui_set_page(1);
        gui_page1_config_cached(0);
    }
}

void gui_page0_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    tjc_txt_set_text_with_id(PAGE0_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE0_TXT_TOPIC, UI_GetBrandName());
    tjc_txt_set_text_with_id(PAGE0_TXT_SV_TOPIC, szSV[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE0_TXT_SV_INFO, "V1.0.0");
}
