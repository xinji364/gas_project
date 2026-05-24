#include "gui_includes.h"

// 功能说明

static u8 ucPage = 0;
static u8 ucChannelSelect = 0;


static uint8_t s_saved_hint_100ms = 0;
static uint8_t s_last_voltage_channel = 0xFFu;
static uint16_t s_last_voltage_mv = 0xFFFFu;
static uint32_t s_last_rtc_sod = 0xFFFFFFFFu;
static const char *s_last_btn_previous_text = NULL;
static const char *s_last_btn_select_text = NULL;
static const char *s_last_btn_next_text = NULL;

static const char *szZero[] = {
    "零点",
    "Zero",
};

static const char *szSaveExit[] = {
    "保存/退出",
    "Save/Exit",
};

static const char *szPrevious[] = {
    "上一页",
    "Previous",
};

static const char *szNext[] = {
    "下一页",
    "Next",
};

static const char *szSelect[] = {
    "选择",
    "Select",
};

static const char *szSave[] = {
    "保存",
    "Save",
};

static const char *szSaved[] = {
    "已保存",
    "Saved",
};

static const char *szConfirm[] = {
    "确认",
    "Confirm",
};

static const char *szExit[] = {
    "退出",
    "Exit",
};

static const char *szClearAll[] = {
    "全部清零",
    "Clear All",
};

enum
{
    PAGE12_TXT_WARN = 1,
    PAGE12_IMG_POWER,
    PAGE12_TXT_ZERO,
    PAGE12_BTN_PERVIOUS,
    PAGE12_BTN_SELECT,
    PAGE12_BTN_NEXT,
    PAGE12_TXT_TIME,
    PAGE12_TXT_GAP,
    PAGE12_DATA_ZERO,
    PAGE12_TXT_SAVE_EXIT,
    PAGE12_TXT_CLEAR_ALL,
};

/**  @fn void gui_page12_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */

static void gui_page12_update_buttons(void)
{
    const char *prev_text;
    const char *select_text;
    const char *next_text;

    if (2 == ucItemSelect)
    {
        prev_text = (s_saved_hint_100ms > 0) ? szSaved[g_struParam.ucLanguage] : szSave[g_struParam.ucLanguage];
        select_text = szConfirm[g_struParam.ucLanguage];
        next_text = szExit[g_struParam.ucLanguage];
    }
    else
    {
        prev_text = szPrevious[g_struParam.ucLanguage];
        select_text = szSelect[g_struParam.ucLanguage];
        next_text = szNext[g_struParam.ucLanguage];
    }

    if (s_last_btn_previous_text != prev_text)
    {
        s_last_btn_previous_text = prev_text;
        tjc_txt_set_text_with_id(PAGE12_BTN_PERVIOUS, prev_text);
    }

    if (s_last_btn_select_text != select_text)
    {
        s_last_btn_select_text = select_text;
        tjc_txt_set_text_with_id(PAGE12_BTN_SELECT, select_text);
    }

    if (s_last_btn_next_text != next_text)
    {
        s_last_btn_next_text = next_text;
        tjc_txt_set_text_with_id(PAGE12_BTN_NEXT, next_text);
    }
}

static void gui_page12_refresh_voltage(void)
{
    uint16_t mv;

    if (ucChannelSelect < 5) // 功能说明
    {
        mv = GasSensor_GetVoltage_mV(ucChannelSelect);
        if (s_last_voltage_channel != ucChannelSelect || s_last_voltage_mv != mv)
        {
            s_last_voltage_channel = ucChannelSelect;
            s_last_voltage_mv = mv;
            tjc_int_set_value(PAGE12_DATA_ZERO, mv);
        }
    }
    else
    {
        s_last_voltage_channel = 0xFFu;
        s_last_voltage_mv = 0xFFFFu;
    }
}

static void gui_page12_refresh_gap_text(void)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
    char name_buf[32];

    if (ucChannelSelect < uiChMax)
    {
        UI_GetChannelNameText(ucChannelSelect, name_buf, sizeof(name_buf));
        tjc_txt_set_text_with_id(PAGE12_TXT_GAP, "%s", name_buf);
    }
    else
    {
        tjc_txt_set_text_with_id(PAGE12_TXT_GAP, szClearAll[g_struParam.ucLanguage]);
    }
}


