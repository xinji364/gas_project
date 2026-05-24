#include "gui_includes.h"
#include "adc_gase.h"

static u8 ucChannelSelect = 0;

extern volatile uint32_t u32AdcRestult1;
extern volatile uint32_t u32AdcRestult2;
extern volatile uint32_t u32AdcRestult3;
extern volatile uint32_t u32AdcRestult4;
extern volatile uint32_t u32AdcRestult5;

static const char *szZero[] = {
    "标定",
    "Calibration",
};

static const char *szSaveExit[] = {
    "保存/退出",
    "Save/Exit",
};

static const char *szPrevious[] = {
    "前一页",
    "Previous",
};

static const char *szNext[] = {
    "后一页",
    "Next",
};

static const char *szSelect[] = {
    "选择",
    "Select",
};

enum
{
    PAGE14_TXT_WARN = 1,
    PAGE14_IMG_POWER,
    PAGE14_TXT_GAP,
    PAGE14_DATA_ZERO,
    PAGE14_TXT_SAVE_EXIT,
    PAGE14_BTN_PERVIOUS,
    PAGE14_BTN_SELECT,
    PAGE14_BTN_NEXT,
    PAGE14_TXT_TIME,
    PAGE14_TXT_ZERO,
};

static uint8_t gui_page14_channel_count(void)
{
    return (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
}

static void gui_page14_refresh_gap_text(void)
{
    char name_buf[32];
    UI_GetChannelNameText(ucChannelSelect, name_buf, sizeof(name_buf));
    tjc_txt_set_text_with_id(PAGE14_TXT_GAP, "%s", name_buf);
}

/**  @fn void gui_page14_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page14_run(void)
{
    if (mid_key_read_1()) // 功能说明
    {
        if (0 == ucItemSelect) // 功能说明
        {
            if (0 == ucChannelSelect)
                return;
            ucChannelSelect--;
            gui_page14_refresh_gap_text();
        }
        else if (1 == ucItemSelect) // 功能说明
        {
            if (0 == g_struParam.struChannel[ucChannelSelect].struGap.ucZero)
                return;
            g_struParam.struChannel[ucChannelSelect].struGap.ucZero--;
            tjc_int_set_value(PAGE14_DATA_ZERO, g_struParam.struChannel[ucChannelSelect].struGap.ucZero);
        }
    }
    if (mid_key_read_3()) // 功能说明
    {
        if (0 == ucItemSelect) // 功能说明
        {
            if ((uint8_t)(gui_page14_channel_count() - 1u) == ucChannelSelect)
                return;
            ucChannelSelect++;
            gui_page14_refresh_gap_text();
        }
        else if (1 == ucItemSelect)
        {
            if (100 == g_struParam.struChannel[ucChannelSelect].struGap.ucZero)
                return;
            g_struParam.struChannel[ucChannelSelect].struGap.ucZero++;
						GasSensor_UpdateConc(g_struParam.struChannel[ucChannelSelect].struGap.ucZero++);
            tjc_int_set_value(PAGE14_DATA_ZERO, g_struParam.struChannel[ucChannelSelect].struGap.ucZero);
        }
    }
    if (mid_key_read_2()) // 功能说明
    {
        tjc_set_bco((PAGE14_TXT_GAP + ucItemSelect), TJC_COLOR_BLACK);
        if (PAGE14_TXT_SAVE_EXIT == (PAGE14_TXT_GAP + ucItemSelect))
        {
            gui_set_page(5);
            gui_page5_config();
            return;
        }
        ucItemSelect++;
        tjc_set_bco((PAGE14_TXT_GAP + ucItemSelect), TJC_COLOR_RED);
    }
}

void gui_page14_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    ucItemSelect = 0;
    ucChannelSelect = 0;
    tjc_set_bco(PAGE14_TXT_GAP, TJC_COLOR_RED);
    tjc_txt_set_text_with_id(PAGE14_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    gui_page14_refresh_gap_text();
    tjc_txt_set_text_with_id(PAGE14_TXT_ZERO, szZero[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE14_TXT_SAVE_EXIT, szSaveExit[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE14_BTN_PERVIOUS, szPrevious[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE14_BTN_SELECT, szSelect[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE14_BTN_NEXT, szNext[g_struParam.ucLanguage]);
    tjc_int_set_value(PAGE14_DATA_ZERO, g_struParam.struChannel[0].struGap.ucZero);
}
