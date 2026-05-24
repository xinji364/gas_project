#include "gui_includes.h"
#include "flash_manager.h"
#include "ui_string.h"

#define RESTORE_FACTORY_DEBUG 0

static const char *szRestore[] = {
    "是否恢复出厂？",
    "Restore factory settings?",
};

static const char *szYes[] = {
    "是",
    "Yes",
};

static const char *szNo[] = {
    "否",
    "No",
};

enum
{
    PAGE23_TXT_WARN = 1,
    PAGE23_IMG_POWER,
    PAGE23_TXT_QUESTION,
    PAGE23_BTN_YES,
    PAGE23_BTN_NO,
    PAGE23_TXT_TIME,
};

/**  @fn void gui_page23_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page23_run(void)
{
    GuiKeyEvent_t key_evt = Gui_Key_ReadArbitrated();

    if (key_evt == GUI_KEY_LEFT) // 功能说明
    {
        int restore_ret = 0;
        uint8_t restore_ch_count = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
#if RESTORE_FACTORY_DEBUG
        PrintfToUart(M0P_UART2, "[RestoreBtn] pressed\r\n");
        PrintfToUart(M0P_UART2, "[RestoreBtn] confirm ok\r\n");
        PrintfToUart(M0P_UART2, "[RestoreBtn] enter restore factory\r\n");
#endif
        // SystemSetting_DefaultInit(&g_sys);
        // SystemSetting_Save(&g_sys);
        // GuiPassword_SyncFromSystemSetting();

        uint8_t ch;
#if RESTORE_FACTORY_DEBUG
        PrintfToUart(M0P_UART2, "[RestoreStart] all channels count=%u\r\n", (unsigned)restore_ch_count);
#endif
        for (ch = 0; ch < restore_ch_count; ch++)
        {
            int one_ret = GasSensor_RestoreFactory(ch);
            if (one_ret != 0)
            {
                restore_ret = one_ret;
            }
        }
#if RESTORE_FACTORY_DEBUG
        PrintfToUart(M0P_UART2, "[RestoreEnd] ret=%d\r\n", restore_ret);
#endif
        (void)SystemSetting_ResetPasswordsToDefault();
        GuiPassword_SyncFromSystemSetting();
        gas_sensor_sync_all_to_ui();

        // switch (g_sys.backlight_mode)
        // {
        //     case BACKLIGHT_ALWAYS_ON:
        //         g_struParam.backLightTime = 0;
        //         break;
        //     case BACKLIGHT_10_SEC:
        //         g_struParam.backLightTime = 10;
        //         break;
        //     case BACKLIGHT_30_SEC:
        //         g_struParam.backLightTime = 30;
        //         break;
        //     default:
        //         g_struParam.backLightTime = 0;
        //         break;
        // }
        // if_set_light_time(g_struParam.backLightTime);

        // g_struParam.ucVoiceAlarmState = g_sys.voice_alarm_enable ? 1 : 0;
        // if (g_struParam.ucVoiceAlarmState)
        //     TestBoard_PB00_Enable();
        // else
        //     TestBoard_PB00_Disable();

        // g_struParam.ucFallAlarmState = g_sys.fall_alarm_enable ? 1 : 0;
        // g_struParam.ucLanguage = g_sys.language;

        if (g_ucFactoryResetFromPage == 6)
        {
            gui_set_page(6);
            gui_page6_config();
        }
        else
        {
            gui_set_page(5);
            gui_page5_config();
        }
        return;
    }
    if (key_evt == GUI_KEY_RIGHT) // 功能说明
    {
        if (g_ucFactoryResetFromPage == 6)
        {
            gui_set_page(6);
            gui_page6_config();
        }
        else
        {
            gui_set_page(5);
            gui_page5_config();
        }
        return;
    }
}

void gui_page23_config(void)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    PrintfToUart(M0P_UART2, "FACTORY PASSWORD: %d%d%d%d\r\n",
                 g_sys.password[PASSWORD_FACTORY][0],
                 g_sys.password[PASSWORD_FACTORY][1],
                 g_sys.password[PASSWORD_FACTORY][2],
                 g_sys.password[PASSWORD_FACTORY][3]);
    tjc_txt_set_text_with_id(PAGE23_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE23_TXT_QUESTION, szRestore[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE23_BTN_NO, szNo[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE23_BTN_YES, szYes[g_struParam.ucLanguage]);
}
