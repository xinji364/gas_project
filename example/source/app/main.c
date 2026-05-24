#include "bsp_includes.h"
#include "interface.h"
#include "gui_pages.h"
#include "gui_includes.h"
#include "misc_includes.h"
#include "alarm_manager.h"
#include "ui_string.h"
#include "reset.h"

/* ============================================================
 * 功能说明
 * ============================================================ */
/* 功能说明 */
char logMessages[10][128];
uint8_t logNum = 0;


/* ============================================================
 * 功能说明
 * ============================================================ */


/* 功能说明 */
uint32_t g_power_on_long_ms  = 1500; // 功能说明
uint32_t g_power_off_long_ms = 2500; // 功能说明

#define MAIN_TICK_MS         100 // 功能说明

/* ============================================================
 * 功能说明
 * ============================================================ */
static uint16_t g_idleTicks_100ms = 0; // 功能说明
static uint16_t g_pwrLongCnt = 0; // 功能说明
static uint8_t  g_pwrLongHandled = 0; // 功能说明
static uint8_t  g_poweroff_key2_locked = 0; // 功能说明
volatile uint8_t  adc_ready_latched = 0; // 功能说明
volatile uint8_t g_battery_level_need_reset = 1;
volatile uint8_t g_low_power_debounced = 0;  // 低电报警防抖结果（连续1级≥30秒置1）
static uint8_t  g_shutdown_pending = 0; // 功能说明
static uint16_t g_shutdown_delay_100ms = 0; // 功能说明
static uint8_t  g_screenoff_5v_cut = 0;       // SCREEN_OFF?????????5V
static uint8_t  g_wake_trace_pending = 0;     // wake trace once
static uint8_t  g_wake_trace_win_100ms = 0;   // wake trace window in 100ms ticks
static uint8_t  g_wake_trace_round_100ms = 0; // wake trace current 100ms round
static uint8_t  g_wake_trace_loop_top_once = 0; // print WK84 once after WK28
static uint8_t  g_wake_trace_bf_100if_once = 0;  // print WK85 once after WK84
static uint8_t  g_wake_trace_100if_hit_once = 0; // print WK86 once after WK84
static uint8_t  g_wake_trace_100if_miss_once = 0; // print WK87 once after WK84
static uint8_t  g_wake_trace_tail_feed_pending = 0; // print WK92 once after 100ms tail feed
static uint8_t  g_screenoff_feed_log_div = 0;
static uint8_t  g_screenoff_warn_pending = 0;
static uint8_t  g_wake_trace_first_page4_once = 0;
static uint8_t  g_wake_trace_wd3_top_once = 0;
static uint8_t  g_lora_selected_runtime = 1;
static uint8_t  g_screen_sleep_by_tjc = 0;
static volatile uint8_t s_wake_in_progress = 0u;
static uint8_t g_gui_wake_guard_100ms = 0u;
static uint8_t  g_lora_fault_confirm_cnt = 0; /* LoRa故障连续确认计数（1s节拍） */

static uint8_t  g_screenoff_lora_rx_popup_pending = 0u;
static AlarmMsg_t g_screenoff_lora_rx_popup;
static uint8_t  g_screenoff_lora_fault_popup_pending = 0u;
static uint8_t  s_screenoff_lora_fault_last = 0u;
static uint8_t  g_fall_popup_last = 0u;
static uint8_t  g_fall_popup_pending = 0u;
static uint8_t  g_screenoff_charge_ongoing = 0; /* 息屏前已在充电，不因持续充电唤醒 */

#ifndef BATTERY_DISCHARGE_LOG_ENABLE
#define BATTERY_DISCHARGE_LOG_ENABLE 1
#endif

#if BATTERY_DISCHARGE_LOG_ENABLE
static uint32_t s_batlog_seconds = 0;
static uint8_t  s_batlog_empty_cnt = 0;
static uint8_t  s_batlog_low_debounce = 0;
static uint8_t  s_batlog_last_raw = 0xFF;
static uint8_t  s_batlog_last_alarm = 0xFF;
static uint8_t  s_batlog_div5 = 0;
#endif

#ifndef PAGE28_REQ_TRACE_DEBUG
#define PAGE28_REQ_TRACE_DEBUG 0
#endif
#ifndef POWER_DEBUG
#define POWER_DEBUG          0
#endif
#ifndef CLK_DEBUG
#define CLK_DEBUG            0
#endif
#ifndef SENSOR_LIFE_DEBUG
#define SENSOR_LIFE_DEBUG    0
#endif
#ifndef BOOT_TRACE_DEBUG
#define BOOT_TRACE_DEBUG     0
#endif

#ifndef BOOT_LOG_ENABLE
#define BOOT_LOG_ENABLE 0
#endif

#if BOOT_LOG_ENABLE
#define BOOT_LOG(_fmt, ...)  PrintfToUart(M0P_UART2, "[BOOT] " _fmt "\r\n", ##__VA_ARGS__)
#else
#define BOOT_LOG(_fmt, ...)  do { (void)0; } while (0)
#endif
#define BOOT_TO_LOG(_fmt, ...) PrintfToUart(M0P_UART2, "[BOOT][TIMEOUT] " _fmt "\r\n", ##__VA_ARGS__)

#define WAKE_SCREEN_STABLE_DELAY_MS 1000u
#define TJC_USE_SLEEP_INSTEAD_OF_5V_CUT 1u
#define TJC_USE_DEEP_SLEEP_LOWPOWER 0u
#define TJC_DEEP_SLEEP_WAKE_DELAY_MS 300u
#define TJC_SLEEP_DIM_NORMAL 30u
#define TJC_SLEEP_DIM_ALARM 30u
#define TJC_SLEEP_DEBUG 0
#define WAKE_PATCH_DEBUG 0
#define SCREENOFF_WAKE_DEBUG 0   /* 息屏唤醒原因日志：1=开启, 0=关闭 */


/* ============================================================
 * 功能说明
 * ============================================================ */
#define FLASH_U8_EMPTY        0xFF
#define POWER_ON_DEF_S        3U // 功能说明
#define POWER_OFF_DEF_S       2U // 功能说明
#define POWER_MIN_MS          500U
#define POWER_MAX_MS          60000U // 功能说明


/* ============================================================
 * 功能说明
 * ============================================================ */
volatile uint32_t g_tick_10ms = 0;
volatile uint8_t g_flag_10ms  = 0;
volatile uint8_t g_flag_100ms = 0;
volatile uint8_t g_flag_1s    = 0;
/* ============================================================
 * 功能说明
 * ============================================================ */
typedef enum
{
    SYS_STATE_ON = 0, // 功能说明
    SYS_STATE_SCREEN_OFF, // 功能说明
    SYS_STATE_POWER_OFF // 功能说明
} sys_state_t;

static sys_state_t g_sysState = SYS_STATE_ON;

/* ============================================================
 * 功能说明
 * ============================================================ */
volatile uint8_t req_screen_on  = 0; // 功能说明
volatile uint8_t req_screen_off = 0; // 功能说明

static uint8_t wakeup_blocked = 0; // 功能说明
volatile uint8_t g_sensor_expired = 0; // 功能说明
volatile uint8_t g_sensor_expired_mask = 0; // 功能说明
volatile uint8_t g_sensor_life_prompt_shown = 0;
volatile uint8_t g_sensor_fault_mask = 0; // 功能说明
volatile uint8_t g_sensor_fault_detection_disabled = 1; // 功能说明
/* 每次”开机周期”内只允许弹一次传感器故障弹窗；下次重新开机再清零。 */
static uint8_t g_sensor_fault_popup_shown_this_boot = 0;
static uint8_t g_lora_fault_last = 0;

volatile uint8_t g_charge_prompt_active = 0;
volatile uint8_t g_charge_full = 0;
static uint8_t g_boot_from_poweroff_charging = 0;
static uint8_t g_charge_disconnect_popup_pending = 0;
static uint8_t g_charge_popup_15s_active = 0;
static uint16_t g_charge_popup_15s_tick_100ms = 0;
static volatile uint8_t s_charge_unplug_warn_guard_100ms = 0u;
static charge_state_t g_screenoff_charge_state = CHARGE_STATE_UNKNOWN;

#define CHARGE_POPUP_SCREEN_ON_TIME_MS 15000u
#define CHARGE_POPUP_SCREEN_ON_TICK_100MS ((uint16_t)(CHARGE_POPUP_SCREEN_ON_TIME_MS / 100u))
#define CHARGE_POPUP_DEBUG 0
#define CHARGE_YELLOW_DEBUG 0

/* Debug: trace full-charge shutdown path */
#define SHUTDOWN_TRACE_DEBUG 0
#define CHARGE_YELLOW_UART  M0P_UART2

#define CH_EXPIRED(mask, ch)   ((mask) & (1U << (ch)))   // ch:0~4
#define CHN_EXPIRED(mask, chn) ((mask) & (1U << ((chn)-1))) // chn:1~5

/* ============================================================
 * ??????
 * ============================================================ */
static uint8_t IsUserActive(void);
static void IdleTimeout_ResetBase(void);
static void Sys_BacklightTimeout_Handle(void);
static void PowerKey_LongPress_Handle(void);
static void ChargePrompt_Task(charge_state_t st);
static void Battery_Empty_Check(void);
static uint8_t IsBacklightPowerCutMode(void);
static uint8_t IsLoraSelectedRuntime(void);
static uint8_t IsLoraWakeAlarmType(uint8_t alarm_type);
static uint8_t if_has_channel_warn_except_lora_mirror(void);
static void Restore5VAfterScreenPowerCut(void);
static void Screen_EnterTjcSleep(void);
static void ChargePopup15s_Start(void);
static void ChargePopup15s_Stop(void);
static void ChargePopup15s_Tick100ms(void);
static void ChargeUnplugWarnGuard_Start(uint8_t ticks);
static uint8_t ChargeUnplugWarnGuard_IsActive(void);
static void ChargeUnplugWarnGuard_Tick100ms(void);
charge_state_t chg;//???????

static uint8_t GuiPage_IsValid(uint8_t page)
{
    return (page <= 30u) ? 1u : 0u;
}

uint8_t Gui_IsWakeGuardActive(void)
{
    return (g_gui_wake_guard_100ms > 0u) ? 1u : 0u;
}

static void IdleTimeout_ResetBase(void)
{
    g_idleTicks_100ms = 0;}

static uint8_t IsBacklightPowerCutMode(void)
{
    return (g_sys.backlight_mode == BACKLIGHT_25_SEC_POWER_OFF) ? 1u : 0u;
}

static uint8_t IsLoraSelectedRuntime(void)
{
    return Lora_GetSelectedRuntime();
}

static uint8_t IsLoraWakeAlarmType(uint8_t alarm_type)
{
    return (uint8_t)((alarm_type == 1u) ||
                     (alarm_type == 2u) ||
                     (alarm_type == 3u));
}

static uint8_t if_has_channel_warn_except_lora_mirror(void)
{
    return if_has_channel_warn();
}

static void ChargePopup15s_Start(void)
{
    g_charge_popup_15s_active = 1u;
    g_charge_popup_15s_tick_100ms = 0u;
#if CHARGE_POPUP_DEBUG
    PrintfToUart(M0P_UART2, "[ChargePopup] 15s timer start\r\n");
#endif
}

static void ChargePopup15s_Stop(void)
{
    g_charge_popup_15s_active = 0u;
    g_charge_popup_15s_tick_100ms = 0u;
#if CHARGE_POPUP_DEBUG
    PrintfToUart(M0P_UART2, "[ChargePopup] 15s timer stop\r\n");
#endif
}

