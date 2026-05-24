#include "gui_includes.h"

static const char *szZero[] = {
    "零点",
    "Zero",
};

static const char *szSaveExit[] = {
    "保存/退出",
    "Save/Exit",
};

static const char *szSave[] = {
    "保存",
    "Save",
};

static const char *szExit[] = {
    "退出",
    "Exit",
};

static const char *szSelect[] = {
    "选择",
    "Select",
};

enum
{
    PAGE15_TXT_WARN = 1,
    PAGE15_IMG_POWER,
    PAGE15_BTN_SAVE,
    PAGE15_BTN_SELECT,
    PAGE15_BTN_EXIT,
    PAGE15_TXT_TIME,
    PAGE15_TXT_ZERO,
    PAGE15_TXT_GAP,
    PAGE15_DATA_ZERO,
    PAGE15_TXT_SAVE_EXIT,
};

/**  @fn void gui_page15_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page15_run(void)
{
    if (mid_key_read_1()) // 功能说明
    {
        gui_set_page(6);
        gui_page6_config();
        // 功能说明
    }
    if (mid_key_read_3()) // 功能说明
    {
        gui_set_page(6);
        gui_page6_config();
    }
    if (mid_key_read_2()) // 功能说明
    {
        tjc_set_bco((PAGE15_TXT_GAP + ucItemSelect), TJC_COLOR_BLACK);
        if (PAGE15_TXT_SAVE_EXIT == (PAGE15_TXT_GAP + ucItemSelect))
        {
            gui_set_page(6);
            gui_page6_config();
            return;
        }
        ucItemSelect++;
        tjc_set_bco((PAGE15_TXT_GAP + ucItemSelect), TJC_COLOR_RED);
    }
}

void gui_page15_config(void)
{
    char name_buf[32];
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    ucItemSelect = 0;
    tjc_set_bco(PAGE15_TXT_GAP, TJC_COLOR_RED);
    tjc_txt_set_text_with_id(PAGE15_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    UI_GetChannelNameText(0, name_buf, sizeof(name_buf));
    tjc_txt_set_text_with_id(PAGE15_TXT_GAP, "%s", name_buf);
    tjc_txt_set_text_with_id(PAGE15_TXT_ZERO, szZero[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE15_TXT_SAVE_EXIT, szSaveExit[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE15_BTN_SAVE, szSave[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE15_BTN_SELECT, szSelect[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE15_BTN_EXIT, szExit[g_struParam.ucLanguage]);
    tjc_int_set_value(PAGE15_DATA_ZERO, g_struParam.struChannel[0].struGap.ucZero);
}
