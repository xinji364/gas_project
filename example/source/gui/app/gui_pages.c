#include "gui_pages.h"
#include "self_test.h"
#include "mid_key.h"
#include "adc_gase.h"
#include "interface.h"
#include "alarm_manager.h"
#ifndef PAGE28_REQ_TRACE_DEBUG
#define PAGE28_REQ_TRACE_DEBUG 0
#endif
#define PAGE28_DEBUG 0

volatile u8 g_ucPageNum = 0;
volatile s8 ucItemSelect = 0;

volatile u8 g_ucFactoryResetFromPage = 5;

volatile u8 g_ucAlarmEntry = ALARM_ENTRY_NORMAL;
volatile u8 g_ucAlarmDeleteAction = ALARM_DELETE_NONE;
volatile u32 g_uiAlarmDeleteOrder = 0;

static page28_request_t s_page28_pending_mode = PAGE28_REQ_NONE;
static u8 s_page28_pending_arg = 0;
static uint16_t s_page28_lora_rx_id = 0;
static uint8_t s_page28_lora_rx_type = 0;
static uint8_t s_page28_lora_rx_cnt = 0;

extern volatile uint8_t g_sensor_fault_mask;

#define PAGE28_RETURN_CURRENT 0xFFu

static u8 s_page1_cfg_page = 0u;
static u8 s_page2_cfg_page = 0u;
static u8 s_page11_cfg_page = 5u;
static u8 s_page12_cfg_page = 5u;
static u8 s_page16_cfg_page = 5u;
static u8 s_page30_cfg_page = 5u;
static u8 s_page27_cfg_page = 4u;
static u8 s_page27_cfg_item = 0u;

static u8 s_page1_cfg_valid = 0u;
static u8 s_page2_cfg_valid = 0u;
static u8 s_page11_cfg_valid = 0u;
static u8 s_page12_cfg_valid = 0u;
static u8 s_page16_cfg_valid = 0u;
static u8 s_page30_cfg_valid = 0u;
static u8 s_page27_cfg_valid = 0u;

static uint8_t gui_page28_get_eto_active_mask(void)
{
    return EtoWarmup_GetActiveMask();
}

static void gui_page28_trace_request(page28_request_t mode, u8 arg)
{
#if PAGE28_REQ_TRACE_DEBUG
    PrintfToUart(M0P_UART2,
                 "[P28REQ] req=%u back=%u src=gui_request_page28 mask=0x%02X warn=%u am=%u eto=0x%02X self=%u\r\n",
                 (unsigned)mode,
                 (unsigned)arg,
                 (unsigned)g_sensor_fault_mask,
                 (unsigned)if_has_channel_warn(),
                 (unsigned)AlarmManager_GetWarnState(),
                 (unsigned)gui_page28_get_eto_active_mask(),
                 (unsigned)AlarmManager_IsSelfTestActive());
#else
    (void)mode;
    (void)arg;
#endif
}

GuiKeyEvent_t Gui_Key_Arbitrate(uint8_t k1_evt, uint8_t k2_evt, uint8_t k3_evt)
{
    if (k2_evt)
        return GUI_KEY_MID;
    if (k1_evt)
        return GUI_KEY_LEFT;
    if (k3_evt)
        return GUI_KEY_RIGHT;
    return GUI_KEY_NONE;
}

GuiKeyEvent_t Gui_Key_ReadArbitrated(void)
{
    return Gui_Key_Arbitrate(mid_key_read_1(), mid_key_read_2(), mid_key_read_3());
}

/* pageConfig[] uses void (*)(void), so parameterized page config functions
 * must be adapted via wrappers to avoid undefined behavior. */
void gui_page1_config_cached(u8 page)
{
    s_page1_cfg_page = page;
    s_page1_cfg_valid = 1u;
    gui_page1_config(page);
}

void gui_page2_config_cached(u8 page)
{
    s_page2_cfg_page = page;
    s_page2_cfg_valid = 1u;
    gui_page2_config(page);
}

void gui_page11_config_cached(u8 page)
{
    s_page11_cfg_page = page;
    s_page11_cfg_valid = 1u;
    gui_page11_config(page);
}

void gui_page12_config_cached(u8 page)
{
    s_page12_cfg_page = page;
    s_page12_cfg_valid = 1u;
    gui_page12_config(page);
}

void gui_page16_config_cached(u8 page)
{
    s_page16_cfg_page = page;
    s_page16_cfg_valid = 1u;
    gui_page16_config(page);
}

void gui_page27_config_cached(u8 page, u8 ItemId)
{
    s_page27_cfg_page = page;
    s_page27_cfg_item = ItemId;
    s_page27_cfg_valid = 1u;
    gui_page27_config(page, ItemId);
}

void gui_page30_config_cached(u8 page)
{
    s_page30_cfg_page = page;
    s_page30_cfg_valid = 1u;
    gui_page30_config(page);
}