static void ChargePopup15s_Tick100ms(void)
{
    static uint8_t s_poweroff_charge_feed_div = 0;

    if ((g_sysState == SYS_STATE_POWER_OFF) && g_charge_prompt_active)
    {
        Wdt_Feed();
#if CHARGE_POPUP_DEBUG
        if (++s_poweroff_charge_feed_div >= 50u) /* 约5秒打印一次，避免刷屏 */
        {
            s_poweroff_charge_feed_div = 0u;
            PrintfToUart(M0P_UART2, "[ChargePopup] feed wdt while poweroff charge active\r\n");
        }
#endif
        return;
    }

    /* 需求：充电状态下不做15秒自动息屏 */
    if (g_charge_prompt_active)
    {
        g_charge_popup_15s_tick_100ms = 0u;
        return;
    }

    s_poweroff_charge_feed_div = 0u;

    if (!g_charge_popup_15s_active)
        return;

    if (g_sysState != SYS_STATE_ON)
        return;

    if (g_charge_popup_15s_tick_100ms < CHARGE_POPUP_SCREEN_ON_TICK_100MS)
    {
        g_charge_popup_15s_tick_100ms++;
    }

    if (g_charge_popup_15s_tick_100ms >= CHARGE_POPUP_SCREEN_ON_TICK_100MS)
    {
#if CHARGE_POPUP_DEBUG
        PrintfToUart(M0P_UART2, "[ChargePopup] screen off after 15s\r\n");
#endif
        Screen_EnterTjcSleep();
    }
}

static void ChargeUnplugWarnGuard_Start(uint8_t ticks)
{
    s_charge_unplug_warn_guard_100ms = ticks;
}

static uint8_t ChargeUnplugWarnGuard_IsActive(void)
{
    return (s_charge_unplug_warn_guard_100ms > 0u) ? 1u : 0u;
}

static void ChargeUnplugWarnGuard_Tick100ms(void)
{
    if (s_charge_unplug_warn_guard_100ms > 0u)
    {
        s_charge_unplug_warn_guard_100ms--;
    }
}

static void Screen_EnterTjcSleep(void)
{
    Wdt_Feed();
    tjc_gui_set_dim(0);
    g_struSys.dim = 0;
    Wdt_Feed();
#if TJC_USE_DEEP_SLEEP_LOWPOWER
    tjc_printf("lowpower=1\xff\xff\xff");
    delay1ms(20);
    Wdt_Feed();
#endif
    tjc_printf("sleep=1\xff\xff\xff");
    Wdt_Feed();
    g_screen_sleep_by_tjc = 1u;
    g_screenoff_5v_cut = 0u;
    g_sysState = SYS_STATE_SCREEN_OFF;
    wakeup_blocked = 0u;
    g_screenoff_charge_ongoing = g_charge_prompt_active ? 1u : 0u;
}


static void Restore5VAfterScreenPowerCut(void)
{
    if (!g_screenoff_5v_cut)
    {
        return;
    }

    V_CTR_Enable();
    TestBoard_1_Enable();
    TestBoard_0_SetPower(1);
    delay1ms(500);
    Wdt_Feed();

    App_Uart1_Init();
#if CLK_DEBUG
    PrintfToUart(M0P_UART2, "[CLK] h=%lu p=%lu\r\n", (unsigned long)Sysctrl_GetHClkFreq(), (unsigned long)Sysctrl_GetPClkFreq());
#endif
    delay1ms(200);
    Wdt_Feed();

    g_screenoff_5v_cut = 0;
}

/* WakeScreen 非阻塞状态机 — 替代原来的阻塞 delay1ms 版本 */
typedef enum {
    WSM_IDLE = 0,
    WSM_TJC_SLEEP_0,
    WSM_TJC_WAIT,
    WSM_5V_RESTORE,
    WSM_5V_STABLE,
    WSM_DIM_CFG,
    WSM_DONE,
} wsm_step_t;

static struct {
    uint8_t  active;
    uint8_t  step;
    uint8_t  sub;
    uint8_t  was_power_cut;
    uint8_t  wake_from_tjc_sleep;
    uint8_t  need_page_reconfig;
    uint8_t  wake_page;
    uint8_t  rx_popup_pending;
    uint8_t  fall_alarm_pending;
    AlarmMsg_t rx_popup_msg;
    uint8_t  wake_by_charge;
} g_wsm;

static void WakeScreen_Start(void)
{
    if (g_wsm.active || s_wake_in_progress) return;

    g_wsm.active       = 1;
    g_wsm.step         = WSM_TJC_SLEEP_0;
    g_wsm.sub          = 0;
    g_wsm.was_power_cut    = g_screenoff_5v_cut ? 1u : 0u;
    g_wsm.wake_from_tjc_sleep = g_screen_sleep_by_tjc ? 1u : 0u;
    g_wsm.wake_page        = GuiPage_IsValid(g_ucPageNum) ? g_ucPageNum : 4u;
    g_wsm.need_page_reconfig = (uint8_t)(g_screenoff_5v_cut || !GuiPage_IsValid(g_ucPageNum) || g_wsm.wake_from_tjc_sleep);
    g_wsm.wake_by_charge   = (g_screenoff_charge_state != CHARGE_STATE_UNKNOWN) ? 1u : 0u;

    /* Capture LoRa RX popup before it gets consumed */
    g_wsm.rx_popup_pending = 0u;
    if (g_screenoff_lora_rx_popup_pending)
    {
        g_wsm.rx_popup_msg = g_screenoff_lora_rx_popup;
        g_wsm.rx_popup_pending = 1u;
        g_screenoff_lora_rx_popup_pending = 0u;
    }
    else if (Lora_PopRxAlarmPopup(&g_wsm.rx_popup_msg))
    {
        g_wsm.rx_popup_pending = 1u;
    }

    g_wsm.fall_alarm_pending = g_fall_popup_pending;
    g_fall_popup_pending = 0u;

    s_wake_in_progress = 1u;
    Wdt_Feed();
}

static void WakeScreen_Tick100ms(void)
{
    if (!g_wsm.active) return;

    switch (g_wsm.step)
    {
    case WSM_TJC_SLEEP_0:
        if (g_wsm.wake_from_tjc_sleep)
        {
            tjc_printf("sleep=0\xff\xff\xff");
            g_wsm.sub = 0;
            g_wsm.step = WSM_TJC_WAIT;
        }
        else
        {
            g_wsm.step = WSM_5V_RESTORE;
        }
        break;

    case WSM_TJC_WAIT:
        if (++g_wsm.sub >= 3u)
        {
            g_screen_sleep_by_tjc = 0u;
            g_wsm.sub = 0;
            g_wsm.step = WSM_5V_RESTORE;
        }
        break;

    case WSM_5V_RESTORE:
        Wdt_Feed();
        Restore5VAfterScreenPowerCut();
        g_wsm.sub = 0;
        g_wsm.step = WSM_5V_STABLE;
        break;

    case WSM_5V_STABLE:
        /* was_power_cut: 1000ms (10 ticks), else 400ms (4 ticks) */
        if (++g_wsm.sub >= (g_wsm.was_power_cut ? 10u : 4u))
        {
            g_wsm.sub = 0;
            g_wsm.step = WSM_DIM_CFG;
        }
        break;

    case WSM_DIM_CFG:
    {
        if (g_wsm.wake_page == 28u)
        {
            tjc_gui_set_dim(TJC_SLEEP_DIM_ALARM);
            g_struSys.dim = TJC_SLEEP_DIM_ALARM;
        }
        else
        {
            tjc_gui_set_dim(TJC_SLEEP_DIM_NORMAL);
            g_struSys.dim = TJC_SLEEP_DIM_NORMAL;
        }
        Wdt_Feed();

        if (g_wsm.need_page_reconfig)
        {
            if (!GuiPage_IsValid(g_wsm.wake_page) || (pageConfig[g_wsm.wake_page] == NULL))
                g_wsm.wake_page = 4u;
            pagex_config wake_cfg = pageConfig[g_wsm.wake_page];
            gui_set_page(g_wsm.wake_page);
            if (wake_cfg != NULL)
            {
                Wdt_Feed();
                wake_cfg();
                Wdt_Feed();
                if (g_wsm.wake_page == 4u)
                    gui_page4_suppress_heavy_refresh_100ms(5u);
            }
        }
        else if (g_wsm.wake_page == 4u)
        {
            gui_page4_suppress_heavy_refresh_100ms(5u);
        }

        gui_top_refresh_force_next();
        gui_top_refresh();
        Wdt_Feed();
        g_wsm.step = WSM_DONE;
        break;
    }

    case WSM_DONE:
        g_sysState = SYS_STATE_ON;
        {
            uint8_t showed_lora = g_wsm.rx_popup_pending;
            uint8_t showed_fall = g_wsm.fall_alarm_pending;
            if (showed_lora)
            {
                u8 back_page = (g_ucPageNum == 28u) ? 4u : g_ucPageNum;
                gui_request_page28_lora_rx_alarm(
                    g_wsm.rx_popup_msg.id,
                    g_wsm.rx_popup_msg.alarm,
                    g_wsm.rx_popup_msg.cnt,
                    back_page);
            }
            else if (showed_fall)
            {
                u8 back_page = (g_ucPageNum == 28u) ? 4u : g_ucPageNum;
                gui_request_page28(PAGE28_REQ_FALL_ALARM, back_page);
            }

            if (g_wsm.wake_by_charge)
                ChargePrompt_Task(g_screenoff_charge_state);

            if (!showed_lora && !showed_fall && g_charge_prompt_active)
            {
                gui_page28_clear_apply_cache();
                gui_request_page28(PAGE28_REQ_CHARGE, g_charge_full ? 1u : 0u);
                ChargePopup15s_Start();
            }
            else if (!showed_lora && !showed_fall && g_charge_disconnect_popup_pending)
            {
                u8 back_page = (g_ucPageNum == 28u) ? 4u : g_ucPageNum;
                gui_request_page28(PAGE28_REQ_CHARGE_DISCONNECTED, back_page);
                g_charge_disconnect_popup_pending = 0u;
                ChargePopup15s_Start();
            }
            else if (!showed_lora && !showed_fall && g_screenoff_lora_fault_popup_pending && Lora_IsHealthFault())
            {
                u8 back_page = (g_ucPageNum == 28u) ? 4u : g_ucPageNum;
                gui_request_page28(PAGE28_REQ_LORA_FAULT, back_page);
                g_screenoff_lora_fault_popup_pending = 0u;
            }
        }

        IdleTimeout_ResetBase();
        g_gui_wake_guard_100ms = 5u;
        wakeup_blocked = 1;
        if (g_ucPageNum == 4u)
            gui_page4_block_key_after_popup(500u);
        g_wake_trace_pending = 1;
        g_wake_trace_first_page4_once = 1;
        (void)mid_key_read_1();
        (void)mid_key_read_2();
        (void)mid_key_read_3();
        s_wake_in_progress = 0u;
        g_wsm.active = 0u;
        break;

    default:
        break;
    }
}

uint8_t WakeTraceWindowActive(void)
{
    return g_wake_trace_win_100ms;
}

uint8_t WakeTracePage4Active(void)
{
    return (uint8_t)(g_wake_trace_win_100ms || g_wake_trace_first_page4_once);
}

void WakeTracePage4Done(void)
{
    g_wake_trace_first_page4_once = 0;
}

#if POWER_DEBUG
static void Debug_PrintResetReason(void)
{
    if (Reset_GetFlag(ResetFlagMskLvd))
        PrintfToUart(M0P_UART2, "RST: LVD\r\n");
    if (Reset_GetFlag(ResetFlagMskPor5V))
        PrintfToUart(M0P_UART2, "RST: POR_5V\r\n");
    if (Reset_GetFlag(ResetFlagMskPor1_5V))
        PrintfToUart(M0P_UART2, "RST: POR_1V5\r\n");
    if (Reset_GetFlag(ResetFlagMskWdt))
        PrintfToUart(M0P_UART2, "RST: WDT\r\n");
    if (Reset_GetFlag(ResetFlagMskRstb))
        PrintfToUart(M0P_UART2, "RST: NRST\r\n");
    if (Reset_GetFlag(ResetFlagMskSysreq))
        PrintfToUart(M0P_UART2, "RST: SYSREQ\r\n");
}
#endif

