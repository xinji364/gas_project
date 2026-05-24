#include "gui_includes.h"

static const char *szLanguageSetting[] = {
    "设置语言",
    "Language Setting",
};

static const char *szChinese[] = {
    "中文",
    "Chinese",
};

static const char *szEnglish[] = {
    "英文",
    "English",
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
    PAGE29_TXT_WARN = 1,
    PAGE29_IMG_POWER,
    PAGE29_TXT_LANGUAGE_SETTING,
    PAGE29_TXT_CHINESE,
    PAGE29_TXT_ENGLISH,
    PAGE29_TXT_EXIT,
    PAGE29_BTN_PREVIOUS,
    PAGE29_BTN_CONFIRM,
    PAGE29_BTN_NEXT,
    PAGE29_TXT_TIME,
};

/**  @fn void gui_page29_run(void)
 * 功能说明
 *  @return none
 */
void gui_page29_run(void)
{
    if (mid_key_read_1()) // 功能说明
    {
        if (0 == ucItemSelect)
            return;
        tjc_set_bco((PAGE29_TXT_CHINESE + ucItemSelect), TJC_COLOR_BLACK);
        ucItemSelect--;
        tjc_set_bco((PAGE29_TXT_CHINESE + ucItemSelect), TJC_COLOR_RED);
    }
    if (mid_key_read_3()) // 功能说明
    {
        if (2 == ucItemSelect)
            return;
        tjc_set_bco((PAGE29_TXT_CHINESE + ucItemSelect), TJC_COLOR_BLACK);
        ucItemSelect++;
        tjc_set_bco((PAGE29_TXT_CHINESE + ucItemSelect), TJC_COLOR_RED);
    }
    if (mid_key_read_2()) // 功能说明
    {
        if (0 == ucItemSelect)
        {
            g_struParam.ucLanguage = 0; // 功能说明
            SystemSetting_SetLanguage(LANG_CHINESE);
        }
        else if (1 == ucItemSelect)
        {
            g_struParam.ucLanguage = 1; // 功能说明
            SystemSetting_SetLanguage(LANG_ENGLISH);
        }
        else if (2 == ucItemSelect)
        {
            // 功能说明
            gui_set_page(6);
            gui_page6_config();
            return;
        }

        // 功能说明
        gui_page29_config();
    }
}

/**  @fn void gui_page29_config(void)
 * 功能说明
 *  @return none
 */
void gui_page29_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    ucItemSelect = 0;

    tjc_set_bco(PAGE29_TXT_CHINESE, TJC_COLOR_BLACK);
    tjc_set_bco(PAGE29_TXT_ENGLISH, TJC_COLOR_BLACK);
    tjc_set_bco(PAGE29_TXT_EXIT, TJC_COLOR_BLACK);
    tjc_set_bco((PAGE29_TXT_CHINESE + ucItemSelect), TJC_COLOR_RED);

    tjc_txt_set_text_with_id(PAGE29_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE29_TXT_LANGUAGE_SETTING, szLanguageSetting[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE29_TXT_CHINESE, szChinese[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE29_TXT_ENGLISH, szEnglish[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE29_TXT_EXIT, szExit[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE29_BTN_PREVIOUS, szPrevious[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE29_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE29_BTN_NEXT, szNext[g_struParam.ucLanguage]);
}
