#include "mid_key.h"
#include "key.h"
#include "uart_printf.h"
#define KEY_TICK_MS  10

typedef struct
{
    uint8_t  last;
    uint16_t cnt;
    uint8_t  long_state;
    uint8_t  short_evt;
} key_sm_t;

/* 功能说明 */
static key_sm_t k1 = {0};
static key_sm_t k2 = {0};
static key_sm_t k3 = {0};

static uint8_t s_block_until_release = 0;

/* 功能说明 */
static uint16_t s_long_cnt_th = 150; // 功能说明

/* 功能说明 */
void mid_key_set_long_time_ms(uint16_t time_ms)
{
    if (time_ms < 50)   time_ms = 50; // 功能说明
    if (time_ms > 10000) time_ms = 10000; // 功能说明

    s_long_cnt_th = time_ms / KEY_TICK_MS;
    if (s_long_cnt_th == 0)
        s_long_cnt_th = 1;
}

/* 功能说明 */
static void key_process(key_sm_t *k, uint8_t pressed)
{
    if (pressed)
    {
        if (!k->last)
        {
            k->cnt = 0;
            k->long_state = 0;
        }
        else
        {
            if (k->cnt < 0xFFFF)
                k->cnt++;

            if (k->cnt >= s_long_cnt_th)
                k->long_state = 1;
        }
    }
    else
    {
        if (k->last)
        {
            if (!k->long_state)
                k->short_evt = 1;
        }
        k->cnt = 0;
        k->long_state = 0;
    }

    k->last = pressed;
}

void mid_key_tick(void)
{
    key_process(&k1, bsp_key1_get());
    key_process(&k2, bsp_key2_get());
    key_process(&k3, bsp_key3_get());

    if (s_block_until_release)
    {
        k1.short_evt = 0;
        k2.short_evt = 0;
        k3.short_evt = 0;

        if (!k1.last && !k2.last && !k3.last)
            s_block_until_release = 0;
    }
}

/* 功能说明 */
uint8_t mid_key_read_1(void)
{
    if (s_block_until_release)
    {
        k1.short_evt = 0;
        return 0;
    }

    if (k1.short_evt)
    {
        k1.short_evt = 0;
        return 1;
    }
    return 0;
}

uint8_t mid_key_read_2(void)
{
    if (s_block_until_release)
    {
        k2.short_evt = 0;
        return 0;
    }

    if (k2.short_evt)
    {
        k2.short_evt = 0;
        return 1;
    }
    return 0;
}

uint8_t mid_key_read_3(void)
{
    if (s_block_until_release)
    {
        k3.short_evt = 0;
        return 0;
    }

    if (k3.short_evt)
    {
        k3.short_evt = 0;
        return 1;
    }
    return 0;
}

/* 功能说明 */
uint8_t mid_key_long_state_1(void)
{
    return k1.long_state;
}

uint8_t mid_key_long_state_2(void)
{
    return k2.long_state;
}

uint8_t mid_key_long_state_3(void)
{
    return k3.long_state;
}

void mid_key_block_until_release(void)
{
    s_block_until_release = 1;
    k1.short_evt = 0;
    k2.short_evt = 0;
    k3.short_evt = 0;
}




