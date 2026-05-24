#ifndef __MID_INTERFACE_H
#define __MID_INTERFACE_H

#include "misc_includes.h"

/** @fn void if_rtc_read(void)
 * 功能说明
 * @param none
 * @return none
 */
extern void if_rtc_read(void);

/** @fn u8 if_rtc_get(void)
 * 功能说明
 * 功能说明
 * 功能说明
 */
extern s8 if_rtc_get(CALENDAR_T *p);
extern u8 if_get_clear_duty(void);
extern u8 if_set_light_time(u8 ucTime);
extern u8 if_get_check_state(void);
// 功能说明
extern u8 if_get_warn_state(void);
extern u8 if_has_channel_warn(void);
// 功能说明
extern u8 if_get_power_state(void);
extern volatile uint8_t g_low_power_debounced;

#endif

