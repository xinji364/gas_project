#include "tjc_gui_txt.h"

/**  @fn void tjc_txt_set_pco(u8 id, u16 color)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_txt_set_pco(u8 id, u16 color)
{
    tjc_printf("b[%d].pco=%d\xff\xff\xff", id, color);
}

/**  @fn void tjc_txt_set_bco(u8 id, u16 color)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_txt_set_bco(u8 id, u16 color)
{
    tjc_printf("b[%d].bco=%d\xff\xff\xff", id, color);
}

/**  @fn void tjc_txt_set_xy(u8 id, u16 x, u16 y)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_txt_set_xy(u8 id, u16 x, u16 y)
{
    tjc_printf("b[%d].x=%d\xff\xff\xff", id, x);
    tjc_printf("b[%d].y=%d\xff\xff\xff", id, y);
}

