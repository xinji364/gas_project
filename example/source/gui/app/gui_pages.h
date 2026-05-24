#ifndef __GUI_PAGES_H
#define __GUI_PAGES_H

#include "misc_includes.h"
#include "tjc_gui_includes.h"

extern volatile u8 g_ucPageNum;
extern volatile s8 ucItemSelect;

extern volatile u8 g_ucFactoryResetFromPage;

extern volatile u8 g_ucAlarmEntry;
extern volatile u8 g_ucAlarmDeleteAction;
extern volatile u32 g_uiAlarmDeleteOrder;

#define ALARM_ENTRY_NORMAL   0
#define ALARM_ENTRY_ADVANCED 1

#define ALARM_DELETE_NONE 0
#define ALARM_DELETE_ONE  1
#define ALARM_DELETE_ALL  2

typedef enum
{
    PAGE28_REQ_NONE = 0,
    PAGE28_REQ_SENSOR_LIFE,
    PAGE28_REQ_CHARGE,
    PAGE28_REQ_CHARGE_DISCONNECTED,
    PAGE28_REQ_SENSOR_FAULT,
    PAGE28_REQ_LORA_FAULT,
    PAGE28_REQ_LORA_RX_ALARM,
    PAGE28_REQ_LOCAL_NODE_ID,
    PAGE28_REQ_FALL_ALARM,
} page28_request_t;

typedef enum
{
    GUI_KEY_NONE = 0,
    GUI_KEY_LEFT,
    GUI_KEY_MID,
    GUI_KEY_RIGHT
} GuiKeyEvent_t;

int gui_get_page(void);
void gui_set_page(int pageId);
u8 Gui_IsPage28Allowed(void);
GuiKeyEvent_t Gui_Key_Arbitrate(uint8_t k1_evt, uint8_t k2_evt, uint8_t k3_evt);
GuiKeyEvent_t Gui_Key_ReadArbitrated(void);
void gui_request_page28(page28_request_t mode, u8 arg);
void gui_request_page28_lora_rx_alarm(uint16_t node_id, uint8_t alarm_type, uint8_t cnt, u8 return_page);
void gui_try_show_page28_pending(void);
uint8_t Gui_IsWakeGuardActive(void);

extern void gui_page0_config(void);
extern void gui_page0_run(void);
extern void gui_page1_config(u8 page);
void gui_page1_config_cached(u8 page);
extern void gui_page1_run(void);
extern void gui_page2_config(u8 page);
void gui_page2_config_cached(u8 page);
extern void gui_page2_run(void);
extern void gui_page3_config(void);
extern void gui_page3_run(void);
extern void gui_page4_config(void);
extern void gui_page4_run(void);
extern void gui_page4_tick_100ms(void);
extern void gui_page4_suppress_heavy_refresh_100ms(uint8_t ticks);
extern void gui_page4_block_key_after_popup(uint16_t ms);
extern void gui_page5_config(void);
extern void gui_page5_run(void);
extern void gui_page6_config(void);
extern void gui_page6_run(void);
extern void gui_page7_config(void);
extern void gui_page7_run(void);
extern void gui_page8_config(void);
extern void gui_page8_run(void);
extern void gui_page9_config(void);
extern void gui_page9_run(void);
extern void gui_page10_config(void);
extern void gui_page10_run(void);
extern void gui_page11_config(u8 page);
void gui_page11_config_cached(u8 page);
extern void gui_page11_run(void);
extern void gui_page12_config(u8 page);
void gui_page12_config_cached(u8 page);
extern void gui_page12_run(void);
extern void gui_page13_config(void);
extern void gui_page13_run(void);
extern void gui_page14_config(void);
extern void gui_page14_run(void);
extern void gui_page15_config(void);
extern void gui_page15_run(void);
extern void gui_page16_config(u8 page);
void gui_page16_config_cached(u8 page);
extern void gui_page16_run(void);
extern void gui_page17_config(void);
extern void gui_page17_run(void);
extern void gui_page18_config(void);
extern void gui_page18_run(void);
extern void gui_page19_config(void);
extern void gui_page19_run(void);
extern void gui_page20_config(void);
extern void gui_page20_run(void);
extern void gui_page21_config(void);
extern void gui_page21_run(void);
extern void gui_page22_config(void);
extern void gui_page22_run(void);
extern void gui_page23_config(void);
extern void gui_page23_run(void);
extern void gui_page24_config(void);
extern void gui_page24_run(void);
extern void gui_page25_config(u8 type);
extern void gui_page25_run(void);
extern void gui_page26_config(void);
extern void gui_page26_run(void);
extern void gui_page27_config(u8 page, u8 ItemId);
void gui_page27_config_cached(u8 page, u8 ItemId);
extern void gui_page27_run(void);
extern void gui_page28_config(void);
extern void gui_page28_config_charge(u8 full);
extern void gui_page28_config_charge_disconnected(u8 return_page);
extern void gui_page28_clear_apply_cache(void);
extern void gui_page28_refresh_current_popup(void);
extern void gui_page28_config_fault(u8 return_page);
extern void gui_page28_config_lora_fault(u8 return_page);
extern void gui_page28_config_lora_rx_alarm(uint16_t node_id, uint8_t alarm_type, uint8_t cnt, u8 return_page);
extern void gui_page28_config_local_node_id(u8 return_page);
extern void gui_page28_config_fall_alarm(u8 return_page);
extern void gui_page28_run(void);
extern void gui_page29_config(void);
extern void gui_page29_run(void);
extern void gui_page30_config(u8 page);
void gui_page30_config_cached(u8 page);
extern void gui_page30_run(void);

typedef void (*pagex_config)(void);
typedef void (*pagex_run)(void);

extern const pagex_config pageConfig[];
extern const pagex_run pageRun[];

#endif
