#include "gui_includes.h"

static const char *szTimeSet[] = {
    "时间设置",
    "Time Setting",
};

static const char *szYear[] = {
    "年",
    "Year",
};

static const char *szMonth[] = {
    "月",
    "Month",
};

static const char *szDay[] = {
    "日",
    "Day",
};

static const char *szHour[] = {
    "时",
    "Hour",
};

static const char *szMinute[] = {
    "分",
    "Minute",
};

static const char *szSecond[] = {
    "秒",
    "Second",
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
    PAGE24_TXT_WARN = 1,
    PAGE24_IMG_POWER,
    PAGE24_TXT_TIMESET,
    PAGE24_TXT_YEAR,
    PAGE24_TXT_MONTH,
    PAGE24_TXT_DAY,
    PAGE24_TXT_HOUR,
    PAGE24_TXT_MINUTE,
    PAGE24_TXT_SECOND,
    PAGE24_BTN_PERVIOUS,
    PAGE24_BTN_CONFIRM,
    PAGE24_BTN_NEXT,
    PAGE24_TXT_TIME,
    PAGE24_DATA_YEAR,
    PAGE24_DATA_MONTH,
    PAGE24_DATA_DAY,
    PAGE24_DATA_HOUR,
    PAGE24_DATA_MINUTE,
    PAGE24_DATA_SECOND,
};

static CALENDAR_T s_editCal;
static u8 s_editInit = 0;

/* 功能说明 */
static u16 page24_normalize_year(u16 year)
{
    if (year < 100U)
        return (u16)(2000U + year);

    return year;
}

/* 功能说明 */
static u8 page24_is_leap_year(u16 year)
{
    year = page24_normalize_year(year);

    if (((year % 4U == 0U) && (year % 100U != 0U)) ||
        (year % 400U == 0U))
    {
        return 1;
    }

    return 0;
}

static u8 page24_days_in_month(u16 year, u8 month)
{
    static const u8 day_tbl[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month < 1)
        month = 1;
    if (month > 12)
        month = 12;

    if (month == 2)
        return (u8)(page24_is_leap_year(year) ? 29 : 28);

    return day_tbl[month - 1];
}

static void page24_clamp_calendar(CALENDAR_T *cal)
{
    u8 max_day;

    if (!cal)
        return;

    /* 功能说明 */
    cal->year = page24_normalize_year(cal->year);
    if (cal->year < 2000U)
        cal->year = 2000U;
    if (cal->year > 2099U)
        cal->year = 2099U;

    if (cal->month < 1)
        cal->month = 1;
    if (cal->month > 12)
        cal->month = 12;

    if (cal->hour > 23)
        cal->hour = 23;
    if (cal->minute > 59)
        cal->minute = 59;
    if (cal->second > 59)
        cal->second = 59;

    max_day = page24_days_in_month(cal->year, cal->month);
    if (cal->day < 1)
        cal->day = 1;
    if (cal->day > max_day)
        cal->day = max_day;
}

/* 功能说明 */
static u8 page24_calc_week_monday1(u16 year, u8 month, u8 day)
{
    static const u8 t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    u16 y = page24_normalize_year(year);
    u8 m = month;
    u8 w;

    if (m < 3)
        y--;

    w = (u8)((y + y / 4 - y / 100 + y / 400 + t[m - 1] + day) % 7);

    /* 功能说明 */
    if (w == 0)
        return 7;

    return w;
}

static void page24_refresh_all_data(void)
{
    /* 功能说明 */
    tjc_int_set_value(PAGE24_DATA_YEAR, s_editCal.year);
    tjc_int_set_value(PAGE24_DATA_MONTH, s_editCal.month);
    tjc_int_set_value(PAGE24_DATA_DAY, s_editCal.day);
    tjc_int_set_value(PAGE24_DATA_HOUR, s_editCal.hour);
    tjc_int_set_value(PAGE24_DATA_MINUTE, s_editCal.minute);
    tjc_int_set_value(PAGE24_DATA_SECOND, s_editCal.second);
}

static void page24_refresh_one_data(u8 item)
{
    switch (item)
    {
    case 0:
        /* 功能说明 */
        tjc_int_set_value(PAGE24_DATA_YEAR, s_editCal.year);
        break;

    case 1:
        tjc_int_set_value(PAGE24_DATA_MONTH, s_editCal.month);
        break;

    case 2:
        tjc_int_set_value(PAGE24_DATA_DAY, s_editCal.day);
        break;

    case 3:
        tjc_int_set_value(PAGE24_DATA_HOUR, s_editCal.hour);
        tjc_txt_set_text_with_id(PAGE24_TXT_TIME, "%02d:%02d", s_editCal.hour, s_editCal.minute);
        break;

    case 4:
        tjc_int_set_value(PAGE24_DATA_MINUTE, s_editCal.minute);
        tjc_txt_set_text_with_id(PAGE24_TXT_TIME, "%02d:%02d", s_editCal.hour, s_editCal.minute);
        break;

    case 5:
        tjc_int_set_value(PAGE24_DATA_SECOND, s_editCal.second);
        break;

    default:
        break;
    }
}

/**  @fn void gui_page24_run(void)
 * 功能说明
 */