/* ============================================================
 * 功能说明
 * ============================================================ */
static void App_WdtInit(void)
{
    /* 功能说明 */
    Sysctrl_SetPeripheralGate(SysctrlPeripheralWdt, TRUE);

    /* 功能说明 */
    Wdt_Init(WdtResetEn, WdtT3s28);

    /* HC32L19x WDT reset 不会复位 WDT 外设自身计数器。
     * 前一次 WDT 复位后计数器仍在运行，若不立即喂狗，
     * 会在冷启动初始化过程中再次超时，导致无限 WDT 复位循环。
     * 此处立即喂狗以重新装载计数器。 */
    Wdt_Feed();
}

/* ============================================================
 * 功能说明
 * ============================================================ */
void Tim3_IRQHandler(void)
{
    if (TRUE == Tim3_GetIntFlag(Tim3UevIrq))
    {
        Tim3_ClearIntFlag(Tim3UevIrq);
        if (g_sysState == SYS_STATE_POWER_OFF)
        {
            /* 功能说明 */
            Wdt_Feed();
        }
        else if ((g_sysState == SYS_STATE_SCREEN_OFF) && g_screenoff_5v_cut)
        {
            /* 功能说明 */
            Wdt_Feed();
        }

        static uint8_t cnt10  = 0;
        static uint8_t cnt100 = 0;
        g_tick_10ms++;
        g_flag_10ms = 1;

        /* 功能说明 */
        if (g_sysState != SYS_STATE_POWER_OFF)
        {
            mid_key_tick();
        }

        /* 功能说明 */
        g_ledR.tick = 1;
        g_ledY.tick = 1;

        /* 功能说明 */
        if (++cnt10 >= 10)
        {
            cnt10 = 0;
            g_flag_100ms = 1;

            /* 功能说明 */
            if (++cnt100 >= 10)
            {
                cnt100 = 0;
                g_flag_1s = 1;
            }
        }
    }
}

/* ============================================================
 * 功能说明
 * ============================================================ */
void SysTick_Init(void)
{
    /* 功能说明 */
    SysTick_Config(SystemCoreClock / 1000);
}

/* ============================================================
 * 功能说明
 * ============================================================ */
void App_ClockCfg(void)
{
    en_flash_waitcycle_t enWaitCycle;
    stc_sysctrl_pll_cfg_t stcPLLCfg;

    DDL_ZERO_STRUCT(stcPLLCfg);

    /* 功能说明 */
    enWaitCycle = FlashWaitCycle1;
    Flash_WaitCycle(enWaitCycle);

    /* 功能说明 */
    stcPLLCfg.enInFreq    = SysctrlPllInFreq4_6MHz;     // RCH 4MHz
    stcPLLCfg.enOutFreq   = SysctrlPllOutFreq36_48MHz; // 功能说明
    stcPLLCfg.enPllClkSrc = SysctrlPllRch; // 功能说明
    stcPLLCfg.enPllMul    = SysctrlPllMul12; // 功能说明

    Sysctrl_SetPLLFreq(&stcPLLCfg);
    Sysctrl_SetPLLStableTime(SysctrlPllStableCycle16384);
    Sysctrl_ClkSourceEnable(SysctrlClkPLL, TRUE);

    /* 功能说明 */
    Sysctrl_SysClkSwitch(SysctrlClkPLL);
}

/* ============================================================
 * 功能说明
 * ============================================================ */

static void App_PowerOffLowPowerInit(void)
{
    App_Uart2_Deinit();

    Sysctrl_SetPeripheralGate(SysctrlPeripheralSpi1, FALSE);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralI2c0, FALSE);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralBaseTim, FALSE);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralUart0, FALSE);

    /* POWER_OFF: switch to RCH 4MHz, disable PLL */
    Tim3_M0_Stop();
    Sysctrl_SysClkSwitch(SysctrlClkRCH);
    Sysctrl_ClkSourceEnable(SysctrlClkPLL, FALSE);
    Flash_WaitCycle(FlashWaitCycle0);
    SystemCoreClock = Sysctrl_GetHClkFreq();
    /* Re-init TIM3 for 10ms at 4MHz (PCLK/16 = 250kHz, 2500 cnt) */
    Tim3_M0_ARRSet(0x10000 - 2500);
    Tim3_M0_Cnt16Set(0x10000 - 2500);
    Tim3_ClearIntFlag(Tim3UevIrq);
    Tim3_M0_Run();
}

static void Boot_DelayMs_WithFeed(uint16_t ms)
{
    Wdt_Feed();
    delay1ms(ms);
    Wdt_Feed();
}

