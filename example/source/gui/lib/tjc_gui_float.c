#include "tjc_gui_float.h"
/**  @fn void tjc_float_set_value(u16 id, float value, u8 dot)
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_float_set_value(u16 id, float value, u8 dot)
{
    s32 tmp = 0;
    float scale = 1.0f;

    for (u8 i = 0; i < dot; i++)
    {
        scale *= 10.0f;
    }

    float scaled = value * scale;
    if (scaled >= 0.0f)
    {
        tmp = (s32)(scaled + 0.5f);
    }
    else
    {
        tmp = (s32)(scaled - 0.5f);
    }

    tjc_printf("b[%d].val=%d\xff\xff\xff", id, tmp);
}

/**  @fn void tjc_float_set_dot(u16 id, u8 dotNum)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void tjc_float_set_dot(u16 id, u8 dotNum)
{
    tjc_printf("b[%d].vvs1=%d\xff\xff\xff", id, dotNum);
}

void tjc_float_set_int_digits(u16 id, u8 digits)
{
    tjc_printf("b[%d].vvs0=%d\xff\xff\xff", id, digits);
}

