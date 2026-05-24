#ifndef __MID_KEY_H__
#define __MID_KEY_H__

#include <stdint.h>

/* 功能说明 */
void mid_key_tick(void);

/* 功能说明 */
uint8_t mid_key_read_1(void);
uint8_t mid_key_read_2(void);
uint8_t mid_key_read_3(void);

/* 功能说明 */
uint8_t mid_key_long_state_1(void);
uint8_t mid_key_long_state_2(void);
uint8_t mid_key_long_state_3(void);

void mid_key_block_until_release(void);

/* 功能说明 */
/* 功能说明 */
void mid_key_set_long_time_ms(uint16_t time_ms);

#endif