int main(void)
{
    uint8_t is_por_reset = 0;   /* 涓婄數澶嶄綅鏍囧織锛圥OR5V/POR1_5V锛?*/
    uint8_t is_wdt_reset = 0;   /* WDT 澶嶄綅鏍囧織 */
    uint8_t is_rstb_reset = 0;  /* 澶栭儴 RST 寮曡剼澶嶄綅鏍囧織 */
    uint8_t boot_into_poweroff = 0;

    /* 功能说明 */
    App_ClockCfg();
    SysTick_Init();
    App_Uart2_Init();
    BOOT_LOG("enter");

    /* WDT复位可能不重初始化.data段，保证开机全周期屏蔽传感器故障 */
    g_sensor_fault_detection_disabled = 1;

        /* 功能说明 */
    is_por_reset = (uint8_t)((Reset_GetFlag(ResetFlagMskPor5V) || Reset_GetFlag(ResetFlagMskPor1_5V)) ? 1u : 0u);
    is_wdt_reset = (uint8_t)(Reset_GetFlag(ResetFlagMskWdt) ? 1u : 0u);
    is_rstb_reset = (uint8_t)(Reset_GetFlag(ResetFlagMskRstb) ? 1u : 0u);

    /* 功能说明 */
    boot_into_poweroff = is_por_reset ? 1u : 0u;

    /* 功能说明 */
#if POWER_DEBUG
    Debug_PrintResetReason();
    PrintfToUart(M0P_UART2, "[PWR] boot, is_wdt_reset=%u\r\n", (unsigned)is_wdt_reset);
#endif
    BOOT_LOG("reset reason done: por=%u wdt=%u nrst=%u", (unsigned)is_por_reset, (unsigned)is_wdt_reset, (unsigned)is_rstb_reset);
    if (is_wdt_reset || is_rstb_reset)
    {
        BOOT_LOG("warm reset");
    }
    Reset_ClearFlagAll();
    BOOT_LOG("reset clear done");
    V_CTR_init();
		TestBoard_1_Init();
		TestBoard_0_Init();
    BOOT_LOG("gpio/power init done");
    if (!boot_into_poweroff)
    {
        V_CTR_Enable();
        TestBoard_1_Enable();
        TestBoard_0_SetPower(1);
        /* 热复位时外设可能未掉电，显式稳定等待替代日志隐式延时 */
        Boot_DelayMs_WithFeed(20);
        /* 功能说明 */
        delay1ms(500);
    }

    /* 功能说明 */
    App_WdtInit();
    BOOT_LOG("wdt init done");
    Wdt_Feed();

    /* 功能说明 */
    Boot_DelayMs_WithFeed(10);
    W25QXX_Init();
    Boot_DelayMs_WithFeed(10);
    Wdt_Feed();
    BOOT_LOG("adc init begin");
    App_Adc_Init();
    Adc_ScanSlice_Init();
    BOOT_LOG("adc init done");
    Charge_GPIO_Init();
    BOOT_LOG("charge gpio init done");
    Wdt_Feed();
    BOOT_LOG("system setting init begin");
    SystemSetting_Init(&g_sys);
    BOOT_LOG("system setting init done");
    GuiPassword_SyncFromSystemSetting();
    BOOT_LOG("password sync done");
    Wdt_Feed();
    BOOT_LOG("sensor init begin");
    GasSensor_InitAll();
    GasSensor_TwaStel_Init();
    BOOT_LOG("sensor init done");
    LedPWM_Init();
    App_BuzzerPortCfg();
    WT588F_GPIO_Init();
    BOOT_LOG("led/buzzer/wt init done");
    Lora_MD0_Init();
    Lora_LowPowerTx_Init();
    Boot_DelayMs_WithFeed(5);
    if (!boot_into_poweroff)
    {
        Boot_DelayMs_WithFeed(10);
        App_Uart1_Init();
        Boot_DelayMs_WithFeed(10);
#if CLK_DEBUG
    PrintfToUart(M0P_UART2, "[CLK] h=%lu p=%lu\r\n", (unsigned long)Sysctrl_GetHClkFreq(), (unsigned long)Sysctrl_GetPClkFreq());
#endif
    }
    // App_Uart0_Init();
		Wdt_Feed();
    g_lora_selected_runtime = IsLoraSelectedRuntime();
    if (g_lora_selected_runtime)
    {
        Boot_DelayMs_WithFeed(10);
        Wdt_Feed();
        Lora_AT_AutoConfig();
        Wdt_Feed();
        Boot_DelayMs_WithFeed(10);
    }
    Boot_DelayMs_WithFeed(5);
    DS1302_Init();
    Boot_DelayMs_WithFeed(5);
    // DS1302_SetTime(10, 44, 0);
    // DS1302_SetDate(25, 5, 23, 5);
    /* 功能说明 */
     Wdt_Feed();
    BOOT_LOG("mpu init begin");
    MPU6050_Init();
    BOOT_LOG("mpu init done");

    Wdt_Feed();
    BOOT_LOG("alarm info init begin");
    Alarm_Information_Init();
    BOOT_LOG("alarm info init done");
    Wdt_Feed();


    /* 功能说明 */
    BOOT_LOG("time cfg begin");
    App_TimeCfg(); // 功能说明
    BOOT_LOG("time cfg done");
    Wdt_Feed();
    Wdt_Start(); // 功能说明
    BOOT_LOG("wdt start done");

    /* 功能说明 */
    BOOT_LOG("selftest init begin");
    SelfTest_Init();
    BOOT_LOG("selftest init done");
  Wdt_Feed();
    g_battery_level_need_reset = 1;
    /* 冷启动进入新的开机周期：允许本次故障弹窗再次弹出一次。 */
    g_sensor_fault_popup_shown_this_boot = 0;

    /* =========================================================
     * 功能说明
     * ========================================================= */
				 /* 功能说明 */
            if (!boot_into_poweroff)
            {
                tjc_gui_set_dim(25);
                delay1ms(200); // 等待屏幕亮度命令稳定
            }

            /* 先装载默认参数，后续再按存储配置覆盖 */
			memcpy(&g_struParam, &c_struDefaultParam, sizeof(SYS_PARAM_T));

			/* 初始化寿命数据与UI参数映射 */
		Wdt_Feed();
        BOOT_LOG("sensor life init begin");
	    SensorLife_Init();
        BOOT_LOG("sensor life init done");

#if SENSOR_LIFE_DEBUG
	/* 打印各通道传感器寿命摘要（气体名/起始/寿命/到期） */
	for (uint8_t ch = 0; ch < 5; ch++)
	{
	    SensorLife_t life;
	    Flash_Read_SensorLife(ch, &life);
	    PrintfToUart(M0P_UART2, "[LIFE] CH%u [%s]: start=%04u-%02u-%02u life=%u.%uy expiry=%04u-%02u-%02u %s\r\n",
	                ch + 1,
	                g_sensors[ch].gas_name,
	                life.start_year, life.start_month, life.start_day,
	                (unsigned)(life.life_year / 2U),
	                (unsigned)((life.life_year & 1U) ? 5U : 0U),
	                life.expiry_year, life.expiry_month, life.expiry_day,
	                SensorLife_IsExpired(ch) ? "EXPIRED" : "ok");
	}
#endif
			sys_param_sync_to_ui();
            BOOT_LOG("sys param sync done");
			UI_GetBrandName();
            BOOT_LOG("brand load done");
			Wdt_Feed();
			gas_sensor_sync_all_to_ui();
            BOOT_LOG("gas sensor sync ui done");
      
			  /* 汇总启动时各通道寿命到期位图 */
    uint8_t mask = 0U;
    for (uint8_t ch = 0; ch < 5; ch++)
    {
        /* 兼容多来源使能位：任一为启用即参与到期提示 */
        if ((g_struParam.struChannel[ch].channelState == 0U) &&
            (g_sensors[ch].channel_enable == 0U) &&
            (g_sensors[ch].work_enable == 0U))
        {
            continue;
        }

        if (SensorLife_IsExpired(ch))
        {
            mask |= (1U << ch);   // bit0=CH1, bit1=CH2...
        }
    }

    g_sensor_expired_mask = mask; // bit0~bit4 对应 CH1~CH5
    g_sensor_expired      = (mask != 0U) ? 1U : 0U; // 仅用于“是否存在任一到期”快速判断
    g_sensor_life_prompt_shown = 0U;
    gui_page4_reset_prompt_state();
		
			/* 报警管理器初始化（在参数和寿命状态完成后执行） */
			BOOT_LOG("alarm manager init begin");
			AlarmManager_Init();
			AlarmManager_SetBootReady(1);
            BOOT_LOG("alarm manager init done");

			/* 非默认关机启动时才进入亮屏与页面初始化链 */
            if (!boot_into_poweroff)
            {
			uint8_t boot_page = is_wdt_reset ? 4 : 0;
            Boot_DelayMs_WithFeed(10);
			gui_set_page(boot_page);

			/* 功能说明 */
			if (boot_page == 0)
			{
					gui_page0_config();
			}
			else if (boot_page == 4)
			{
					/* 功能说明 */
					 gui_page4_config();
			}
            }
            Boot_DelayMs_WithFeed(10);

    IdleTimeout_ResetBase();
Wdt_Feed();
    BOOT_LOG("enter while");
    if (boot_into_poweroff)
    {
        #if SHUTDOWN_TRACE_DEBUG
                    PrintfToUart(M0P_UART2, "[SHTD] FIRING shutdown
");
#endif
                    g_sysState = SYS_STATE_POWER_OFF;
        g_poweroff_key2_locked = 1;
        g_pwrLongCnt = 0;
        g_pwrLongHandled = 0;
        g_shutdown_pending = 0;
        g_shutdown_delay_100ms = 0;
        g_struSys.dim = 0;
        tjc_gui_set_dim(0);
    }

Wdt_Feed();

    /* ========================================================
     * 功能说明
     * ======================================================== */
    while (1)
   {   
                if (g_wake_trace_loop_top_once)
                {
                    g_wake_trace_loop_top_once = 0;
                }
                if (g_wake_trace_bf_100if_once)
                {
                    g_wake_trace_bf_100if_once = 0;
                }
                if (g_wake_trace_wd3_top_once)
                {
                    g_wake_trace_wd3_top_once = 0;
                }
				if (g_test_hang)
                {
                    g_test_hang = 0;
                }

        /* 关机休眠：无待处理标志时进入 WFI，TIM3 10ms 中断唤醒 */
        if ((g_sysState == SYS_STATE_POWER_OFF) &&
            !g_flag_10ms && !g_flag_100ms && !g_flag_1s)
        {
            __WFI();
        }

        /* 功能说明 */
        if (g_flag_10ms)
        {
            g_flag_10ms = 0;
            static uint8_t s_poweroff_inited = 0;
            static uint8_t s_vctr_off_done = 0;
            static uint8_t s_vctr_off_delay = 0;
           
            /* 功能说明 */
            if (g_sysState == SYS_STATE_POWER_OFF)
            {
                if (!s_poweroff_inited)
                {
                    s_poweroff_inited = 1;
                    s_vctr_off_done = 0;
                    s_vctr_off_delay = 2;
                }
                if (!g_poweroff_key2_locked && !s_vctr_off_done)
                {
                    if (s_vctr_off_delay > 0)
                    {
                        s_vctr_off_delay--;
                    }
                    else
                    {
                        /* 功能说明 */
                        Wdt_Init(WdtIntEn, WdtT3s28);
                        Wdt_IrqClr();
                        App_Uart1_Deinit();
                        V_CTR_Disable();
                        s_vctr_off_done = 1;
                        App_PowerOffLowPowerInit();
                    }
                }
            }
            else
            {
                /* 功能说明 */
                s_poweroff_inited = 0;
                s_vctr_off_done = 0;
                s_vctr_off_delay = 0;
                for (uint8_t i = 0; i < 4; i++)
                {
                    Adc_ScanSlice_Once();
                }
            }
        }

        /* 功能说明 */
        if (g_wake_trace_100if_miss_once && !g_flag_100ms)

        {

            g_wake_trace_100if_miss_once = 0;

        }

        if (g_flag_100ms)
        {
            static uint8_t conc_update_div_100ms = 0;
            if (g_wake_trace_100if_hit_once)
            {
                g_wake_trace_100if_hit_once = 0;
                g_wake_trace_100if_miss_once = 0;
                Wdt_Feed();
            }
            g_flag_100ms = 0;
            WakeScreen_Tick100ms();
            gui_page4_tick_100ms();
            LoraAdcGuard_Tick100ms();
            GasSensor_EtoWarmup_PrimeTick100ms();
            ChargeUnplugWarnGuard_Tick100ms();
            if (g_gui_wake_guard_100ms > 0u)
            {
                g_gui_wake_guard_100ms--;
            }
            g_lora_selected_runtime = IsLoraSelectedRuntime();
            if (g_wake_trace_pending)
            {
            }
            if (g_wake_trace_win_100ms)
            {
                g_wake_trace_round_100ms++;
            }

            /* LoRa接收报警弹窗：优先在100ms入口处理，减少弹窗等待时间。 */
            if (g_sysState != SYS_STATE_POWER_OFF)
            {
                AlarmMsg_t rx_popup_msg_fast;
                if (Lora_PopRxAlarmPopup(&rx_popup_msg_fast))
                {
                    if (g_sysState == SYS_STATE_SCREEN_OFF)
                    {
                        if (IsLoraWakeAlarmType(rx_popup_msg_fast.alarm))
                        {
                            g_screenoff_lora_rx_popup = rx_popup_msg_fast;
                            g_screenoff_lora_rx_popup_pending = 1u;
                            g_screenoff_warn_pending = 1u;
                        }
                    }
                    else
                    {
                        u8 back_page_fast = (g_ucPageNum == 28u) ? 4u : g_ucPageNum;
                        gui_request_page28_lora_rx_alarm(rx_popup_msg_fast.id,
                                                         rx_popup_msg_fast.alarm,
                                                         rx_popup_msg_fast.cnt,
                                                         back_page_fast);
                    }
                }
            }

            gui_try_show_page28_pending();
           

            if (g_sysState == SYS_STATE_POWER_OFF)
            {
                conc_update_div_100ms = 0;
                /* 功能说明 */
                Buzzer_StopBeep();
                MOTER_ST0P();
                LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
                LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
            }
            else if (g_sysState == SYS_STATE_SCREEN_OFF)
            {
                uint8_t was_charge_prompt_active = g_charge_prompt_active;
                conc_update_div_100ms = 0;
                /* 功能说明 */
                Buzzer_StopBeep();
                MOTER_ST0P();
                LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
                LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
                MPU6050_FallDetect_100ms();

                /* ??????? LoRa ??????? pending????? AlarmManager */
                {
                    AlarmMsg_t alarm_msg;
                    uint8_t alarm_parse_budget = 2u;
                    while (alarm_parse_budget-- && Parse_Alarm_Frame(&alarm_msg))
                    {
                        if (IsLoraWakeAlarmType(alarm_msg.alarm))
                        {
                            g_screenoff_warn_pending = 1u;
                            AlarmManager_OnLoRaRx(&alarm_msg);
                        }
                    }
                }

                /* 功能说明 */
                for (uint8_t i = 0; i < 5; i++)
                {
                    GasSensor_UpdateConc(i);
                }
                g_screenoff_charge_state = Charge_GetStateStable();
                if (g_screenoff_charge_state != CHARGE_STATE_UNKNOWN)
                {
                    uint8_t new_full = (!g_charge_full) && (g_screenoff_charge_state == CHARGE_STATE_FULL);
                    g_charge_prompt_active = 1u;
                    g_charge_full = (g_screenoff_charge_state == CHARGE_STATE_FULL) ? 1u : 0u;
                    if (!was_charge_prompt_active)
                    {
                        /* 新插入充电器 → 唤醒 */
                        g_screenoff_charge_ongoing = 0u;
                        WakeScreen_Start();
                        continue;
                    }
                    if (new_full)
                    {
                        /* 充电中充满 → 唤醒 */
                        if (g_boot_from_poweroff_charging)
                        {
                            g_shutdown_pending = 1;
                            g_shutdown_delay_100ms = 20;
#if SHUTDOWN_TRACE_DEBUG
                            PrintfToUart(M0P_UART2, "[SHTD] FULL in SCREEN_OFF: set pending=1 delay=20\r\n");
#endif
                        }
                        g_screenoff_warn_pending = 1u;
                        WakeScreen_Start();
                        continue;
                    }
                    /* 持续充电中 → 保持息屏，不设warn_pending */
                }
                else
                {
                    g_charge_prompt_active = 0u;
                    g_charge_full = 0u;
                    g_screenoff_charge_ongoing = 0u;
                }
                {
                    GasSensor_EtoWarmup_PrimeStartup();

                    uint8_t fault_mask = GasSensor_GetVoltFaultMask();
                    uint8_t lora_fault_now = (uint8_t)((g_lora_selected_runtime && Lora_IsHealthFault()) ? 1u : 0u);
                    uint8_t warn_except_lora = 0u;

                    /* 通道5(idx=4)不参与传感器故障上层处理 */
                    fault_mask &= (uint8_t)~(1u << 4);

                    for (uint8_t ch = 0; ch < 5; ch++)
                    {
                        if (GasSensor_EtoShouldSuppressFault(ch))
                        {
                            fault_mask &= (uint8_t)~(1u << ch);
                            channel_warn[ch] = 0u;
                        }
                    }

                    warn_except_lora = if_has_channel_warn_except_lora_mirror();

                    if (lora_fault_now && !s_screenoff_lora_fault_last)
                    {
                        g_screenoff_lora_fault_popup_pending = 1u;
                        g_screenoff_warn_pending = 1u;
                    }
                    s_screenoff_lora_fault_last = lora_fault_now;

                    {
                        g_sensor_fault_mask = fault_mask;
                        if (warn_except_lora || (AlarmManager_GetWarnState() >= 2u))
                        {
                            g_screenoff_warn_pending = 1u;
                        }
                    }
                }

                if (g_lora_selected_runtime)
                {
                    Lora_Task_100ms();
                }
            }
            else
            {
                /* 功能说明 */
                Buzzer_Task();
                MPU6050_FallDetect_100ms();
                LedPWM_Update(&g_ledR);
                LedPWM_Update(&g_ledY);

                /* 功能说明 */

                AlarmMsg_t alarm_msg;
                uint8_t alarm_parse_budget = 8u;
                while (alarm_parse_budget-- && Parse_Alarm_Frame(&alarm_msg))
                {
                    AlarmManager_OnLoRaRx(&alarm_msg);
                }
                /* 功能说明 */
                AlarmManager_Tick100ms();
                if (g_lora_selected_runtime && (g_sysState != SYS_STATE_POWER_OFF))
                {
                    /* LoRa发送状态机内部使用10ms节拍，放到100ms周期推进可降低秒级发送延迟。 */
                    Lora_Task_100ms();
                }

                if (++conc_update_div_100ms >= 5u)
                {
                    conc_update_div_100ms = 0u;
                    for (uint8_t i = 0; i < 5; i++)
                    {
                        GasSensor_UpdateConc(i);
                    }
                    GasSensor_SyncToSystemData();
                }
                }
            /* =================================================
             * 功能说明
             * 功能说明
             * ================================================= */
            /* LoRa接收报警弹窗：由主循环统一弹出，避免在接收链路里直接刷屏。 */
            if (wakeup_blocked && g_sysState != SYS_STATE_SCREEN_OFF)
            {
                (void)mid_key_read_1();
                (void)mid_key_read_2();
                (void)mid_key_read_3();

                /* 功能说明 */
                if (bsp_key1_get() || bsp_key2_get() || bsp_key3_get())
                {
                    IdleTimeout_ResetBase();
                    if (g_wake_trace_pending)
                    {
                    }
                    continue;
                }

                /* 功能说明 */
                wakeup_blocked = 0;
            }
            /* =================================================
             * 功能说明
             * 功能说明
             * ================================================= */
            if (g_sysState == SYS_STATE_SCREEN_OFF)
            {
                uint8_t wake_by_charge = (!g_screenoff_charge_ongoing && g_screenoff_charge_state != CHARGE_STATE_UNKNOWN) ? 1u : 0u;
                uint8_t key_evt1 = mid_key_read_1();
                uint8_t key_evt2 = mid_key_read_2();
                uint8_t key_evt3 = mid_key_read_3();
                uint8_t wake_by_key_evt = (uint8_t)(key_evt1 || key_evt2 || key_evt3);
                uint8_t wake_by_key_lvl = (uint8_t)(bsp_key1_get() || bsp_key2_get() || bsp_key3_get());
                uint8_t wake_by_key = (uint8_t)(wake_by_key_evt || wake_by_key_lvl);
                uint8_t wake_by_req = req_screen_on ? 1u : 0u;
                uint8_t wake_by_warn = (uint8_t)(g_screenoff_warn_pending || g_screenoff_lora_fault_popup_pending || wake_by_charge || g_charge_disconnect_popup_pending || if_has_channel_warn_except_lora_mirror() || (AlarmManager_GetWarnState() >= 2u));
                if (!g_wsm.active && (wake_by_key || wake_by_req || wake_by_warn))
                {
#if SCREENOFF_WAKE_DEBUG
                    PrintfToUart(M0P_UART2, "[SOFF] wake:"
                                 " key=%u"
                                 " req=%u"
                                 " warn_pend=%u"
                                 " lora_fault=%u"
                                 " charge=%u"
                                 " chg_prompt=%u"
                                 " chg_disconn=%u"
                                 " vfault=%u"
                                 " ch_warn=%u"
                                 " alarm>=2=%u"
                                 " key_evt=%u"
                                 " key_lvl=%u"
                                 "\r\n",
                                 (unsigned)wake_by_key,
                                 (unsigned)wake_by_req,
                                 (unsigned)g_screenoff_warn_pending,
                                 (unsigned)g_screenoff_lora_fault_popup_pending,
                                 (unsigned)wake_by_charge,
                                 (unsigned)g_charge_prompt_active,
                                 (unsigned)g_charge_disconnect_popup_pending,
                                 (unsigned)GasSensor_IsVoltFault(),
                                 (unsigned)if_has_channel_warn_except_lora_mirror(),
                                 (unsigned)(AlarmManager_GetWarnState() >= 2u),
                                 (unsigned)wake_by_key_evt,
                                 (unsigned)wake_by_key_lvl);
#endif
                    if (wake_by_warn)
                    {
                        Wdt_Feed();
                    }
                    g_screenoff_warn_pending = 0;
                    req_screen_on = 0;
                    WakeScreen_Start();
                }

                /* 功能说明 */
                if (g_wake_trace_pending)
                {
                }
                if (((++g_screenoff_feed_log_div % 10u) == 0u))
                {
                }
                Wdt_Feed();
                if ((g_screenoff_feed_log_div % 10u) == 0u)
                {
                }
                /* 关机倒计时：SCREEN_OFF 下也能执行（主循环继续会跳过 line 1613） */
                if (g_shutdown_pending)
                {
                    if (g_shutdown_delay_100ms > 0)
                        g_shutdown_delay_100ms--;
                    if (g_shutdown_delay_100ms == 0)
                    {
                        g_shutdown_pending = 0;
                        g_sysState = SYS_STATE_POWER_OFF;
                        Buzzer_StopBeep();
                        MOTER_ST0P();
                        LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
                        LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
                        AlarmManager_Init();
                        tjc_gui_set_dim(0);
                        g_struSys.dim = 0;
                        App_Uart1_Deinit();
                        g_screenoff_5v_cut = 0;
                        g_pwrLongCnt = 0;
                        g_pwrLongHandled = 1;
                        SensorPower_PowerOffHandle();
                        Wdt_Feed();
                        delay1ms(500);
#if SHUTDOWN_TRACE_DEBUG
                        PrintfToUart(M0P_UART2, "[SHTD] FIRING shutdown from SCREEN_OFF\r\n");
#endif
                    }
                }
                continue;
            }

            /* =================================================
             * 功能说明
             * 功能说明
             * ================================================= */
            if (g_sysState == SYS_STATE_POWER_OFF)
            {
                /* 功能说明 */
                chg = Charge_GetStateStable();
#if CHARGE_YELLOW_DEBUG
                {
                    static uint8_t s_last_chg_state = 0xFFu;
                    if (s_last_chg_state != (uint8_t)chg)
                    {
                        s_last_chg_state = (uint8_t)chg;
                        PrintfToUart(CHARGE_YELLOW_UART, "CHST=%u sys=%u\r\n",
                                     (unsigned)chg,
                                     (unsigned)g_sysState);
                    }
                }
#endif
                if (!g_boot_from_poweroff_charging || chg != CHARGE_STATE_FULL)
                {
                    ChargePrompt_Task(chg);
                }
#if CHARGE_POPUP_DEBUG
                PrintfToUart(M0P_UART2, "[ChargePopup] POWER_OFF tick st=%u prompt=%u full=%u page=%u\r\n",
                             (unsigned)chg,
                             (unsigned)g_charge_prompt_active,
                             (unsigned)g_charge_full,
                             (unsigned)g_ucPageNum);
#endif
                if (g_charge_prompt_active)
                {
                    /* 关机充电弹窗显示期间，维持周期喂狗，避免WDT复位。 */
                    Wdt_Feed();
                    ChargePopup15s_Tick100ms();
                }
                if (g_sysState != SYS_STATE_POWER_OFF)
                {
                    continue;
                }
                if (g_poweroff_key2_locked)
                {
                    if (!bsp_key2_get())
                    {
                        g_poweroff_key2_locked = 0;
                        g_pwrLongCnt = 0;
                    }

                    Wdt_Feed();
                    continue;
                }

                /* 功能说明 */
                if (bsp_key2_get())
                {
                    g_pwrLongCnt++;

                    if (g_pwrLongCnt * MAIN_TICK_MS >= g_power_on_long_ms)
                    {
                       /* 功能说明 */
                         /* 功能说明 */
                        Wdt_Init(WdtResetEn, WdtT3s28);
                        Wdt_Feed();
						 					  V_CTR_Enable();
                         TestBoard_1_Enable();
		                    TestBoard_0_SetPower(1);
                        /* Restore PLL before peripheral init */
                        Sysctrl_ClkSourceEnable(SysctrlClkPLL, TRUE);
                        delay1ms(500);   /* PLL + V_CTR stabilization */
                         Wdt_Feed();
                        Flash_WaitCycle(FlashWaitCycle1);
                        Sysctrl_SysClkSwitch(SysctrlClkPLL);
                        SystemCoreClock = Sysctrl_GetHClkFreq();
                        Tim3_M0_Stop();
                        Tim3_M0_ARRSet(0x10000 - 30000);
                        Tim3_M0_Cnt16Set(0x10000 - 30000);
                        Tim3_ClearIntFlag(Tim3UevIrq);
                        Tim3_M0_Run();
                        App_Uart1_Init();
                        App_Uart2_Init();
                        Sysctrl_SetPeripheralGate(SysctrlPeripheralSpi1, TRUE);
                        Sysctrl_SetPeripheralGate(SysctrlPeripheralI2c0, TRUE);
                        Sysctrl_SetPeripheralGate(SysctrlPeripheralBaseTim, TRUE);
                        Sysctrl_SetPeripheralGate(SysctrlPeripheralUart0, TRUE);
#if CLK_DEBUG
    PrintfToUart(M0P_UART2, "[CLK] h=%lu p=%lu\r\n", (unsigned long)Sysctrl_GetHClkFreq(), (unsigned long)Sysctrl_GetPClkFreq());
#endif
                        delay1ms(200);
                        Wdt_Feed();
                        /* 功能说明 */
                        SelfTest_Init();
                        tjc_gui_set_dim(25);
                        delay1ms(100);
                        Wdt_Feed();
                        g_struSys.dim = 30;
                        g_sysState = SYS_STATE_ON;
                        IdleTimeout_ResetBase();
                        /* 从 POWER_OFF 长按开机后，开始新的开机周期。 */
                        g_sensor_fault_popup_shown_this_boot = 0;
                        g_sensor_fault_detection_disabled = 1;
                        g_boot_from_poweroff_charging = 0;

                        /* 功能说明 */
                        g_pwrLongCnt = 0;
                        g_shutdown_pending = 0;
                        g_shutdown_delay_100ms = 0;
                        g_poweroff_key2_locked = 0;

                        /* 唤醒收尾：重新开放唤醒阻塞判断 */
                        wakeup_blocked = 1;
											  
												/* 重新计算寿命到期位图（仅5路） */
												uint8_t mask = 0U;
												for (uint8_t ch = 0; ch < 5; ch++)
											{
												/* 兼容多来源使能位：任一为启用即参与到期提示 */
												if ((g_struParam.struChannel[ch].channelState == 0U) &&
												    (g_sensors[ch].channel_enable == 0U) &&
												    (g_sensors[ch].work_enable == 0U))
												{
														continue;
												}

													if (SensorLife_IsExpired(ch))
													{
															mask |= (1U << ch);   // bit0=CH1, bit1=CH2...
													}
											}

												g_sensor_expired_mask = mask; // bit0~bit4 对应 CH1~CH5
												g_sensor_expired      = (mask != 0U) ? 1U : 0U; // 是否存在到期通道
												g_sensor_life_prompt_shown = 0;
                       gui_page4_reset_prompt_state();
                        /* 回到首页并重新配置，保证提示状态一致 */
                        gui_set_page(0);
											   gui_page0_config();
											 
                    }
                }
                else
                {
                    /* 功能说明 */
                    g_pwrLongCnt = 0;
                }

                /* 功能说明 */
                Wdt_Feed();

                /* 功能说明 */
                continue;
            }

            /* =================================================
             * 功能说明
             * ================================================= */

            /* 功能说明 */
            if (g_sysState == SYS_STATE_ON)
            {
                PowerKey_LongPress_Handle();
            }

            /* 功能说明 */
            Sys_BacklightTimeout_Handle();
            /* 功能说明 */
            if (g_sysState == SYS_STATE_ON)
            {
                pagex_run func;

                if (!GuiPage_IsValid(g_ucPageNum))
                {
                    gui_set_page(4);
                    gui_page4_config();
                    gui_page4_suppress_heavy_refresh_100ms(5u);
                }

                if (!GuiPage_IsValid(g_ucPageNum) || (pageRun[g_ucPageNum] == NULL))
                {
#if WAKE_PATCH_DEBUG
                    PrintfToUart(M0P_UART2, "PG01\r\n");
#endif
                    gui_set_page(4);
                    if (pageConfig[4] != NULL)
                    {
                        pageConfig[4]();
                        gui_page4_suppress_heavy_refresh_100ms(5u);
                    }
                    continue;
                }

                func = pageRun[g_ucPageNum];
                if (g_wake_trace_pending)
                {
                }
                func();
                if (g_wake_trace_pending)
                {
                    if (g_wake_trace_win_100ms)
                    {
                    }
                }
                gui_top_refresh();
                if (g_wake_trace_pending)
                {
                }
                if (g_wake_trace_win_100ms)
                {
                    g_wake_trace_tail_feed_pending = 1;
                }
            }

            if (g_sysState == SYS_STATE_ON)
            {
                if (g_charge_disconnect_popup_pending)
                {
                    u8 back_page = (g_ucPageNum == 28u) ? 4u : g_ucPageNum;
                    gui_request_page28(PAGE28_REQ_CHARGE_DISCONNECTED, back_page);
                    g_charge_disconnect_popup_pending = 0u;
                    ChargePopup15s_Start();
                }

                ChargePopup15s_Tick100ms();
            }

            /* 功能说明 */
            if (g_ucPageNum == 1 || g_ucPageNum == 3 || g_ucPageNum == 10 || g_ucPageNum == 16 || g_ucPageNum == 12 || g_ucPageNum == 25 || g_ucPageNum == 27)
            {
                IdleTimeout_ResetBase();
            }

            /* =================================================
             * 功能说明
             * ================================================= */
            if (g_shutdown_pending)
            {
							  Wdt_Feed();
                /* 功能说明 */
                IdleTimeout_ResetBase();

                #if SHUTDOWN_TRACE_DEBUG
                PrintfToUart(M0P_UART2, "[SHTD] cntdown delay=%u
", (unsigned)g_shutdown_delay_100ms);
#endif
                if (g_shutdown_delay_100ms > 0)
                    g_shutdown_delay_100ms--;
								
                if (g_shutdown_delay_100ms == 0)
                {
                    /* 功能说明 */
                    g_shutdown_pending = 0;
                    #if SHUTDOWN_TRACE_DEBUG
                    PrintfToUart(M0P_UART2, "[SHTD] FIRING shutdown
");
#endif
                    g_sysState = SYS_STATE_POWER_OFF;
                    g_poweroff_key2_locked = 1; /* 杩涘叆鍏虫満鍚庡厛閿侊紝绛夊緟KEY2閲婃斁 */

                    /* 功能说明 */
                    Buzzer_StopBeep();
                    MOTER_ST0P();
                    LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
                    LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
                    AlarmManager_Init();
                    
                    /* 功能说明 */
                    tjc_gui_set_dim(0);
                    g_struSys.dim = 0;
                    App_Uart1_Deinit();
                    g_screenoff_5v_cut = 0;
             
                    /* 功能说明 */
                    g_pwrLongCnt = 0;
                    g_pwrLongHandled = 1;
									 SensorPower_PowerOffHandle();
									 Wdt_Feed();
									delay1ms(500);
                 
									 
									  
                }
            }

            /* =================================================
             * 功能说明
             * ================================================= */
            if (req_screen_on)
            {
                req_screen_on = 0;
                tjc_gui_set_dim(25);
                g_struSys.dim = 30;
                g_sysState = SYS_STATE_ON;
                IdleTimeout_ResetBase();
                g_screenoff_charge_ongoing = 0u;

                /* 功能说明 */
                wakeup_blocked = 1;
            }

            if (req_screen_off)
            {
                req_screen_off = 0;

                if (g_sysState == SYS_STATE_ON)
                {
                    tjc_gui_set_dim(0);
                    g_struSys.dim = 0;
                    g_sysState = SYS_STATE_SCREEN_OFF;
                    wakeup_blocked = 0;
                    g_screenoff_charge_ongoing = g_charge_prompt_active ? 1u : 0u;
                }
            }
        }

        /* 功能说明 */
        if (g_flag_1s)
        {
            g_flag_1s = 0;
                        chg = Charge_GetStateStable();
#if CHARGE_YELLOW_DEBUG
                        {
                            static uint8_t s_last_chg_state_off = 0xFFu;
                            if (s_last_chg_state_off != (uint8_t)chg)
                            {
                                s_last_chg_state_off = (uint8_t)chg;
                                PrintfToUart(CHARGE_YELLOW_UART, "CHSO=%u sys=%u\r\n",
                                             (unsigned)chg,
                                             (unsigned)g_sysState);
                            }
                        }
#endif
                        ChargePrompt_Task(chg);
            if (g_sysState == SYS_STATE_POWER_OFF)
            {
                if (((++g_screenoff_feed_log_div % 10u) == 0u))
                {
                }
                Wdt_Feed();
                if ((g_screenoff_feed_log_div % 10u) == 0u)
                {
                }
                continue;
            }

					   Battery_Empty_Check(); // 功能说明
            if (g_sysState != SYS_STATE_POWER_OFF)
            {

                static uint8_t adc_wait_sec = 0;

                if (!adc_ready_latched)
                {
                    if (Adc_AllChannelReady())
                    {
                        adc_ready_latched = 1;
                        adc_wait_sec = 0;
                    }
                    else
                    {
                        if (++adc_wait_sec >= 5)
                        {
                            adc_ready_latched = 1; // 功能说明
                            adc_wait_sec = 0;
                        }
                        /* 功能说明 */
                    }
                }

                /* 功能说明 */
                Fall_Alarm_1s_Task();
                /* 功能说明 */
                SystemSetting_AutoSaveTime_1s();

                {
                    GasSensor_EtoWarmup_PrimeStartup();

                    uint8_t fault_mask = GasSensor_GetVoltFaultMask();

                    /* 通道5(idx=4)不参与传感器故障上层处理 */
                    fault_mask &= (uint8_t)~(1u << 4);

                    for (uint8_t ch = 0; ch < 5; ch++)
                    {
                        if (GasSensor_EtoShouldSuppressFault(ch))
                        {
                            fault_mask &= (uint8_t)~(1u << ch);
                            channel_warn[ch] = 0u;
                        }
                    }

                    {
                        uint8_t real_fault_any = (fault_mask != 0u) ? 1u : 0u;

                        g_sensor_fault_mask = fault_mask;
#if CHARGE_YELLOW_DEBUG
                    PrintfToUart(CHARGE_YELLOW_UART, "CHF m=%02X any=%u\r\n",
                                 (unsigned)fault_mask,
                                 (unsigned)real_fault_any);
#endif

                    for (uint8_t ch = 0; ch < 5; ch++)
                    {
                        uint8_t old_warn = channel_warn[ch];
                        uint8_t fault_set = (fault_mask & (1U << ch)) ? 1U : 0U;
                        if (g_charge_prompt_active || ChargeUnplugWarnGuard_IsActive())
                        {
                            if (!((old_warn == 0U) && (fault_set != 0U)))
                            {
                                channel_warn[ch] = fault_set;
                            }
                        }
                        else
                        {
                            channel_warn[ch] = fault_set;
                        }
#if CHARGE_YELLOW_DEBUG
                        if ((old_warn == 0U) && (channel_warn[ch] == 1U))
                        {
                            PrintfToUart(CHARGE_YELLOW_UART, "YLF+ ch=%u m=%02X\r\n",
                                         (unsigned)(ch + 1u),
                                         (unsigned)fault_mask);
                        }
                        else if ((old_warn == 1U) && (channel_warn[ch] == 0U))
                        {
                            PrintfToUart(CHARGE_YELLOW_UART, "YLF- ch=%u\r\n",
                                         (unsigned)(ch + 1u));
                        }
#endif
                    }

                        if (real_fault_any && !g_sensor_fault_popup_shown_this_boot)
                        {
                            if (AlarmManager_IsSelfTestActive())
                            {
#if PAGE28_REQ_TRACE_DEBUG
                                PrintfToUart(M0P_UART2,
                                             "[P28REQ] drop sensor_fault from=main reason=selftest mask=0x%02X warn=%u am=%u eto=0x%02X\r\n",
                                             (unsigned)fault_mask,
                                             (unsigned)if_has_channel_warn(),
                                             (unsigned)AlarmManager_GetWarnState(),
                                             (unsigned)EtoWarmup_GetActiveMask());
#endif
                            }
                            else
                            {
                                CALENDAR_T cal;
                                if (if_rtc_get(&cal) != 0)
                                    memset(&cal, 0, sizeof(cal));

                                for (uint8_t ch = 0; ch < 5; ch++)
                                {
                                    if (fault_mask & (1U << ch))
                                    {
                                        Alarm_Push(ch,
                                                   ALARM_TYPE_SENSOR_FAULT,
                                                   (float)GasSensor_GetVoltage_mV(ch),
                                                   cal.year, cal.month, cal.day,
                                                   cal.hour, cal.minute, cal.second);
                                    }
                                }

                                if (!g_charge_prompt_active)
                                {
                                    u8 back_page = (g_ucPageNum == 28) ? 4 : g_ucPageNum;
#if PAGE28_REQ_TRACE_DEBUG
                                    PrintfToUart(M0P_UART2,
                                                 "[P28REQ] sensor_fault from=main mask=0x%02X warn=%u am=%u eto=0x%02X\r\n",
                                                 (unsigned)fault_mask,
                                                 (unsigned)if_has_channel_warn(),
                                                 (unsigned)AlarmManager_GetWarnState(),
                                                 (unsigned)EtoWarmup_GetActiveMask());
#endif
                                    gui_request_page28(PAGE28_REQ_SENSOR_FAULT, back_page);
                                }

                                g_sensor_fault_popup_shown_this_boot = 1;
                            }
                        }
                    }

                    {
                        uint8_t lora_fault_raw = g_lora_selected_runtime ? Lora_IsHealthFault() : 0u;
                        uint8_t lora_fault = 0u;
#if CHARGE_YELLOW_DEBUG
                        PrintfToUart(CHARGE_YELLOW_UART, "CHL raw=%u sel=%u cnt=%u\r\n",
                                     (unsigned)lora_fault_raw,
                                     (unsigned)g_lora_selected_runtime,
                                     (unsigned)g_lora_fault_confirm_cnt);
#endif

                        g_lora_fault_confirm_cnt = lora_fault_raw ? 1u : 0u;
                        lora_fault = lora_fault_raw;

                        {
                            uint8_t sensor_fault_warn4 = (g_sensor_fault_mask & (1u << 4)) ? 1U : 0U;
                            uint8_t old_warn4 = channel_warn[4];
                            channel_warn[4] = (uint8_t)((sensor_fault_warn4 || lora_fault) ? 1U : 0U);
#if CHARGE_YELLOW_DEBUG
                            if ((old_warn4 == 0U) && (channel_warn[4] == 1U))
                            {
                                PrintfToUart(CHARGE_YELLOW_UART, "YLL+ raw=%u cnt=%u\r\n",
                                             (unsigned)lora_fault_raw,
                                             (unsigned)g_lora_fault_confirm_cnt);
                            }
                            else if ((old_warn4 == 1U) && (channel_warn[4] == 0U))
                            {
                                PrintfToUart(CHARGE_YELLOW_UART, "YLL-\r\n");
                            }
#endif
                        }

                        if (lora_fault)
                        {
                            if (!g_lora_fault_last && !g_charge_prompt_active)
                            {
                                if (g_sysState == SYS_STATE_SCREEN_OFF)
                                {
                                    g_screenoff_lora_fault_popup_pending = 1u;
                                    g_screenoff_warn_pending = 1u;
                                }
                                else
                                {
                                    u8 back_page = (g_ucPageNum == 28) ? 4 : g_ucPageNum;
                                    gui_request_page28(PAGE28_REQ_LORA_FAULT, back_page);
                                }
                            }
                        }
                        else
                        {
                            g_screenoff_lora_fault_popup_pending = 0u;
                        }
                        g_lora_fault_last = lora_fault;
                        s_screenoff_lora_fault_last = lora_fault;
                    }

                }
								
								
                /* 功能说明 */
                GasSensor_TwaStel_Update_1s();
                GasSensor_UpdateVFluct10s_All();

                /* 低电报警30秒防抖：power_state连续为1超过30秒才置位 */
                {
                    static uint8_t s_low_power_cnt = 0;
                    uint8_t p = if_get_power_state();
                    if (p == 1)
                    {
                        if (s_low_power_cnt < 30u)
                            s_low_power_cnt++;
                        g_low_power_debounced = (s_low_power_cnt >= 30u) ? 1u : 0u;
                    }
                    else
                    {
                        s_low_power_cnt = 0u;
                        g_low_power_debounced = 0u;
                    }
#if BATTERY_DISCHARGE_LOG_ENABLE
                    s_batlog_low_debounce = s_low_power_cnt;
#endif
                }

                /* 功能说明 */
                AlarmManager_Tick1s();
                {
                    uint8_t fall_popup_now = AlarmManager_IsFallRed();
                    if (fall_popup_now && !g_fall_popup_last)
                    {
                        if (g_sysState == SYS_STATE_SCREEN_OFF)
                        {
                            g_fall_popup_pending = 1u;
                            g_screenoff_warn_pending = 1u;
                        }
                        else if (!g_charge_prompt_active)
                        {
                            u8 back_page = (g_ucPageNum == 28u) ? 4u : g_ucPageNum;
                            gui_request_page28(PAGE28_REQ_FALL_ALARM, back_page);
                        }
                    }
                    g_fall_popup_last = fall_popup_now;
                }
            }

#if BATTERY_DISCHARGE_LOG_ENABLE
        /* 放电续航日志：每秒记录一次电池关键状态 */
        {
            s_batlog_seconds++;

            /* 复用 Battery_Empty_Check 的电压读数方式 */
            float raw_snap;
            __disable_irq();
            raw_snap = g_sensors[5].raw;
            __enable_irq();

            uint32_t mv = 0;
            if (raw_snap >= 0.0f && raw_snap <= 4095.0f)
            {
                mv = (uint32_t)(raw_snap * 0.000805664f * 2.0f * 1000.0f);
            }

            uint8_t p = if_get_power_state();
            uint8_t low_raw = (p == 1) ? 1u : 0u;

            /* 事件：low_raw 变化 */
            if (low_raw != s_batlog_last_raw)
            {
                s_batlog_last_raw = low_raw;
                if (low_raw)
                    PrintfToUart(M0P_UART2, "[BAT_EVT] LOW_RAW_START t=%lus mv=%u state=%u\r\n",
                                 (unsigned long)s_batlog_seconds, (unsigned)mv, (unsigned)p);
                else
                    PrintfToUart(M0P_UART2, "[BAT_EVT] LOW_RAW_RECOVER t=%lus mv=%u state=%u\r\n",
                                 (unsigned long)s_batlog_seconds, (unsigned)mv, (unsigned)p);
            }

            /* 事件：低电报警状态变化 */
            {
                uint8_t low_alarm = g_low_power_debounced;
                if (low_alarm != s_batlog_last_alarm)
                {
                    s_batlog_last_alarm = low_alarm;
                    if (low_alarm)
                        PrintfToUart(M0P_UART2, "[BAT_EVT] LOW_ALARM_ON t=%lus mv=%u state=%u\r\n",
                                     (unsigned long)s_batlog_seconds, (unsigned)mv, (unsigned)p);
                    else
                        PrintfToUart(M0P_UART2, "[BAT_EVT] LOW_ALARM_OFF t=%lus mv=%u state=%u\r\n",
                                     (unsigned long)s_batlog_seconds, (unsigned)mv, (unsigned)p);
                }
            }

            /* 每5秒日志 */
            if (s_batlog_div5 == 0)
            {
                PrintfToUart(M0P_UART2, "[BATLOG] t=%lus mv=%u state=%u low_raw=%u low_debounce=%u low_alarm=%u empty_cnt=%u\r\n",
                             (unsigned long)s_batlog_seconds, (unsigned)mv, (unsigned)p,
                             (unsigned)low_raw,
                             (unsigned)s_batlog_low_debounce,
                             (unsigned)g_low_power_debounced,
                             (unsigned)s_batlog_empty_cnt);
            }
            if (++s_batlog_div5 >= 5)
                s_batlog_div5 = 0;
        }
#endif
        }
        /* ?? */
        if (g_wake_trace_pending)
        {
        }
        Wdt_Feed();

        if (g_wake_trace_tail_feed_pending)
        {
            g_wake_trace_tail_feed_pending = 0;
            g_wake_trace_wd3_top_once = 1;
        }
        if (g_wake_trace_pending)
        {
            g_wake_trace_win_100ms = 12;
            g_wake_trace_round_100ms = 0;
            g_wake_trace_pending = 0;
            g_wake_trace_loop_top_once = 1;
    g_wake_trace_bf_100if_once = 1;
    g_wake_trace_100if_hit_once = 1;
    g_wake_trace_100if_miss_once = 1;
        }
        if (g_wake_trace_win_100ms)
        {
            g_wake_trace_win_100ms--;
        }
    }
}

static void ChargePrompt_Task(charge_state_t st)
{
    static uint8_t last_cable = 0;
    static uint8_t last_full = 0xFFu;
    static uint8_t forced_wake = 0;
    static uint8_t testboard_prev_power = 0;
    static uint8_t testboard_0_overridden_by_charge = 0;

    uint8_t cable_present = (st != CHARGE_STATE_UNKNOWN) ? 1 : 0;
    uint8_t full = (st == CHARGE_STATE_FULL) ? 1 : 0;

#if SHUTDOWN_TRACE_DEBUG
    PrintfToUart(M0P_UART2, "[SHTD] ChargePrompt_Task st=%u cable=%u full=%u last_cable=%u last_full=%u page=%u sys=%u boot=%u
",
                 (unsigned)st,
                 (unsigned)cable_present,
                 (unsigned)full,
                 (unsigned)last_cable,
                 (unsigned)last_full,
                 (unsigned)g_ucPageNum,
                 (unsigned)g_sysState,
                 (unsigned)g_boot_from_poweroff_charging);
#endif

#if CHARGE_YELLOW_DEBUG
    PrintfToUart(CHARGE_YELLOW_UART, "CHDBG st=%u c=%u f=%u lc=%u lf=%u sys=%u\r\n",
                 (unsigned)st,
                 (unsigned)cable_present,
                 (unsigned)full,
                 (unsigned)last_cable,
                 (unsigned)last_full,
                 (unsigned)g_sysState);
#endif

#if CHARGE_POPUP_DEBUG
    static uint8_t s_last_log_cable = 0xFFu;
    static uint8_t s_last_log_full = 0xFFu;
    if ((s_last_log_cable != cable_present) || (s_last_log_full != full))
    {
        PrintfToUart(M0P_UART2, "[ChargePopup] state st=%u cable=%u full=%u sys=%u page=%u\r\n",
                     (unsigned)st,
                     (unsigned)cable_present,
                     (unsigned)full,
                     (unsigned)g_sysState,
                     (unsigned)g_ucPageNum);
        s_last_log_cable = cable_present;
        s_last_log_full = full;
    }
#endif

    g_charge_prompt_active = cable_present;
    g_charge_full = full;

    /* 功能说明 */
    if (cable_present)
    {
        if (!last_cable)
        {
            g_shutdown_pending = 0;
            g_shutdown_delay_100ms = 0;
            IdleTimeout_ResetBase();
#if CHARGE_YELLOW_DEBUG
            PrintfToUart(CHARGE_YELLOW_UART, "CHP+ st=%u full=%u sys=%u\r\n",
                         (unsigned)st,
                         (unsigned)full,
                         (unsigned)g_sysState);
#endif

            forced_wake = (g_sysState == SYS_STATE_POWER_OFF) ? 1 : 0;
            if (forced_wake)
            {
                g_boot_from_poweroff_charging = 1u;
#if CHARGE_POPUP_DEBUG
                PrintfToUart(M0P_UART2, "[ChargePopup] poweroff charging detected\r\n");
#endif
            }

// 功能说明
//                g_testboard_power_on,
//                g_sysState,
//                forced_wake);

            /* 功能说明 */
            testboard_prev_power = g_testboard_power_on;

//                testboard_prev_power);

            /* 功能说明 */
            TestBoard_0_SetPower(0);
            testboard_0_overridden_by_charge = 1;

//                g_testboard_power_on);
        }

        V_CTR_Enable();
        Restore5VAfterScreenPowerCut();

        /* 关机充电首次拉起时，确保串口屏UART链路已恢复，
           否则会出现“page=28但文本未显示”。 */
        /* 充电触发开机时，串口屏初始化放到开机时序中统一执行 */

        if (!last_cable)
        {
            if (g_sysState != SYS_STATE_ON || g_struSys.dim == 0)
            {

                tjc_gui_set_dim(25);
                g_struSys.dim = 30;
                g_sysState = SYS_STATE_ON;
                wakeup_blocked = 1;
            }
        }

        AlarmManager_SetSuppressed(1);

        /* 新需求：关机插充电时直接走开机流程，不停留在充电弹窗。 */
        if (forced_wake && !last_cable)
        {
            Wdt_Init(WdtResetEn, WdtT3s28);
            Wdt_Feed();
            V_CTR_Enable();
            /* 充电触发开机流程时，传感器电源保持既有策略：
               CE0默认关闭，CE1按气体类型策略处理，避免充电时CE0被强拉高。 */
            SensorPower_PowerOffHandle();
            Sysctrl_ClkSourceEnable(SysctrlClkPLL, TRUE);
            delay1ms(500);   /* PLL + V_CTR stabilization */
            Wdt_Feed();
            Flash_WaitCycle(FlashWaitCycle1);
            Sysctrl_SysClkSwitch(SysctrlClkPLL);
            SystemCoreClock = Sysctrl_GetHClkFreq();
            Tim3_M0_Stop();
            Tim3_M0_ARRSet(0x10000 - 30000);
            Tim3_M0_Cnt16Set(0x10000 - 30000);
            Tim3_ClearIntFlag(Tim3UevIrq);
            Tim3_M0_Run();
            App_Uart1_Init();
            App_Uart2_Init();
            Sysctrl_SetPeripheralGate(SysctrlPeripheralSpi1, TRUE);
            Sysctrl_SetPeripheralGate(SysctrlPeripheralI2c0, TRUE);
            Sysctrl_SetPeripheralGate(SysctrlPeripheralBaseTim, TRUE);
            Sysctrl_SetPeripheralGate(SysctrlPeripheralUart0, TRUE);
            delay1ms(200);
            Wdt_Feed();
            SelfTest_Init();
            tjc_gui_set_dim(25);
            delay1ms(100);
            Wdt_Feed();
            g_struSys.dim = 30;
            g_sysState = SYS_STATE_ON;
            g_sensor_fault_popup_shown_this_boot = 0;
            g_sensor_fault_detection_disabled = 1;
            g_sensor_life_prompt_shown = 0U;
            gui_page4_reset_prompt_state();
            g_pwrLongCnt = 0;
            g_shutdown_pending = 0;
            g_shutdown_delay_100ms = 0;
            g_poweroff_key2_locked = 0;
            wakeup_blocked = 1;
            gui_set_page(0);
            gui_page0_config();
            IdleTimeout_ResetBase();

            /* 已转入正常开机流程，不再按“关机充电强制唤醒”回关机。 */
            forced_wake = 0;
            g_charge_disconnect_popup_pending = 0u;
            ChargePopup15s_Stop();
        }
        else if (!last_cable || g_ucPageNum != 28)
        {
            Wdt_Feed();
            gui_page28_clear_apply_cache();
            gui_request_page28(PAGE28_REQ_CHARGE, full);
            Wdt_Feed();
            ChargePopup15s_Start();
#if CHARGE_POPUP_DEBUG
            PrintfToUart(M0P_UART2, "[ChargePopup] show charging popup full=%u\r\n", (unsigned)full);
#endif
        }
        else if (last_full != full)
        {
            if (g_boot_from_poweroff_charging && (g_sysState == SYS_STATE_ON))
            {
                /* 功能说明 */
                gui_page28_clear_apply_cache();
                gui_request_page28(PAGE28_REQ_CHARGE, 1u);
                g_shutdown_pending = 1;
                g_shutdown_delay_100ms = 20;
#if SHUTDOWN_TRACE_DEBUG
                PrintfToUart(M0P_UART2, "[SHTD] FULL: set pending=1 delay=20 boot=%u sys=%u\r\n",
                             (unsigned)g_boot_from_poweroff_charging,
                             (unsigned)g_sysState);
#endif
            }
            else
            {
                IdleTimeout_ResetBase();
                if (g_struSys.dim == 0)
                {
                    tjc_gui_set_dim(25);
                    g_struSys.dim = 30;
                    if (g_sysState == SYS_STATE_SCREEN_OFF)
                        g_sysState = SYS_STATE_ON;
                }
                Wdt_Feed();
                gui_page28_clear_apply_cache();
                gui_request_page28(PAGE28_REQ_CHARGE, full);
                Wdt_Feed();
                ChargePopup15s_Start();
            }
        }
        /* 冗余触发：当 last_cable=1 && page=28 && last_full==full 时，上述
         * if-else 链没有任何分支会执行。此处独立检查确保强制开机充满场景下
         * 持续发起关机，不依赖 last_full 变化检测。 */
        if (g_boot_from_poweroff_charging && full && (g_sysState == SYS_STATE_ON) && !g_shutdown_pending)
        {
            g_shutdown_pending = 1;
            g_shutdown_delay_100ms = 20;
        }
        last_full = full;
        last_cable = 1;
        return;
    }

    /* 功能说明 */

    g_charge_prompt_active = 0;
    g_charge_full = 0;


    if (last_cable)
    {
#if CHARGE_YELLOW_DEBUG
        PrintfToUart(CHARGE_YELLOW_UART, "CHP- st=%u sys=%u tb=%u\r\n",
                     (unsigned)st,
                     (unsigned)g_sysState,
                     (unsigned)g_testboard_power_on);
#endif
        ChargeUnplugWarnGuard_Start(20u);

//            g_testboard_power_on,
//            testboard_prev_power,
//            testboard_0_overridden_by_charge);

        AlarmManager_SetSuppressed(0);
#if CHARGE_YELLOW_DEBUG
        PrintfToUart(CHARGE_YELLOW_UART, "CHS0\r\n");
#endif

        /* 功能说明 */
        if (testboard_0_overridden_by_charge)
        {
            TestBoard_0_SetPower(testboard_prev_power);
#if CHARGE_YELLOW_DEBUG
            PrintfToUart(CHARGE_YELLOW_UART, "CHTB=%u\r\n",
                         (unsigned)testboard_prev_power);
#endif

//                testboard_prev_power,
//                g_testboard_power_on);

            testboard_0_overridden_by_charge = 0;
        }

        /* 功能说明 */
        if (forced_wake)
        {

            Buzzer_StopBeep();
            MOTER_ST0P();
            LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
            LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
            AlarmManager_Init();

            tjc_gui_set_dim(0);
            g_struSys.dim = 0;
            App_Uart1_Deinit();
            SensorPower_PowerOffHandle();
            V_CTR_Disable();
            #if SHUTDOWN_TRACE_DEBUG
                    PrintfToUart(M0P_UART2, "[SHTD] FIRING shutdown
");
#endif
                    g_sysState = SYS_STATE_POWER_OFF;
            g_poweroff_key2_locked = 1;
            Wdt_Feed();

            g_pwrLongCnt = 0;
            g_pwrLongHandled = 1;
            forced_wake = 0;
            g_boot_from_poweroff_charging = 0u;
            g_charge_disconnect_popup_pending = 0u;
            ChargePopup15s_Stop();
        }
        else
        {
            if (g_boot_from_poweroff_charging && (g_sysState != SYS_STATE_POWER_OFF))
            {
                /* 由关机充电触发开机：拔掉充电器后回到关机态 */
                Buzzer_StopBeep();
                MOTER_ST0P();
                LedPWM_SetMode(&g_ledR, LED_MODE_OFF);
                LedPWM_SetMode(&g_ledY, LED_MODE_OFF);
                AlarmManager_Init();

                tjc_gui_set_dim(0);
                g_struSys.dim = 0;
                App_Uart1_Deinit();
                SensorPower_PowerOffHandle();
                V_CTR_Disable();
                #if SHUTDOWN_TRACE_DEBUG
                    PrintfToUart(M0P_UART2, "[SHTD] FIRING shutdown
");
#endif
                    g_sysState = SYS_STATE_POWER_OFF;
                g_poweroff_key2_locked = 1;
                Wdt_Feed();

                g_pwrLongCnt = 0;
                g_pwrLongHandled = 1;
                g_boot_from_poweroff_charging = 0u;
                g_charge_disconnect_popup_pending = 0u;
                ChargePopup15s_Stop();
                last_cable = 0;
                last_full = 0xFFu;
                forced_wake = 0;
                return;
            }


            if (g_ucPageNum == 28)
            {
                gui_set_page(4);
                gui_page4_config();
            }

            if (g_boot_from_poweroff_charging && (g_sysState == SYS_STATE_ON))
            {
                g_charge_disconnect_popup_pending = 1u;
#if CHARGE_POPUP_DEBUG
                PrintfToUart(M0P_UART2, "[ChargePopup] charger removed, popup pending\r\n");
#endif
            }
            g_boot_from_poweroff_charging = 0u;
            ChargePopup15s_Stop();
        }
    }

    last_cable = 0;
    last_full = 0xFFu;
    forced_wake = 0;
}


static void Battery_Empty_Check(void)
{
    static uint8_t low_cnt = 0;
    float raw_snapshot;
    float battery_voltage;

    /* 功能说明 */
    if (g_sysState != SYS_STATE_ON)
        return;

    /* 功能说明 */
    if (g_shutdown_pending)
        return;

    /* 功能说明 */
    if (!adc_ready_latched)
        return;

    /* 功能说明 */
    if (g_charge_prompt_active)
        return;

    __disable_irq();
    raw_snapshot = g_sensors[5].raw;
    __enable_irq();

    if (raw_snapshot < 0.0f || raw_snapshot > 4095.0f)
    {
        low_cnt = 0;
        return;
    }

    battery_voltage = raw_snapshot * 0.000805664f * 2.0f;

    /* 功能说明 */
    if (battery_voltage < 3.50f)
    {
        if (low_cnt < 3)
            low_cnt++;

        if (low_cnt >= 3)
        {
#if BATTERY_DISCHARGE_LOG_ENABLE
            s_batlog_empty_cnt = low_cnt;
            {
                uint32_t mv = (uint32_t)(raw_snapshot * 0.000805664f * 2.0f * 1000.0f);
                PrintfToUart(M0P_UART2, "[BAT_EVT] EMPTY_SHUTDOWN t=%lus mv=%u empty_cnt=%u\r\n",
                             (unsigned long)s_batlog_seconds, (unsigned)mv, (unsigned)low_cnt);
            }
#endif
            /* 功能说明 */
            gui_set_page(26);
            gui_page26_config();

            g_shutdown_pending = 1;
            g_shutdown_delay_100ms = 20;

            low_cnt = 0;
        }
    }
    else
    {
        low_cnt = 0;
    }
#if BATTERY_DISCHARGE_LOG_ENABLE
    s_batlog_empty_cnt = low_cnt;
#endif
}
/* ============================================================
 * 功能说明
 * ============================================================ */
static uint8_t IsUserActive(void)
{
    return
        bsp_key1_get() || // 功能说明
        // 功能说明
        bsp_key3_get() || // 功能说明
        mid_key_long_state_1() || // 功能说明
        // 功能说明
        mid_key_long_state_3(); // 功能说明
}

/* ============================================================
 * ????????
 * ============================================================ */
static void Sys_BacklightTimeout_Handle(void)
{    /* ????ON????? */
    if (g_sysState != SYS_STATE_ON)
        return;

    /* 充电时正常走背光超时（与不充电行为一致），息屏后不会因持续充电立即唤醒 */
    /* ?????????????? */
    if (g_struParam.backLightTime == 0)
        return;
    /* ??3/10????????*/
    if (g_ucPageNum == 1 || g_ucPageNum == 3 || g_ucPageNum == 10 || g_ucPageNum == 12 || g_ucPageNum == 16 || g_ucPageNum == 25 || g_ucPageNum == 27)
    {
        IdleTimeout_ResetBase();
        return;
    }

    /* ???????????? */
    if (IsUserActive())
    {
        IdleTimeout_ResetBase();
        return;
    }

    /* ?????/?????? */
    if ((AlarmManager_GetWarnState() >= 2u) || if_has_channel_warn_except_lora_mirror())
    {
        IdleTimeout_ResetBase();
        return;
    }

    if (g_idleTicks_100ms < 0xFFFFu)
    {
        g_idleTicks_100ms++;
    }    /* ??????????????*/
    if (g_idleTicks_100ms >= ((uint16_t)g_struParam.backLightTime * 10u))
    {
#if TJC_USE_SLEEP_INSTEAD_OF_5V_CUT
        Screen_EnterTjcSleep();
        IdleTimeout_ResetBase();
#else
        tjc_gui_set_dim(0);
        g_struSys.dim = 0;
        g_sysState = SYS_STATE_SCREEN_OFF;
        IdleTimeout_ResetBase();

        if (IsBacklightPowerCutMode())
        {
            App_Uart1_Deinit();
            V_CTR_Disable();
            g_screenoff_5v_cut = 1;
        }
        else
        {
            g_screenoff_5v_cut = 0;
        }
#endif
    }
}
/* ============================================================
 * ????????
 * ============================================================ */
static void PowerKey_LongPress_Handle(void)
{
    /* 功能说明 */
    uint8_t any_key_pressed = bsp_key2_get();

    /* 功能说明 */
    uint16_t target_long_ms =
        (g_sysState == SYS_STATE_ON) ?
        g_power_off_long_ms : // 功能说明
        g_power_on_long_ms; // 功能说明

    if (any_key_pressed)
    {
        if (g_pwrLongCnt < 0xFFFF)
            g_pwrLongCnt++;

        /* 功能说明 */
        if (!g_pwrLongHandled &&
            g_pwrLongCnt * MAIN_TICK_MS >= target_long_ms)
        {
            g_pwrLongHandled = 1;

            /* 功能说明 */
            if (g_sysState == SYS_STATE_ON)
            {
                gui_set_page(26);
                gui_page26_config();

                g_shutdown_pending = 1;
                g_shutdown_delay_100ms = 20; // 功能说明

                g_pwrLongCnt = 0;
                g_pwrLongHandled = 1; // 功能说明
            }
            else
            {
                /* 功能说明 */
                req_screen_on = 1;
            }
        }
    }
    else
    {
        /* 功能说明 */
        g_pwrLongCnt = 0;
        g_pwrLongHandled = 0;
    }
}
