#include "tjc_gui_common.h"

/* 功能说明 */
void tjc_printf(const char *fmt, ...)
{
    int unLen = 0;
    char szBuf[TJC_SIGNLE_SIZE];
    va_list list;
    va_start(list, fmt);
    // unLen += snprintf(szBuf + unLen, TJC_SIGNLE_SIZE, ANSI_COLOR_RESET);
    unLen += vsnprintf(szBuf + unLen, TJC_SIGNLE_SIZE - unLen, fmt, list);
    SEND_2_SCREEN((u8 *)szBuf, unLen);
    va_end(list);
}

/**  @fn void gui_set_page(u8 pageAddr)
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_gui_set_page(u8 page)
{
    u8 m_page = page;
    tjc_printf("page %d\xff\xff\xff", m_page);
}

/**  @fn void tjc_gui_reset(void)
 * 功能说明
 *  @param none
 *  @return none
 */
void tjc_gui_reset(void)
{
    tjc_printf("rest\xff\xff\xff");
}

/**  @fn void tjc_gui_beep(u16 ms)
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_gui_beep(u16 ms)
{
    tjc_printf("beep %d\xff\xff\xff", ms);
}

/**  @fn void tjc_gui_audio(u8 ch, u8 id, u8 loop)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_gui_audio(u8 ch, u8 id, u8 loop)
{
    tjc_printf("play %d,%d,%d\xff\xff\xff", ch, id, loop);
}

/**  @fn void tjc_gui_set_dim(u8 duty)
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_gui_set_dim(u8 duty)
{
    duty = duty > 100 ? 100 : duty;
    g_struSys.dim = duty;
    tjc_printf("dim=%d\xff\xff\xff", duty);
}

/**  @fn void tjc_set_bco(u8 id, u16 color)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_set_bco(u8 id, u16 color)
{
    tjc_printf("b[%d].bco=%d\xff\xff\xff", id, color);
}

