#include "gui_includes.h"
#include "flash_manager.h"
#include "ui_string.h"
#include <stdio.h>
static const char *szLogCount[] = {
    "记录总数",
    "Log Num",
};

static const char *szCurrentCount[] = {
    "当前计数",
    "Current Count",
};

static const char *szClear[] = {
    "清除",
    "Clear",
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
    PAGE8_TXT_WARN = 1,
    PAGE8_IMG_POWER,
    PAGE8_TXT_LOGCOUNT,
    PAGE8_TXT_CURRENTCOUNT,
    PAGE8_DATA_LOGCOUNT,
    PAGE8_DATA_CURRENTCOUNT,
    PAGE8_BTN_CLEAR,
    PAGE8_BTN_CONFIRM,
    PAGE8_BTN_EXIT,
    PAGE8_TXT_ALARMINFO,
    PAGE8_TXT_TIME,
};

static const char *szAlarmTypeLow[] = {
    "低报",
    "Low",
};

static const char *szAlarmTypeHigh[] = {
    "高报",
    "High",
};

static const char *szAlarmTypeTwa[] = {
    "TWA",
    "TWA",
};

static const char *szAlarmTypeStel[] = {
    "STEL",
    "STEL",
};

static const char *szReadFail[] = {
    "读取失败",
    "Read Fail",
};

static const char *szAlarmTypeSensorFault[] = {
    "传感器故障",
    "Sensor fault",
};

static const char *gui_page8_alarm_type_str(uint8_t type)
{
    switch (type)
    {
    case ALARM_TYPE_LOW:
        return szAlarmTypeLow[g_struParam.ucLanguage];
    case ALARM_TYPE_HIGH:
        return szAlarmTypeHigh[g_struParam.ucLanguage];
    case ALARM_TYPE_TWA:
        return READ_BIT(g_sysFlag, SYS_TWA) ? szAlarmTypeTwa[g_struParam.ucLanguage] : "-";
    case ALARM_TYPE_STEL:
        return READ_BIT(g_sysFlag, SYS_STEL) ? szAlarmTypeStel[g_struParam.ucLanguage] : "-";
    case ALARM_TYPE_OR:
        return "OL";
    case ALARM_TYPE_SENSOR_FAULT:
        return szAlarmTypeSensorFault[g_struParam.ucLanguage];
    default:
        return "---";
    }
}

static uint8_t gui_page8_decimal_places(uint8_t ch)
{
    uint8_t dp = 0;

    if (ch < 5)
        dp = g_struParam.struChannel[ch].dotState;

    if (dp > 6)
        dp = 2;

    return dp;
}

static void gui_page8_refresh_logcount(void)
{
    uint32_t count = Alarm_GetCount();

    if (count > 0xFFFFu)
        count = 0xFFFFu;

    g_struParam.uiLogCount = (u16)count;
    tjc_int_set_value(PAGE8_DATA_LOGCOUNT, g_struParam.uiLogCount);

    if (g_struParam.uiLogCount == 0)
    {
        g_struSys.uiCurrentLog = 0;
        tjc_int_set_value(PAGE8_DATA_CURRENTCOUNT, 0);
        tjc_txt_set_text_with_id(PAGE8_TXT_ALARMINFO, "---");
        return;
    }

    if (g_struSys.uiCurrentLog < 1)
        g_struSys.uiCurrentLog = 1;

    if (g_struSys.uiCurrentLog > g_struParam.uiLogCount)
        g_struSys.uiCurrentLog = g_struParam.uiLogCount;

    tjc_int_set_value(PAGE8_DATA_CURRENTCOUNT, g_struSys.uiCurrentLog);
}

static void gui_page8_show_current_log(void)
{
    if (g_struParam.uiLogCount == 0 || g_struSys.uiCurrentLog == 0)
    {
        tjc_txt_set_text_with_id(PAGE8_TXT_ALARMINFO, "---");
        return;
    }

    AlarmRecord rec;
    uint32_t order = (uint32_t)(g_struSys.uiCurrentLog - 1);

    if (Alarm_ReadByOrder(order, &rec) != 0)
    {
        tjc_txt_set_text_with_id(PAGE8_TXT_ALARMINFO, szReadFail[g_struParam.ucLanguage]);
        return;
    }

    uint8_t ch = rec.sensor_id;
    const char *unit = "";
    char channel_name[32];
    uint8_t dp = gui_page8_decimal_places(ch);

    UI_GetAlarmRecordChannelNameText(ch, NULL, channel_name, sizeof(channel_name));

    if (ch < (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0])))
    {
        if (g_struParam.struChannel[ch].unitIndex < (sizeof(gc_szUnit) / sizeof(gc_szUnit[0])))
            unit = gc_szUnit[g_struParam.struChannel[ch].unitIndex];
    }

    char line[128];

    if (rec.alarm_type == ALARM_TYPE_SENSOR_FAULT)
    {
        (void)snprintf(line, sizeof(line),
                       "%04u-%02u-%02u %02u:%02u:%02u\r\n%s %s",
                       rec.year, rec.month, rec.day,
                       rec.hour, rec.minute, rec.second,
                       channel_name,
                       gui_page8_alarm_type_str(rec.alarm_type));
    }
    else
    {
        (void)snprintf(line, sizeof(line),
                       "%04u-%02u-%02u %02u:%02u:%02u\r\n%s %s\r\n%.*f %s",
                       rec.year, rec.month, rec.day,
                       rec.hour, rec.minute, rec.second,
                       channel_name,
                       gui_page8_alarm_type_str(rec.alarm_type),
                       dp,
                       rec.value,
                       unit ? unit : "");
    }

    tjc_txt_set_text_with_id(PAGE8_TXT_ALARMINFO, "%s", line);
}

/**  @fn void gui_page8_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page8_run(void)
{
    gui_page8_refresh_logcount();

    if (mid_key_read_1())
    {
        if (g_struParam.uiLogCount == 0)
            return;

        gui_set_page(9);
        gui_page9_config();
        return;
    }

    if (mid_key_read_2())
    {
        return;
    }

    if (mid_key_read_3())
    {
        gui_set_page(6);
        gui_page6_config();
        return;
    }
}

void gui_page8_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);

    tjc_txt_set_text_with_id(PAGE8_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE8_TXT_LOGCOUNT, szLogCount[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE8_TXT_CURRENTCOUNT, szCurrentCount[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE8_BTN_CLEAR, szClear[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE8_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE8_BTN_EXIT, szExit[g_struParam.ucLanguage]);

    gui_page8_refresh_logcount();
    gui_page8_show_current_log();
}