static void gui_page1_config_wrap(void)  { gui_page1_config(s_page1_cfg_valid ? s_page1_cfg_page : 0u); }
static void gui_page2_config_wrap(void)  { gui_page2_config(s_page2_cfg_valid ? s_page2_cfg_page : 0u); }
static void gui_page11_config_wrap(void) { gui_page11_config(s_page11_cfg_valid ? s_page11_cfg_page : 5u); }
static void gui_page12_config_wrap(void) { gui_page12_config(s_page12_cfg_valid ? s_page12_cfg_page : 5u); }
static void gui_page16_config_wrap(void) { gui_page16_config(s_page16_cfg_valid ? s_page16_cfg_page : 5u); }
static void gui_page25_config_wrap(void) { gui_page25_config(0u); }
static void gui_page27_config_wrap(void) { gui_page27_config(s_page27_cfg_valid ? s_page27_cfg_page : 4u, s_page27_cfg_valid ? s_page27_cfg_item : 0u); }
static void gui_page30_config_wrap(void) { gui_page30_config(s_page30_cfg_valid ? s_page30_cfg_page : 5u); }

const pagex_config pageConfig[] =
    {
        gui_page0_config,
        gui_page1_config_wrap,
        gui_page2_config_wrap,
        gui_page3_config,
        gui_page4_config,
        gui_page5_config,
        gui_page6_config,
        gui_page7_config,
        gui_page8_config,
        gui_page9_config,
        gui_page10_config,
        gui_page11_config_wrap,
        gui_page12_config_wrap,
        gui_page13_config,
        gui_page14_config,
        gui_page15_config,
        gui_page16_config_wrap,
        gui_page17_config,
        gui_page18_config,
        gui_page19_config,
        gui_page20_config,
        gui_page21_config,
        gui_page22_config,
        gui_page23_config,
        gui_page24_config,
        gui_page25_config_wrap,
        gui_page26_config,
        gui_page27_config_wrap,
        gui_page28_config,
        gui_page29_config,
        gui_page30_config_wrap,
};

const pagex_run pageRun[] =
    {
        gui_page0_run,
        gui_page1_run,
        gui_page2_run,
        gui_page3_run,
        gui_page4_run,
        gui_page5_run,
        gui_page6_run,
        gui_page7_run,
        gui_page8_run,
        gui_page9_run,
        gui_page10_run,
        gui_page11_run,
        gui_page12_run,
        gui_page13_run,
        gui_page14_run,
        gui_page15_run,
        gui_page16_run,
        gui_page17_run,
        gui_page18_run,
        gui_page19_run,
        gui_page20_run,
        gui_page21_run,
        gui_page22_run,
        gui_page23_run,
        gui_page24_run,
        gui_page25_run,
        gui_page26_run,
        gui_page27_run,
        gui_page28_run,
        gui_page29_run,
        gui_page30_run,
};

int gui_get_page(void)
{
    return g_ucPageNum;
}

static u8 gui_is_password_flow_active(void)
{
    return (u8)((g_ucPageNum == 25u) || (g_ucPageNum == 27u));
}

static u8 gui_resolve_page28_return_page(u8 arg)
{
    if ((arg == PAGE28_RETURN_CURRENT) || (arg == 25u) || (arg == 27u))
    {
        if ((g_ucPageNum <= 30u) && (g_ucPageNum != 28u) && !gui_is_password_flow_active())
            return g_ucPageNum;

        return 4u;
    }

    return (arg <= 30u) ? arg : 4u;
}

u8 Gui_IsPage28Allowed(void)
{
    return gui_is_password_flow_active() ? 0u : 1u;
}

static void gui_show_page28(page28_request_t mode, u8 arg)
{
#if PAGE28_DEBUG
    PrintfToUart(M0P_UART2, "[Page28] show mode=%u arg=%u cur=%u\r\n",
                 (unsigned)mode, (unsigned)arg, (unsigned)g_ucPageNum);
#endif
    if (g_ucPageNum != 28u)
    {
        gui_set_page(28);
    }

    switch (mode)
    {
    case PAGE28_REQ_CHARGE:
        gui_page28_config_charge(arg);
        break;
    case PAGE28_REQ_CHARGE_DISCONNECTED:
        gui_page28_config_charge_disconnected(gui_resolve_page28_return_page(arg));
        break;
    case PAGE28_REQ_SENSOR_FAULT:
        gui_page28_config_fault(gui_resolve_page28_return_page(arg));
        break;
    case PAGE28_REQ_LORA_FAULT:
        gui_page28_config_lora_fault(gui_resolve_page28_return_page(arg));
        break;
    case PAGE28_REQ_LORA_RX_ALARM:
        gui_page28_config_lora_rx_alarm(s_page28_lora_rx_id,
                                        s_page28_lora_rx_type,
                                        s_page28_lora_rx_cnt,
                                        gui_resolve_page28_return_page(arg));
        break;
    case PAGE28_REQ_LOCAL_NODE_ID:
        gui_page28_config_local_node_id(gui_resolve_page28_return_page(arg));
        break;
    case PAGE28_REQ_FALL_ALARM:
        gui_page28_config_fall_alarm(gui_resolve_page28_return_page(arg));
        break;
    case PAGE28_REQ_SENSOR_LIFE:
    default:
        gui_page28_config();
        break;
    }
}