void gui_page12_run(void)
{

    CALENDAR_T cal;
    if (0 == if_rtc_get(&cal))
    {
        u32 cur_sod = (u32)cal.hour * 3600u + (u32)cal.minute * 60u + (u32)cal.second;

        if (0xFFFFFFFFu == s_last_rtc_sod)
        {
            s_last_rtc_sod = cur_sod;
        }
        else
        {
            u32 diff = (cur_sod + 86400u - s_last_rtc_sod) % 86400u;
            if (diff)
            {
                s_last_rtc_sod = cur_sod;
                gui_page12_refresh_voltage();
            }
        }
    }
    if (s_saved_hint_100ms > 0)
    {
        s_saved_hint_100ms--;
        if (s_saved_hint_100ms == 0 && 2 == ucItemSelect)
            gui_page12_update_buttons();
    }

    if (mid_key_read_1())
    {
        if (2 == ucItemSelect)
        {
            if (ucChannelSelect < 5) // 功能说明
            {
                gui_page12_refresh_voltage();
                GasSensor_ZeroCalibration(ucChannelSelect);

                s_saved_hint_100ms = 10u;
                gui_page12_update_buttons();
            }
            return;
        }

        if (0 == ucItemSelect)
        {
            if (0 == ucChannelSelect)
                return;
            ucChannelSelect--;
            gui_page12_refresh_gap_text();
            if (ucChannelSelect < 5)
                gui_page12_refresh_voltage();
        }
    }

    if (mid_key_read_3())
    {
        if (2 == ucItemSelect)
        {
            gui_set_page(ucPage);
            pageConfig[ucPage]();
            return;
        }

        if (0 == ucItemSelect)
        {
            if (5 == ucChannelSelect) // 功能说明
                return;
            ucChannelSelect++;
            gui_page12_refresh_gap_text();
            if (ucChannelSelect < 5)
                gui_page12_refresh_voltage();
        }
    }

    if (mid_key_read_2())
    {
        if (2 == ucItemSelect)
        {
            s_saved_hint_100ms = 0;
            tjc_set_bco(PAGE12_TXT_SAVE_EXIT, TJC_COLOR_BLACK);
            ucItemSelect = 0;
            tjc_set_bco(PAGE12_TXT_GAP, TJC_COLOR_RED);
            gui_page12_update_buttons();
            return;
        }

        if (0 == ucItemSelect && 5 == ucChannelSelect)
        {
            // 功能说明
            gui_set_page(30);
            gui_page30_config_cached(ucPage); // 功能说明
            return;
        }

        tjc_set_bco((PAGE12_TXT_GAP + ucItemSelect), TJC_COLOR_BLACK);
        if (ucItemSelect >= 2)
            ucItemSelect = 0;
        else
            ucItemSelect++;
        tjc_set_bco((PAGE12_TXT_GAP + ucItemSelect), TJC_COLOR_RED);
        gui_page12_update_buttons();
    }
}

void gui_page12_config(u8 page)
{
    ucPage = page;
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    ucItemSelect = 0;
    ucChannelSelect = 0;
    s_saved_hint_100ms = 0;
    s_last_voltage_channel = 0xFFu;
    s_last_voltage_mv = 0xFFFFu;
    s_last_rtc_sod = 0xFFFFFFFFu;
    s_last_btn_previous_text = NULL;
    s_last_btn_select_text = NULL;
    s_last_btn_next_text = NULL;
    tjc_set_bco(PAGE12_TXT_GAP, TJC_COLOR_RED);
    tjc_txt_set_text_with_id(PAGE12_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    gui_page12_refresh_gap_text();
    tjc_txt_set_text_with_id(PAGE12_TXT_ZERO, szZero[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE12_TXT_SAVE_EXIT, szSaveExit[g_struParam.ucLanguage]);
    gui_page12_update_buttons();
    gui_page12_refresh_voltage();
}

