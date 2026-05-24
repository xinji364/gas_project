#include "gui_includes.h"
#include "self_test.h"

#define PAGE1_DEBUG 0

#if PAGE1_DEBUG
#define PAGE1_DBG(...) PrintfToUart(M0P_UART2, __VA_ARGS__)
#else
#define PAGE1_DBG(...)
#endif

static u8 ucPage = 0;
static u8 ucAutoTestStarted = 0;
static u8 s_last_selftest_state[5] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static u8 s_page1_lora_enabled = 1;
static u8 s_page1_auto_exit_done = 0;
static u8 s_page1_complete_hold_100ms = 0;
static u8 s_page1_lora_fault_complete = 0;

static u8 gui_page1_is_lora_selected(void)
{
    OptionalSet_t opt;

    if (Flash_Read_OptionalSet(&opt) == 0)
    {
        return (opt.lora_enable != 0u) ? 1u : 0u;
    }

    return 0u;
}

static const char *szCheck[] = {
    "自检",
    "Self-Check",
};

static const char *szLoudSpeaker[] = {
    "喇叭",
    "Speaker",
};

static const char *szShake[] = {
    "震动",
    "Vibration",
};

static const char *szBeep[] = {
    "蜂鸣器",
    "Buzzer",
};

static const char *szAlarm[] = {
    "报警灯",
    "Alarm Light",
};

static const char *szLORA[] = {
    "LORA",
    "LORA",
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
    PAGE1_TXT_WARN = 1,
    PAGE1_IMG_POWER,
    PAGE1_TXT_TOPIC,
    PAGE1_TXT_LOUDSPEAKER,
    PAGE1_TXT_SHAKE,
    PAGE1_TXT_BEEP,
    PAGE1_TXT_ALARM_LIGHT,
    PAGE1_TXT_LORA,
    PAGE1_BTN_CONFIRM,
    PAGE1_BTN_EXIT,
    PAGE1_DUAL_BTN_LOUDSPEAKER,
    PAGE1_DUAL_BTN_SHAKE,
    PAGE1_DUAL_BTN_BEEP,
    PAGE1_DUAL_BTN_ALARM_LIGHT,
    PAGE1_DUAL_BTN_LORA,
    PAGE1_TXT_TIME,
};

void gui_page1_run(void)
{
    u8 confirm_evt = 0;
    u8 exit_evt = 0;

    confirm_evt = (u8)(mid_key_read_1() || mid_key_read_2());
    exit_evt = mid_key_read_3();

    if (confirm_evt)
    {
        PAGE1_DBG("[PAGE1] confirm evt auto=%u complete=%u page=%u\r\n",
                  (unsigned)ucAutoTestStarted,
                  (unsigned)SelfTest_IsComplete(),
                  (unsigned)ucPage);

        if (ucAutoTestStarted)
        {
            SelfTest_KeyConfirm();
            return;
        }

        if (!ucAutoTestStarted && SelfTest_IsComplete())
        {
            if (0 == ucPage)
            {
                gui_set_page(2);
                gui_page2_config_cached(1);
            }
            else if (5 == ucPage || 6 == ucPage)
            {
                gui_set_page(ucPage);
                pageConfig[ucPage]();
            }
        }
        return;
    }

    if (exit_evt)
    {
        PAGE1_DBG("[PAGE1] exit evt auto=%u complete=%u page=%u\r\n",
                  (unsigned)ucAutoTestStarted,
                  (unsigned)SelfTest_IsComplete(),
                  (unsigned)ucPage);

        if (ucAutoTestStarted)
        {
            SelfTest_Stop();
            ucAutoTestStarted = 0;
        }

        if (0 == ucPage)
        {
            gui_set_page(2);
            gui_page2_config_cached(1);
        }
        else if (5 == ucPage || 6 == ucPage)
        {
            gui_set_page(ucPage);
            pageConfig[ucPage]();
        }
        return;
    }

    if (ucAutoTestStarted)
    {
        SelfTest_Task();

        if (s_last_selftest_state[0] != g_struSys.ucState[0]) { s_last_selftest_state[0] = g_struSys.ucState[0]; tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_LOUDSPEAKER, g_struSys.ucState[0]); }
        if (s_last_selftest_state[1] != g_struSys.ucState[1]) { s_last_selftest_state[1] = g_struSys.ucState[1]; tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_SHAKE, g_struSys.ucState[1]); }
        if (s_last_selftest_state[2] != g_struSys.ucState[2]) { s_last_selftest_state[2] = g_struSys.ucState[2]; tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_BEEP, g_struSys.ucState[2]); }
        if (s_last_selftest_state[3] != g_struSys.ucState[3]) { s_last_selftest_state[3] = g_struSys.ucState[3]; tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_ALARM_LIGHT, g_struSys.ucState[3]); }
        if (s_page1_lora_enabled)
        {
            if (s_last_selftest_state[4] != g_struSys.ucState[4]) { s_last_selftest_state[4] = g_struSys.ucState[4]; tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_LORA, g_struSys.ucState[4]); }
        }

        if (SelfTest_IsComplete())
        {
            ucAutoTestStarted = 0;
        }
    }

    /* 功能说明 */
    if (SelfTest_IsComplete() && !s_page1_auto_exit_done)
    {
        u8 hold_target = 10u; /* 正常完成约 1s */

        /* 功能说明 */
        if (s_page1_lora_enabled && (0u == g_struSys.ucState[4]))
        {
            s_page1_lora_fault_complete = 1u;
            g_struSys.ucState[4] = 1u; /* 当前控件为 0/1 两态，故障也先可见 */
            s_last_selftest_state[4] = g_struSys.ucState[4];
            tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_LORA, g_struSys.ucState[4]);
        }

        if (s_page1_lora_fault_complete)
        {
            hold_target = 25u; /* LoRa 故障完成后约 2.5s */
        }

        if (s_page1_complete_hold_100ms < hold_target)
        {
            s_page1_complete_hold_100ms++;
            return;
        }

        s_page1_auto_exit_done = 1;

        if (0 == ucPage)
        {
            gui_set_page(2);
            gui_page2_config_cached(1);
        }
        else if (5 == ucPage || 6 == ucPage)
        {
            gui_set_page(ucPage);
            pageConfig[ucPage]();
        }
        return;
    }
}