void gui_request_page28(page28_request_t mode, u8 arg)
{
    gui_page28_trace_request(mode, arg);
    /* 关机/息屏充电提示必须能立刻弹出，不能被密码流程页面拦截成pending。 */
    if ((mode == PAGE28_REQ_CHARGE) || (mode == PAGE28_REQ_CHARGE_DISCONNECTED))
    {
        gui_show_page28(mode, arg);
        return;
    }

    if (mode == PAGE28_REQ_SENSOR_FAULT)
    {
        if (AlarmManager_IsSelfTestActive())
        {
#if PAGE28_REQ_TRACE_DEBUG
            PrintfToUart(M0P_UART2,
                         "[P28REQ] drop req=%u back=%u reason=selftest eto=0x%02X\r\n",
                         (unsigned)mode,
                         (unsigned)arg,
                         (unsigned)gui_page28_get_eto_active_mask());
#endif
            return;
        }

        if (g_sensor_fault_mask == 0u)
        {
#if PAGE28_REQ_TRACE_DEBUG
            PrintfToUart(M0P_UART2,
                         "[P28REQ] drop req=%u back=%u reason=empty_real_fault_mask eto=0x%02X\r\n",
                         (unsigned)mode,
                         (unsigned)arg,
                         (unsigned)gui_page28_get_eto_active_mask());
#endif
            return;
        }
    }

    if (Gui_IsWakeGuardActive())
    {
        if ((mode == PAGE28_REQ_SENSOR_FAULT) || (mode == PAGE28_REQ_LORA_FAULT))
        {
            s_page28_pending_arg = PAGE28_RETURN_CURRENT;
        }
        else
        {
            s_page28_pending_arg = arg;
        }
        s_page28_pending_mode = mode;
        return;
    }

    if (!Gui_IsPage28Allowed())
    {
        if ((mode == PAGE28_REQ_SENSOR_FAULT) || (mode == PAGE28_REQ_LORA_FAULT))
        {
            s_page28_pending_arg = PAGE28_RETURN_CURRENT;
        }
        else
        {
            s_page28_pending_arg = arg;
        }
        s_page28_pending_mode = mode;
        return;
    }

    gui_show_page28(mode, arg);
}

void gui_request_page28_lora_rx_alarm(uint16_t node_id, uint8_t alarm_type, uint8_t cnt, u8 return_page)
{
    s_page28_lora_rx_id = node_id;
    s_page28_lora_rx_type = alarm_type;
    s_page28_lora_rx_cnt = cnt;
    gui_request_page28(PAGE28_REQ_LORA_RX_ALARM, return_page);
}

void gui_try_show_page28_pending(void)
{
    page28_request_t mode;
    u8 arg;

    if (Gui_IsWakeGuardActive())
        return;

    if (!Gui_IsPage28Allowed())
        return;

    if (s_page28_pending_mode == PAGE28_REQ_NONE)
        return;

    if ((s_page28_pending_mode == PAGE28_REQ_SENSOR_FAULT) && (g_sensor_fault_mask == 0u))
    {
#if PAGE28_REQ_TRACE_DEBUG
        PrintfToUart(M0P_UART2,
                     "[P28REQ] clear pending sensor_fault reason=empty_real_fault_mask eto=0x%02X\r\n",
                     (unsigned)gui_page28_get_eto_active_mask());
#endif
        s_page28_pending_mode = PAGE28_REQ_NONE;
        s_page28_pending_arg = 0;
        return;
    }

    if ((s_page28_pending_mode == PAGE28_REQ_SENSOR_FAULT) && AlarmManager_IsSelfTestActive())
    {
#if PAGE28_REQ_TRACE_DEBUG
        PrintfToUart(M0P_UART2,
                     "[P28REQ] clear pending sensor_fault reason=selftest eto=0x%02X\r\n",
                     (unsigned)gui_page28_get_eto_active_mask());
#endif
        s_page28_pending_mode = PAGE28_REQ_NONE;
        s_page28_pending_arg = 0;
        return;
    }

    mode = s_page28_pending_mode;
    arg = s_page28_pending_arg;

    s_page28_pending_mode = PAGE28_REQ_NONE;
    s_page28_pending_arg = 0;

    gui_show_page28(mode, arg);
}

void gui_set_page(int pageId)
{
    if (pageId < 0 || pageId > 30) // 功能说明
        return;

    if (g_ucPageNum == 1 && pageId != 1)
    {
        SelfTest_Stop();
    }

    g_ucPageNum = (u8)pageId;
    tjc_gui_set_page((u8)pageId);
}
