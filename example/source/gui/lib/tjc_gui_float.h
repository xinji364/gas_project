#ifndef __TJC_GUI_FLOAT_H
#define __TJC_GUI_FLOAT_H

#include "tjc_gui_common.h"

/**  @fn void tjc_float_set_value(u16 id, float value, u8 dot)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_float_set_value(u16 id, float value, u8 dot);
/**  @fn void tjc_float_set_dot(u16 id, u8 dotNum)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_float_set_dot(u16 id, u8 dotNum);

void tjc_float_set_int_digits(u16 id, u8 digits);

#endif