void gui_page1_config(u8 page)
{
    /* Sanitize caller page source to avoid invalid value (e.g. 77) breaking exit path. */
    if ((page == 5u) || (page == 6u))
        ucPage = page;
    else
        ucPage = 0u;
    ucAutoTestStarted = 0;
    s_page1_auto_exit_done = 0;
    s_page1_complete_hold_100ms = 0;
    s_page1_lora_fault_complete = 0;
    s_page1_lora_enabled = gui_page1_is_lora_selected();

    for (u8 i = 0; i < 5; i++) { s_last_selftest_state[i] = 0xFF; }

    g_struSys.ucState[0] = 0;
    g_struSys.ucState[1] = 0;
    g_struSys.ucState[2] = 0;
    g_struSys.ucState[3] = 0;
    g_struSys.ucState[4] = 0;

    CALENDAR_T struCal;
    if_rtc_get(&struCal);

    tjc_txt_set_text_with_id(PAGE1_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE1_TXT_TOPIC, szCheck[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE1_TXT_LOUDSPEAKER, szLoudSpeaker[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE1_TXT_SHAKE, szShake[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE1_TXT_BEEP, szBeep[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE1_TXT_ALARM_LIGHT, szAlarm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE1_TXT_LORA, s_page1_lora_enabled ? szLORA[g_struParam.ucLanguage] : "-");
    tjc_txt_set_text_with_id(PAGE1_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE1_BTN_EXIT, szExit[g_struParam.ucLanguage]);
    tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_LOUDSPEAKER, g_struSys.ucState[0]);
    tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_SHAKE, g_struSys.ucState[1]);
    tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_BEEP, g_struSys.ucState[2]);
    tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_ALARM_LIGHT, g_struSys.ucState[3]);
    tjc_dual_state_btn_set_val(PAGE1_DUAL_BTN_LORA, s_page1_lora_enabled ? g_struSys.ucState[4] : 1);

    s_last_selftest_state[0] = g_struSys.ucState[0];
    s_last_selftest_state[1] = g_struSys.ucState[1];
    s_last_selftest_state[2] = g_struSys.ucState[2];
    s_last_selftest_state[3] = g_struSys.ucState[3];
    s_last_selftest_state[4] = s_page1_lora_enabled ? g_struSys.ucState[4] : 1;

    /* 功能说明 */
    (void)mid_key_read_1();
    (void)mid_key_read_2();
    (void)mid_key_read_3();

    PAGE1_DBG("[PAGE1] config page=%u lora=%u\r\n",
              (unsigned)ucPage,
              (unsigned)s_page1_lora_enabled);

    SelfTest_Start();
    ucAutoTestStarted = 1;
    PAGE1_DBG("[PAGE1] selftest started\r\n");
}


