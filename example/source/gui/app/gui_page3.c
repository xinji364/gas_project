#include "gui_includes.h"

/* 功能说明 */
static u8  ucCountDown = 0; // 功能说明
static u16 page3_tick = 0; // 功能说明

/* 功能说明 */
static const char *szPreheat[] = {
    "设备预热中...",
    "Preheating...",
};

static const char *szExit[] = {
    "退出",
    "Exit",
};

enum
{
    PAGE3_TXT_WARN = 1,
    PAGE3_IMG_POWER,
    PAGE3_TXT_TOPIC,
    PAGE3_DATA_COUNT,
    PAGE3_BTN_EXIT,
    PAGE3_TXT_TIME,
};

/**
 * 功能说明
 */
void gui_page3_run(void)
{

    /* 功能说明 */
    page3_tick++;
    if (page3_tick >= 10) // 功能说明
    {
        page3_tick = 0;

        if (ucCountDown > 0)
        {
            ucCountDown--;
            tjc_int_set_value(PAGE3_DATA_COUNT, ucCountDown);
        }
    }

    /* 功能说明 */
    if (ucCountDown == 0 || (mid_key_read_1() || mid_key_read_3()))
    {
        gui_set_page(4);
        gui_page4_config();
        return;
    }
}


/**
 * 功能说明
 */
void gui_page3_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);

    ucCountDown = 60; // 功能说明
    page3_tick  = 0; // 功能说明

    tjc_txt_set_text_with_id(PAGE3_TXT_TIME,
                             "%02d:%02d",
                             struCal.hour,
                             struCal.minute);

    tjc_txt_set_text_with_id(PAGE3_TXT_TOPIC,
                             szPreheat[g_struParam.ucLanguage]);

    tjc_int_set_value(PAGE3_DATA_COUNT, ucCountDown);
    tjc_txt_set_text_with_id(PAGE3_BTN_EXIT,
                             szExit[g_struParam.ucLanguage]);
}


//#include "gui_includes.h"

//static u8 ucCountDown;

//static const char *szPreheat[] = {
// 功能说明
//    "Preheating...",
//};

//static const char *szExit[] = {
// 功能说明
//    "Exit",
//};

//enum
//{
//    PAGE3_TXT_WARN = 1,
//    PAGE3_IMG_POWER,
//    PAGE3_TXT_TOPIC,
//    PAGE3_DATA_COUNT,
//    PAGE3_BTN_EXIT,
//    PAGE3_TXT_TIME,
//};

///**  @fn void gui_page22_run(UI_BTN_T *pBtn)
// 功能说明
// 功能说明
// 功能说明
// *  @return none
// */
//void gui_page3_run(void)
//{
//    if (g_uiGuiTimer1 >= 100) // 1s
//    {
//        g_uiGuiTimer1 = 0;
//        ucCountDown--;
//        tjc_int_set_value(PAGE3_DATA_COUNT, ucCountDown);
//    }
// 功能说明
//    {
//        gui_set_page(4);
//        gui_page4_config();
//        return;
//    }
//}

//void gui_page3_config(void)
//{
//    CALENDAR_T struCal;
//    if_rtc_get(&struCal);
//    ucCountDown = 60;
//    tjc_txt_set_text_with_id(PAGE3_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
//    tjc_txt_set_text_with_id(PAGE3_TXT_TOPIC, szPreheat[g_struParam.ucLanguage]);
//    tjc_int_set_value(PAGE3_DATA_COUNT, ucCountDown);
//    tjc_txt_set_text_with_id(PAGE3_BTN_EXIT, szExit[g_struParam.ucLanguage]);
//}
