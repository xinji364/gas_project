#ifndef __KEY_H__
#define __KEY_H__

#include <stdint.h>

void bsp_key_config(void);

/* 功能说明 */
uint8_t bsp_key1_get(void);
uint8_t bsp_key2_get(void);
uint8_t bsp_key3_get(void);

#endif

