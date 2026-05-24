#ifndef __TJC_GUI_TXT_H
#define __TJC_GUI_TXT_H

#include "tjc_gui_common.h"
#include "tjc_gui_interface.h"

/**  @fn void tjc_txt_set_pco(u8 id, u16 color)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_txt_set_pco(u8 id, u16 color);

/**  @fn void tjc_txt_set_bco(u8 id, u16 color)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_txt_set_bco(u8 id, u16 color);

/**  @fn void tjc_txt_set_xy(u8 id, u16 x, u16 y)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_txt_set_xy(u8 id, u16 x, u16 y);

#define tjc_txt_set_text_with_id(id, ...) \
    do                                    \
    {                                     \
        tjc_printf("b[%d].txt=\"", id);   \
        tjc_printf(__VA_ARGS__);          \
        tjc_printf("\"\xff\xff\xff");     \
    } while (0)

#define tjc_txt_set_text_with_name(name, ...) \
    do                                        \
    {                                         \
        tjc_printf("%s.txt=\"", name);        \
        tjc_printf(__VA_ARGS__);              \
        tjc_printf("\"\xff\xff\xff");         \
    } while (0)

/**  @fn char *tjc_txt_get_text(u16 id, u16 len)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
char *tjc_txt_get_text(u16 id, u16 len);

/**  @fn char *tjc_txt_get_keyboard(void)
 * 功能说明
 *  @param none
 * 功能说明
 * 功能说明
 */
char *tjc_txt_get_keyboard(void);
#endif

