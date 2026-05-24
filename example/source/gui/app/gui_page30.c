#include "gui_includes.h"

/*
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 */

static u8 ucPage = 0; // 功能说明
static u8 s_itemSelect = 0; // 功能说明
static u8 s_cntZero = 0; // 功能说明
static u8 s_saved_hint_100ms = 0;

/* 功能说明 */
static const char *szAllZero[] = {
    "全部调零",
    "Clear All",
};

static const char *szZeroText[] = {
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

enum
{
    PAGE11_TXT_WARN = 1,
    PAGE11_IMG_POWER,
    PAGE11_TXT_LA_UNIT,
    PAGE11_TXT_HA_UNIT,
    PAGE11_TXT_TWA_UNIT,
    PAGE11_TXT_STEL_UNIT,
    PAGE11_TXT_RANGE_UNIT,
    PAGE11_TXT_LA,
    PAGE11_TXT_HA,
    PAGE11_TXT_TWA,
    PAGE11_BTN_PERVIOUS,
    PAGE11_BTN_SELECT,
    PAGE11_BTN_NEXT,
    PAGE11_TXT_STEL,
    PAGE11_TXT_RANGE,
    PAGE11_TXT_TIME,
    PAGE11_TXT_GAP,
    PAGE11_TXT_LA_INFO,
    PAGE11_TXT_HA_INFO,
    PAGE11_TXT_TWA_INFO,
    PAGE11_TXT_STEL_INFO,
    PAGE11_TXT_RANGE_INFO,
    PAGE11_TXT_SAVE_EXIT,
};

/* 功能说明 */
static const u8 s_nameIds[5] = {
    PAGE11_TXT_LA,
    PAGE11_TXT_HA,
    PAGE11_TXT_TWA,
    PAGE11_TXT_STEL,
    PAGE11_TXT_RANGE,
};

static const u8 s_infoIds[5] = {
    PAGE11_TXT_LA_INFO,
    PAGE11_TXT_HA_INFO,
    PAGE11_TXT_TWA_INFO,
    PAGE11_TXT_STEL_INFO,
    PAGE11_TXT_RANGE_INFO,
};

static const u8 s_unitIds[5] = {
    PAGE11_TXT_LA_UNIT,
    PAGE11_TXT_HA_UNIT,
    PAGE11_TXT_TWA_UNIT,
    PAGE11_TXT_STEL_UNIT,
    PAGE11_TXT_RANGE_UNIT,
};

/* 功能说明 */
static void gui_page30_update_buttons(void)
{
    if (s_itemSelect == 0)
    {
        /* 功能说明 */
        tjc_txt_set_text_with_id(PAGE11_BTN_PERVIOUS, szPrevious[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE11_BTN_SELECT, szSelect[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE11_BTN_NEXT, szNext[g_struParam.ucLanguage]);
    }
    else
    {
        /* 功能说明 */
        tjc_txt_set_text_with_id(PAGE11_BTN_PERVIOUS,
            (s_saved_hint_100ms > 0) ? szSaved[g_struParam.ucLanguage] : szSave[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE11_BTN_SELECT, szConfirm[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE11_BTN_NEXT, szExit[g_struParam.ucLanguage]);
    }
}

/* 功能说明 */
static void gui_page30_refresh_voltage_all(void)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));

    for (u8 ch = 0; ch < uiChMax && ch < 5; ch++)
    {
        u8 unitId = s_unitIds[ch];
        uint16_t mv = GasSensor_GetVoltage_mV(ch);
        tjc_txt_set_text_with_id(unitId, "%d", mv); // 功能说明
    }
}

void gui_page30_run(void)
{
    if (s_saved_hint_100ms > 0)
    {
        s_saved_hint_100ms--;
        if (s_saved_hint_100ms == 0 && s_itemSelect == 1)
            gui_page30_update_buttons();
    }

    /* 功能说明 */
    s_cntZero++;
    if (s_cntZero >= 3)
    {
        s_cntZero = 0;
        gui_page30_refresh_voltage_all();
    }

    /* 功能说明 */
    if (mid_key_read_2())
    {
        if (s_itemSelect == 0)
        {
            tjc_set_bco(PAGE11_TXT_GAP, TJC_COLOR_BLACK);
            s_itemSelect = 1;
            tjc_set_bco(PAGE11_TXT_SAVE_EXIT, TJC_COLOR_RED);
        }
        else
        {
            tjc_set_bco(PAGE11_TXT_SAVE_EXIT, TJC_COLOR_BLACK);
            s_itemSelect = 0;
            tjc_set_bco(PAGE11_TXT_GAP, TJC_COLOR_RED);
            s_saved_hint_100ms = 0;
        }

        gui_page30_update_buttons();
        return;
    }

    /* 功能说明 */
    if (s_itemSelect == 0)
    {
        (void)mid_key_read_1();
        (void)mid_key_read_3();
        return;
    }

    /* 功能说明 */
    if (s_itemSelect == 1)
    {
        /* 功能说明 */
        if (mid_key_read_1())
        {
            /* 功能说明 */

            uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
            for (u8 ch = 0; ch < uiChMax && ch < 5; ch++)
            {
                GasSensor_ZeroCalibration(ch);
            }

            s_saved_hint_100ms = 10u;
            gui_page30_update_buttons();
            return;
        }

        /* 功能说明 */
        if (mid_key_read_3())
        {
            gui_set_page(12);
            gui_page12_config_cached(ucPage);   /* 返回 page12，并保留来源页信息 */
            return;
        }
    }
}

void gui_page30_config(u8 page)
{
    ucPage = page;
    s_itemSelect = 0;
    s_cntZero = 0;
    s_saved_hint_100ms = 0;

    CALENDAR_T struCal;
    if_rtc_get(&struCal);

    /* 功能说明 */
    tjc_txt_set_text_with_id(PAGE11_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);

    /* 功能说明 */
    tjc_txt_set_text_with_id(PAGE11_TXT_GAP, szAllZero[g_struParam.ucLanguage]);
    tjc_set_bco(PAGE11_TXT_GAP, TJC_COLOR_RED);

    /* 功能说明 */
    {
        uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
        for (u8 ch = 0; ch < uiChMax && ch < 5; ch++)
        {
            u8 nameId = s_nameIds[ch];
            u8 infoId = s_infoIds[ch];
            u8 unitId = s_unitIds[ch];
            char name_buf[32];

            UI_GetChannelNameText(ch, name_buf, sizeof(name_buf));
            tjc_txt_set_text_with_id(nameId, "%s", name_buf);

            /* 功能说明 */
            tjc_txt_set_text_with_id(infoId, szZeroText[g_struParam.ucLanguage]);

            /* 功能说明 */
            uint16_t mv = GasSensor_GetVoltage_mV(ch);
            tjc_txt_set_text_with_id(unitId, "%d", mv);
        }
    }

    /* 功能说明 */
    tjc_txt_set_text_with_id(PAGE11_TXT_SAVE_EXIT, szSaveExit[g_struParam.ucLanguage]);
    tjc_set_bco(PAGE11_TXT_SAVE_EXIT, TJC_COLOR_BLACK);

    gui_page30_update_buttons();
}
