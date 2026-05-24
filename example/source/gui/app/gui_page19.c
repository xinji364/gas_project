#include "gui_includes.h"

static u8 menu = 0;

static const char *szBack[] = {
    "背光设置",
    "Backlight settings",
};

static const char *szFallAlarm[] = {
    "跌倒报警设置",
    "Fall alarm setting",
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
    PAGE19_TXT_WARN = 1,
    PAGE19_IMG_POWER,
    PAGE19_TXT_BACKLIGHT,
    PAGE19_TXT_FALLALARM,
    PAGE19_BTN_PERVIOUS,
    PAGE19_BTN_CONFIRM,
    PAGE19_BTN_NEXT,
    PAGE19_TXT_TIME,
};

/**  @fn void gui_page19_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page19_run(void)
{
    GuiKeyEvent_t key_evt = Gui_Key_ReadArbitrated();

    if (key_evt == GUI_KEY_LEFT) // 功能说明
    {
        tjc_set_bco(PAGE19_TXT_FALLALARM, TJC_COLOR_BLACK);
        menu = !menu;
        tjc_set_bco(PAGE19_TXT_BACKLIGHT, TJC_COLOR_RED);
    }
    if (key_evt == GUI_KEY_RIGHT) // 功能说明
    {
        tjc_set_bco(PAGE19_TXT_BACKLIGHT, TJC_COLOR_BLACK);
        menu = !menu;
        tjc_set_bco(PAGE19_TXT_FALLALARM, TJC_COLOR_RED);
    }
    if (key_evt == GUI_KEY_MID) // 功能说明
    {
        if (1 == menu) // 功能说明
        {
            gui_set_page(21);
            gui_page21_config();
        }
        else if (0 == menu) // 功能说明
        {
            gui_set_page(20);
            gui_page20_config();
        }
    }
}

void gui_page19_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    
    /* 功能说明 */
    menu = 0;
    
    /* 功能说明 */
    tjc_set_bco(PAGE19_TXT_BACKLIGHT, (menu == 0) ? TJC_COLOR_RED : TJC_COLOR_BLACK);
    tjc_set_bco(PAGE19_TXT_FALLALARM, (menu == 1) ? TJC_COLOR_RED : TJC_COLOR_BLACK);
    
    tjc_txt_set_text_with_id(PAGE19_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE19_TXT_BACKLIGHT, szBack[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE19_TXT_FALLALARM, szFallAlarm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE19_BTN_PERVIOUS, szPrevious[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE19_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE19_BTN_NEXT, szNext[g_struParam.ucLanguage]);
}
