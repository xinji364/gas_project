#ifndef __TJC_GUI_INTERFACE_H
#define __TJC_GUI_INTERFACE_H

#include "misc_includes.h"
#include "uart_printf.h"

extern volatile u8 *g_pGuiMsg;
extern volatile u16 g_unGuiMsgLen;
extern volatile u16 uiLogCount; // 功能说明
extern volatile u16 uiCurrentCount; // 功能说明
extern volatile u32 g_sysFlag; // 功能说明
extern volatile float fPower; // 功能说明

extern volatile u8 channel_warn[5]; // 功能说明

#define BIT0 ((u32)0x00000001)
#define BIT1 ((u32)0x00000002)
#define BIT2 ((u32)0x00000004)
#define BIT3 ((u32)0x00000008)
#define BIT4 ((u32)0x00000010)
#define BIT5 ((u32)0x00000020)

#define SYS_TWA BIT0
#define SYS_STEL BIT1

#define SYS_LOW_WARN BIT0
#define SYS_HIGH_WARN BIT1

// 功能说明
extern u8 ucDay[12];
// 功能说明
extern u8 ucPswd[4][4];

typedef struct
{
    u8 lowAlarm[5];
    u8 highAlarm[5];
    u8 TWA[5];
    u8 STEL[5];
    u8 range[5];
} GAP_DATA_T, *PGAP_DATA_T; /* 鏃ュ巻缁撴瀯浣?*/

enum
{
    IDLE,
    PSWD_MANAGE,
    RESTORE,
    WORKMODE,
};

enum
{
    ICON_WARN = 1,
    ICON_POWER = 2,
};

#define SEND_2_SCREEN(a, b) bsp_uart_send_buf_with_txe((u8 *)a, b)

/**  @fn void gui_top_refresh(void)
 * 功能说明
 *  @param none
 *  @return none
 * 功能说明
 */
void gui_top_refresh(void);
void gui_top_refresh_force_next(void);
void GuiPassword_SyncFromSystemSetting(void);
#endif

