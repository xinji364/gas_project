#ifndef __LED_PWM_H__
#define __LED_PWM_H__

#include <stdint.h>

/* 功能说明 */

typedef enum
{
    LED_MODE_OFF = 0, // 功能说明
    LED_MODE_ON, // 功能说明
    LED_MODE_BREATH // 功能说明
} led_mode_t;

typedef enum
{
    LED_ID_RED = 0,
    LED_ID_YELLOW
} led_id_t;

typedef struct
{
    led_id_t   id;
    led_mode_t mode;
    uint8_t    duty; // 功能说明
    int8_t     dir; // 功能说明
    uint8_t    tick; // 功能说明
    uint8_t    stepDivCnt; // 功能说明
} breath_led_t;

/* 功能说明 */

extern breath_led_t g_ledR;
extern breath_led_t g_ledY;

/* 功能说明 */

void LedPWM_Init(void);
void LedPWM_SetMode(breath_led_t* led, led_mode_t mode);
void LedPWM_EnterBreath(breath_led_t* led);
void LedPWM_Update(breath_led_t* led);

#endif



/**************************************************************************************
 * 功能说明
 * @chip    HC32L196
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 *
 *  - LedPWM_Init()
 * 功能说明
 * 功能说明
 *
 *  - LedPWM_SetMode(&g_ledR, LED_MODE_ON / OFF)
 * 功能说明
 *
 *  - LedPWM_EnterBreath(&g_ledR)
 * 功能说明
 *
 *  - LedPWM_Update(&g_ledR)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 *      g_ledR.tick = 1;
 *      g_ledY.tick = 1;
 *
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *
 *  int main(void)
 *  {
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 *      while (1)
 *      {
 *          LedPWM_Update(&g_ledR);
 *          LedPWM_Update(&g_ledY);
 *      }
 *  }
 *
 *
 * 功能说明
 * -----------------------------------------------------------------------------
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 *
 *
 *
 **************************************************************************************/

