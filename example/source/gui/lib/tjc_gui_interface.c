#include "tjc_gui_txt.h"
#include "tjc_gui_pic.h"
#include "interface.h"
#include "Flash_Manager.h"

extern volatile u8 g_ucPageNum;

volatile u16 uiCurrentCount; // 功能说明
volatile u32 g_sysFlag = 0; // 功能说明
volatile float fPower = 4.0; // 功能说明
volatile u8 channel_warn[5] = {0, 0, 0, 0, 0}; // 功能说明

u8 ucDay[12] = {31, 30, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
u8 ucPswd[4][4] = {
    {1, 0, 0, 0}, // 功能说明
    {1, 1, 0, 0}, // 功能说明
    {1, 1, 1, 1}, // 功能说明
    {1, 2, 1, 1}, // 功能说明
};

void GuiPassword_SyncFromSystemSetting(void)
{
    if (g_sys.password_valid[PASSWORD_NORMAL_MENU])
        memcpy(ucPswd[0], g_sys.password[PASSWORD_NORMAL_MENU], 4);
    else
        memset(ucPswd[0], 0, 4);

    if (g_sys.password_valid[PASSWORD_ADV_MENU])
        memcpy(ucPswd[1], g_sys.password[PASSWORD_ADV_MENU], 4);
    else
        memset(ucPswd[1], 0, 4);

    if (g_sys.password_valid[PASSWORD_FACTORY])
        memcpy(ucPswd[2], g_sys.password[PASSWORD_FACTORY], 4);
    else
        memset(ucPswd[2], 0, 4);

    if (g_sys.password_valid[PASSWORD_WORK_MODE])
        memcpy(ucPswd[3], g_sys.password[PASSWORD_WORK_MODE], 4);
    else
        memset(ucPswd[3], 0, 4);
}

u8 powerState = 0;

static u8 gui_top_time_get_txt_id(u8 page)
{
    static const u8 s_timeIdByPage[30] = {
        6,  16, 40, 6,  21, 30, 30, 11, 11, 7,
        5,  16, 7,  6,  9,  6,  9,  9,  6,  8,
        10, 7,  7,  6,  13, 9,  4,  8,  0,  10,
    };

    if (page >= (u8)(sizeof(s_timeIdByPage) / sizeof(s_timeIdByPage[0])))
        return 0;

    return s_timeIdByPage[page];
}

/**  @fn void gui_top_refresh(void)
 * 功能说明
 *  @param none
 *  @return none
 * 功能说明
 */
//void gui_top_refresh(void)
//{
//    static u16 s_rtc_tick_100ms = 0;
//    static u8 s_last_dim = 1;
//    static u8 s_last_page = 0xFF;
//    static u8 s_last_hour = 0xFF;
//    static u8 s_last_minute = 0xFF;

//    u8 page = g_ucPageNum;
//    u8 force_time_update = 0;

//     if (WakeTraceWindowActive())
//     {
//     }

//    if (0 == g_struSys.dim)
//    {
//        s_last_dim = 0;
//        s_last_page = page;
//         if (WakeTraceWindowActive())
//         {
//         }
//        return;
//    }

//    if (0 == s_last_dim)
//    {
//        force_time_update = 1;
//    }
//    s_last_dim = 1;

//    if (page != s_last_page)
//    {
//        s_last_page = page;
//        force_time_update = 1;
//    }

//    s_rtc_tick_100ms++;

//    if (force_time_update || s_rtc_tick_100ms >= 10)
//    {
//        CALENDAR_T struCal;
//        u8 time_id = gui_top_time_get_txt_id(page);

//        s_rtc_tick_100ms = 0;

//        if (time_id)
//        {
//            if (0 == if_rtc_get(&struCal))
//            {
//                if (force_time_update || struCal.hour != s_last_hour || struCal.minute != s_last_minute)
//                {
//                    s_last_hour = struCal.hour;
//                    s_last_minute = struCal.minute;
//                     if (WakeTraceWindowActive())
//                     {
//                     }

//                    tjc_txt_set_text_with_id(time_id, "%02d:%02d", struCal.hour, struCal.minute);
//                     if (WakeTraceWindowActive())
//                     {
//                     }
//                }
//            }
//        }
//    }

//    powerState = if_get_power_state();
//    tjc_pic_set_id(ICON_POWER, (20 + powerState));
//    switch (if_get_warn_state())
//    {
//    case 0:
//        tjc_txt_set_bco(ICON_WARN, TJC_COLOR_GREEN);
//        break;
//    case 1:
//        tjc_txt_set_bco(ICON_WARN, TJC_COLOR_ORANGE);
//        break;
//    case 2:
//        tjc_txt_set_bco(ICON_WARN, TJC_COLOR_RED);
//        break;
//    }
//}
//        break;
//    case 1:
//        tjc_txt_set_bco(ICON_WARN, TJC_COLOR_ORANGE);
//        break;
//    case 2:
//        tjc_txt_set_bco(ICON_WARN, TJC_COLOR_RED);
//        break;
//    }
//}

extern volatile uint32_t g_tick_10ms;
extern uint8_t WakeTraceWindowActive(void);

static u8 s_gui_top_force_refresh = 0;

void gui_top_refresh_force_next(void)
{
    s_gui_top_force_refresh = 1;
}

void gui_top_refresh(void)
{
    static u16 s_rtc_tick_100ms = 0;
    static u8  s_last_dim = 1;
    static u8  s_last_page = 0xFF;
    static u8  s_last_hour = 0xFF;
    static u8  s_last_minute = 0xFF;

    /* ===============================
     * 功能说明
     * =============================== */
    static u8  s_power_stable = 5; // 功能说明
    static u8  s_power_candidate = 5; // 功能说明
    static u8  s_candidate_cnt = 0; // 功能说明
    static uint32_t s_last_sample_tick_10ms = 0; // 功能说明

    static uint32_t s_low_hold_tick_10ms = 0; // 功能说明

    static u8 s_last_power_icon = 0xFF;
    static u16 s_last_warn_color = 0xFFFF;

    u8 page = g_ucPageNum;
    u8 force_time_update = 0;

    if (WakeTraceWindowActive())
    {
    }

    /* 功能说明 */
    if (0 == g_struSys.dim)
    {
        s_last_dim = 0;
        s_last_page = page;
        s_last_power_icon = 0xFF;
        s_last_warn_color = 0xFFFF;
        if (WakeTraceWindowActive())
        {
        }
        return;
    }

    /* 功能说明 */
    if (s_gui_top_force_refresh)
    {
        s_gui_top_force_refresh = 0;
        force_time_update = 1;
        s_last_dim = 0;
        s_last_hour = 0xFF;
        s_last_minute = 0xFF;
        s_candidate_cnt = 0;
        s_low_hold_tick_10ms = 0;
        s_last_power_icon = 0xFF;
        s_last_warn_color = 0xFFFF;
    }
    /* 功能说明 */
    if (0 == s_last_dim)
    {
        force_time_update = 1;
        /* ?????????????????????????????????????????*/
        s_candidate_cnt = 0;
        s_low_hold_tick_10ms = 0;
        s_last_power_icon = 0xFF;
        s_last_warn_color = 0xFFFF;
    }
    s_last_dim = 1;

    /* 功能说明 */
    if (page != s_last_page)
    {
        s_last_page = page;
        force_time_update = 1;
        s_candidate_cnt = 0;
        s_low_hold_tick_10ms = 0;
        s_last_power_icon = 0xFF;
        s_last_warn_color = 0xFFFF;
    }

    /* 功能说明 */
    s_rtc_tick_100ms++;

    if (force_time_update || s_rtc_tick_100ms >= 10)
    {
        CALENDAR_T struCal;
        u8 time_id = gui_top_time_get_txt_id(page);

        s_rtc_tick_100ms = 0;

        if (time_id)
        {
            if (0 == if_rtc_get(&struCal))
            {
                if (force_time_update || struCal.hour != s_last_hour || struCal.minute != s_last_minute)
                {
                    s_last_hour = struCal.hour;
                    s_last_minute = struCal.minute;
                    if (WakeTraceWindowActive())
                    {
                    }
                    tjc_txt_set_text_with_id(time_id, "%02d:%02d", struCal.hour, struCal.minute);
                    if (WakeTraceWindowActive())
                    {
                    }
                }
            }
        }
    }

    /* ===============================
     * 功能说明
     * =============================== */
    if ((uint32_t)(g_tick_10ms - s_last_sample_tick_10ms) >= 50)   // 50*10ms = 500ms
    {
        s_last_sample_tick_10ms = g_tick_10ms;

        /* 功能说明 */
        u8 now = if_get_power_state();

        /* 功能说明 */
        if (now == s_power_candidate)
        {
            if (s_candidate_cnt < 3) s_candidate_cnt++;
        }
        else
        {
            s_power_candidate = now;
            s_candidate_cnt = 1;
        }

        /* 功能说明 */
        if (s_candidate_cnt >= 2)
        {
            /* ===============================
             * 功能说明
             * =============================== */
            if (s_power_candidate <= 1)
            {
                if (s_low_hold_tick_10ms == 0)
                    s_low_hold_tick_10ms = g_tick_10ms;

                /* 功能说明 */
                if ((uint32_t)(g_tick_10ms - s_low_hold_tick_10ms) >= 100)
                {
                    s_power_stable = s_power_candidate;
                }
                /* 功能说明 */
            }
            else
            {
                /* 功能说明 */
                s_low_hold_tick_10ms = 0;
                s_power_stable = s_power_candidate;
            }
        }
    }

    if (page != 28)
    {
        /* 功能说明 */
        powerState = s_power_stable;
        {
            u8 icon_id;
            switch (powerState)
            {
            case 1: icon_id = 21; break;
            case 2: icon_id = 22; break;
            case 3: icon_id = 23; break;
            case 4: icon_id = 24; break;
            case 5: icon_id = 25; break;
            default: icon_id = 21; break;
            }
            if (s_last_power_icon != icon_id)
            {
                s_last_power_icon = icon_id;
                if (WakeTraceWindowActive())
                {
                }
                tjc_pic_set_id(ICON_POWER, icon_id);
                if (WakeTraceWindowActive())
                {
                }
            }
        }

        /* 功能说明 */
        {
            u16 warn_color;

            switch (if_get_warn_state())
            {
            case 0: warn_color = TJC_COLOR_GREEN;  break;
            case 1: warn_color = TJC_COLOR_ORANGE; break;
            default: warn_color = TJC_COLOR_RED;   break;
            }

            if (s_last_warn_color != warn_color)
            {
                s_last_warn_color = warn_color;
                if (WakeTraceWindowActive())
                {
                }
                tjc_txt_set_bco(ICON_WARN, warn_color);
                if (WakeTraceWindowActive())
                {
                }
            }
        }
    }
    if (WakeTraceWindowActive())
    {
    }
}

