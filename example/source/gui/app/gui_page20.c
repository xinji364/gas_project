#include "gui_includes.h"

static const char *szBackTime[] = {
    "背光时间",
    "Backlight Time",
};

static const char *szOnDisplay[] = {
    "常亮",
    "On display",
};

static const char *sz15Second[] = {
    "15s",
    "15 Second",
};

static const char *sz25SecondPowerOff[] = {
    "30S",
    "30S Power Off",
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
    PAGE20_TXT_WARN = 1,
    PAGE20_IMG_POWER,
    PAGE20_TXT_BACKTIME,
    PAGE20_TXT_ONDISPLAY,
    PAGE20_TXT_10S,
    PAGE20_TXT_30S,
    PAGE20_BTN_PERVIOUS,
    PAGE20_BTN_CONFIRM,
    PAGE20_BTN_NEXT,
    PAGE20_TXT_TIME,
};

void gui_page20_run(void)
{
    GuiKeyEvent_t key_evt = Gui_Key_ReadArbitrated();

    if (g_struSys.dim == 0)
    {
        if (key_evt != GUI_KEY_NONE)
        {
        tjc_gui_set_dim(30);
        g_struSys.dim = 30;
        }
        return;
    }

    if (key_evt == GUI_KEY_LEFT)
    {
        if (0 == ucItemSelect)
            return;
        tjc_set_bco((PAGE20_TXT_ONDISPLAY + ucItemSelect), TJC_COLOR_BLACK);
        ucItemSelect--;
        tjc_set_bco((PAGE20_TXT_ONDISPLAY + ucItemSelect), TJC_COLOR_RED);
    }

    if (key_evt == GUI_KEY_RIGHT)
    {
        if (2 == ucItemSelect)
            return;
        tjc_set_bco((PAGE20_TXT_ONDISPLAY + ucItemSelect), TJC_COLOR_BLACK);
        ucItemSelect++;
        tjc_set_bco((PAGE20_TXT_ONDISPLAY + ucItemSelect), TJC_COLOR_RED);
    }

    if (key_evt == GUI_KEY_MID)
    {
        BacklightMode_t mode = BACKLIGHT_ALWAYS_ON;

        if (0 == ucItemSelect)
        {
            g_struParam.backLightTime = 0;
            mode = BACKLIGHT_ALWAYS_ON;
        }
        else if (1 == ucItemSelect)
        {
            g_struParam.backLightTime = 15;
            mode = BACKLIGHT_15_SEC;
        }
        else if (2 == ucItemSelect)
        {
            g_struParam.backLightTime = 30;
            mode = BACKLIGHT_25_SEC_POWER_OFF;
        }

        SystemSetting_SetBacklightMode(mode);
        if_set_light_time(g_struParam.backLightTime);
        gui_set_page(5);
        gui_page5_config();
    }
}

void gui_page20_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);

    if (0 == g_struParam.backLightTime)
    {
        ucItemSelect = 0;
    }
    else if (15 == g_struParam.backLightTime)
    {
        ucItemSelect = 1;
    }
    else if (30 == g_struParam.backLightTime)
    {
        ucItemSelect = 2;
    }
    else
    {
        ucItemSelect = 0;
    }

    tjc_set_bco(PAGE20_TXT_ONDISPLAY, TJC_COLOR_BLACK);
    tjc_set_bco(PAGE20_TXT_10S, TJC_COLOR_BLACK);
    tjc_set_bco(PAGE20_TXT_30S, TJC_COLOR_BLACK);
    tjc_set_bco((PAGE20_TXT_ONDISPLAY + ucItemSelect), TJC_COLOR_RED);

    tjc_txt_set_text_with_id(PAGE20_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE20_TXT_BACKTIME, szBackTime[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE20_TXT_ONDISPLAY, szOnDisplay[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE20_TXT_10S, sz15Second[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE20_TXT_30S, sz25SecondPowerOff[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE20_BTN_PERVIOUS, szPrevious[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE20_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE20_BTN_NEXT, szNext[g_struParam.ucLanguage]);
}