void gui_page24_run(void)
{
    GuiKeyEvent_t key_evt = Gui_Key_ReadArbitrated();
    u8 k1 = (u8)(key_evt == GUI_KEY_LEFT);
    u8 k2 = (u8)(key_evt == GUI_KEY_MID);
    u8 k3 = (u8)(key_evt == GUI_KEY_RIGHT);

    if (!s_editInit)
    {
        if (0 == if_rtc_get(&s_editCal))
        {
            page24_clamp_calendar(&s_editCal);
            page24_refresh_all_data();
        }
        s_editInit = 1;
    }

    if (k1)
    {
        if (0 == ucItemSelect)
        {
            if (s_editCal.year >= 2099U)
                return;

            s_editCal.year++;
            page24_clamp_calendar(&s_editCal);
            page24_refresh_one_data(0);
            page24_refresh_one_data(2);
        }
        else if (1 == ucItemSelect)
        {
            if (s_editCal.month >= 12)
                return;

            s_editCal.month++;
            page24_clamp_calendar(&s_editCal);
            page24_refresh_one_data(1);
            page24_refresh_one_data(2);
        }
        else if (2 == ucItemSelect)
        {
            u8 max_day = page24_days_in_month(s_editCal.year, s_editCal.month);
            if (s_editCal.day >= max_day)
                return;

            s_editCal.day++;
            page24_refresh_one_data(2);
        }
        else if (3 == ucItemSelect)
        {
            if (s_editCal.hour >= 23)
                return;

            s_editCal.hour++;
            page24_refresh_one_data(3);
        }
        else if (4 == ucItemSelect)
        {
            if (s_editCal.minute >= 59)
                return;

            s_editCal.minute++;
            page24_refresh_one_data(4);
        }
        else if (5 == ucItemSelect)
        {
            if (s_editCal.second >= 59)
                return;

            s_editCal.second++;
            page24_refresh_one_data(5);
        }
    }

    if (k3)
    {
        if (0 == ucItemSelect)
        {
            if (s_editCal.year <= 2000U)
                return;

            s_editCal.year--;
            page24_clamp_calendar(&s_editCal);
            page24_refresh_one_data(0);
            page24_refresh_one_data(2);
        }
        else if (1 == ucItemSelect)
        {
            if (s_editCal.month <= 1)
                return;

            s_editCal.month--;
            page24_clamp_calendar(&s_editCal);
            page24_refresh_one_data(1);
            page24_refresh_one_data(2);
        }
        else if (2 == ucItemSelect)
        {
            if (s_editCal.day <= 1)
                return;

            s_editCal.day--;
            page24_refresh_one_data(2);
        }
        else if (3 == ucItemSelect)
        {
            if (s_editCal.hour == 0)
                return;

            s_editCal.hour--;
            page24_refresh_one_data(3);
        }
        else if (4 == ucItemSelect)
        {
            if (s_editCal.minute == 0)
                return;

            s_editCal.minute--;
            page24_refresh_one_data(4);
        }
        else if (5 == ucItemSelect)
        {
            if (s_editCal.second == 0)
                return;

            s_editCal.second--;
            page24_refresh_one_data(5);
        }
    }

    if (k2)
    {
        tjc_set_bco((PAGE24_DATA_YEAR + ucItemSelect), TJC_COLOR_BLACK);

        if (ucItemSelect >= 5)
        {
            page24_clamp_calendar(&s_editCal);

            s_editCal.week = page24_calc_week_monday1(s_editCal.year, s_editCal.month, s_editCal.day);

            /* 功能说明 */
            DS1302_SetDate((u8)(s_editCal.year % 100U),
                           s_editCal.month,
                           s_editCal.day,
                           s_editCal.week);
            DS1302_SetTime(s_editCal.hour, s_editCal.minute, s_editCal.second);

            /* 功能说明 */
            SystemSetting_SetTime(s_editCal.year,
                                  s_editCal.month,
                                  s_editCal.day,
                                  s_editCal.hour,
                                  s_editCal.minute,
                                  s_editCal.second);

            s_editInit = 0;
            gui_set_page(5);
            gui_page5_config();
            return;
        }

        ucItemSelect++;
        tjc_set_bco((PAGE24_DATA_YEAR + ucItemSelect), TJC_COLOR_RED);
    }
}

void gui_page24_config(void)
{
    u8 i;

    if (0 == if_rtc_get(&s_editCal))
    {
        page24_clamp_calendar(&s_editCal);
    }
    else
    {
        memset(&s_editCal, 0, sizeof(s_editCal));
        s_editCal.month = 1;
        s_editCal.day = 1;
        page24_clamp_calendar(&s_editCal);
    }

    s_editInit = 1;
    ucItemSelect = 0;

    for (i = 0; i < 6; i++)
    {
        tjc_set_bco((PAGE24_DATA_YEAR + i), TJC_COLOR_BLACK);
    }
    tjc_set_bco(PAGE24_DATA_YEAR, TJC_COLOR_RED);

    tjc_txt_set_text_with_id(PAGE24_TXT_TIME, "%02d:%02d", s_editCal.hour, s_editCal.minute);
    tjc_txt_set_text_with_id(PAGE24_TXT_TIMESET, szTimeSet[g_struParam.ucLanguage]);

    page24_refresh_all_data();

    tjc_txt_set_text_with_id(PAGE24_TXT_YEAR, szYear[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE24_TXT_MONTH, szMonth[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE24_TXT_DAY, szDay[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE24_TXT_HOUR, szHour[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE24_TXT_MINUTE, szMinute[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE24_TXT_SECOND, szSecond[g_struParam.ucLanguage]);

    tjc_txt_set_text_with_id(PAGE24_BTN_PERVIOUS, szPrevious[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE24_BTN_NEXT, szNext[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE24_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
}
