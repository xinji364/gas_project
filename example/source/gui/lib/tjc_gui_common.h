#ifndef __TJC_GUI_COMMOM_H
#define __TJC_GUI_COMMOM_H

#include "tjc_gui_interface.h"

#define TJC_SIGNLE_SIZE 256
#define TJC_GUI_MAX_ERR_CNT 10

typedef struct
{
    u8 head; // 功能说明
    u8 mV; // 功能说明
    u8 sV; // 功能说明
    u8 lcdSize1;
    u8 lcdSize2;
    u8 x1; // 功能说明
    u8 x0;
    u8 y1;
    u8 y0;
    u8 end1; // 功能说明
    u8 end2;
    u8 end3;
} UI_PWR_ON_T;

/************************************colors**************************************/
#define TJC_COLOR_WHITE 65535 // 功能说明
#define TJC_COLOR_RED 63488 // 功能说明
#define TJC_COLOR_YELLOW 65504 // 功能说明
#define TJC_COLOR_GREEN 1224 // 功能说明
#define TJC_COLOR_ORANGE 64512 // 功能说明
#define TJC_COLOR_BLACK 0 // 功能说明

/************************************pre def**************************************/
#define TJC_GUI_HEAD 0x5AA5
/*************************************Regs****************************************/
#define TJC_GUI_RESET 0x0004
#define TJC_GUI_CONFIG 0x0080
#define TJC_GUI_PAGE_NOW 0x0014
#define TJC_GUI_STATUS 0x0015
#define TJC_GUI_PAGE_CFG 0x0084
#define TJC_GUI_TP_IF 0x00B0
#define TJC_GUI_CHART_ADDR 0x0310
#define TJC_GUI_FLASH 0x00AA
/**********************************function***************************************/

void tjc_printf(const char *fmt, ...);

/**  @fn void tjc_gui_set_page(u8 page)
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_gui_set_page(u8 page);
/**  @fn s16 tjc_gui_reset(void)
 * 功能说明
 *  @param none
 *  @return none
 */
void tjc_gui_reset(void);
/**  @fn void tjc_gui_beep(u16 ms)
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_gui_beep(u16 ms);
/**  @fn void tjc_gui_audio(u8 ch, u8 id, u8 loop)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_gui_audio(u8 ch, u8 id, u8 loop);
/**  @fn s8 tjc_gui_get_info(u16 ms)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
s8 tjc_gui_get_info(u16 ms, UI_PWR_ON_T *info);

/**  @fn void tjc_gui_set_dim(u8 duty)
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_gui_set_dim(u8 duty);

/**  @fn void tjcs_set_bco(u8 id, u16 color)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_set_bco(u8 id, u16 color);

#endif

