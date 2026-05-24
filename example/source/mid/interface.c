#include "interface.h"
#include "bsp_includes.h"
#include "adc_gase.h"
#include "tjc_gui_interface.h"
#include "Flash_Manager.h"
#include "alarm_manager.h"

// volatile uint32_t u32AdcRestult6;
extern u8 powerState;
extern volatile uint8_t g_battery_level_need_reset;
extern volatile uint8_t  adc_ready_latched ;


/** @fn void if_rtc_read(void)
 * 功能说明
 * @param none
 * @return none
 */
void if_rtc_read(void)
{
    CALENDAR_T struCalTmp;
   DS1302_get_time(&struCalTmp);
	 if (struCalTmp.year < 100)
        struCalTmp.year = (uint16_t)(2000u + struCalTmp.year);
    memcpy(&g_struSys.struCal, &struCalTmp, sizeof(CALENDAR_T));
}

/** @fn u8 if_rtc_get(void)
 * 功能说明
 * 功能说明
 * 功能说明
 */
s8 if_rtc_get(CALENDAR_T *p)
{
    if (!p)
        return -1;
     if_rtc_read();
//    g_struSys.struCal.year = 2025;
//    g_struSys.struCal.month = 8;
//    g_struSys.struCal.day = 25;
//    g_struSys.struCal.hour = 10;
//    g_struSys.struCal.minute = 14;
//    g_struSys.struCal.second = 0;
    memcpy(p, &g_struSys.struCal, sizeof(CALENDAR_T));
    return 0;
}

u8 if_get_check_state(void)
{
    delay1ms(2000);
    g_struSys.ucState[0] = 1; // 功能说明
    g_struSys.ucState[1] = 1; // 功能说明
    g_struSys.ucState[2] = 1; // 功能说明
    g_struSys.ucState[3] = 1; // 功能说明
    g_struSys.ucState[4] = 1; // LORA
    return 100;
}
static u8 duty = 0;
u8 if_get_clear_duty(void)
{
    duty += 20;
    duty = duty > 100 ? 0 : duty;
    return duty;
}

// 功能说明
u8 if_set_light_time(u8 ucTime)
{
    return 1;
}

u8 if_has_channel_warn(void)
{
    return (u8)(channel_warn[0] || channel_warn[1] || channel_warn[2] || channel_warn[3] || channel_warn[4]);
}

// 功能说明
u8 if_get_warn_state(void)
{
    return AlarmManager_GetWarnState();
}


uint8_t battery_voltage_to_percent(float v)
{
    /* 功能说明 */
    if (v >= 3.9f) return 100;
    if (v <= 3.5f) return 0;

    /* 功能说明 */
    if (v >= 3.85f)   // 80% ~ 100%
        return 80 + (uint8_t)((v - 3.85f) * 20.0f / (3.9f - 3.85f));

    if (v >= 3.75f)   // 60% ~ 80%
        return 60 + (uint8_t)((v - 3.75f) * 20.0f / (3.85f - 3.75f));

    if (v >= 3.65f)   // 40% ~ 60%
        return 40 + (uint8_t)((v - 3.65f) * 20.0f / (3.75f - 3.65f));

    if (v >= 3.55f)   // 20% ~ 40%
        return 20 + (uint8_t)((v - 3.55f) * 20.0f / (3.65f - 3.55f));

    /* 0% ~ 20% */
    return (uint8_t)((v - 3.5f) * 20.0f / (3.55f - 3.5f));
}

static float battery_voltage_filter(float vin)
{
    static float v_filt = 0.0f;
    static uint8_t init = 0;

    if (!init)
    {
        v_filt = vin;
        init = 1;
    }
    else
    {
        v_filt = v_filt * 0.9f + vin * 0.1f;
    }

    return v_filt;
}
static uint8_t battery_percent_to_level(float percent)
{
    static uint8_t level = 5;

    /* 功能说明 */
    if (g_battery_level_need_reset)
    {
        if      (percent >= 90.0f) level = 5;
        else if (percent >= 70.0f) level = 4;
        else if (percent >= 50.0f) level = 3;
        else if (percent >= 30.0f) level = 2;
        else if (percent >= 10.0f) level = 1;
        else                       level = 1;

        g_battery_level_need_reset = 0;
        return level;
    }

    /* 功能说明 */
    switch (level)
    {
    case 5:
        if (percent < 85.0f) level = 4;
        break;

    case 4:
        if (percent >= 92.0f) level = 5;
        else if (percent < 65.0f) level = 3;
        break;

    case 3:
        if (percent >= 75.0f) level = 4;
        else if (percent < 45.0f) level = 2;
        break;

    case 2:
        if (percent >= 55.0f) level = 3;
        else if (percent < 25.0f) level = 1;
        break;

    case 1:
        if (percent >= 35.0f) level = 2;
        else if (percent < 5.0f)  level = 1;
        break;

    case 0:
        if (percent >= 10.0f) level = 1;
        break;
    }

    if (level < 1) level = 1;
    return level;
}

u8 if_get_power_state(void)
{
    static uint8_t last_level = 5;

    if (!adc_ready_latched)
    {
        return last_level;
    }

    float raw_snapshot;

    __disable_irq();
    raw_snapshot = g_sensors[5].raw;
    __enable_irq();

    /* 功能说明 */
    if (raw_snapshot < 0.0f || raw_snapshot > 4095.0f)
    {
        PrintfToUart(M0P_UART2, "[BAT] raw invalid=%d\r\n", (int)raw_snapshot);
        return last_level;
    }

    float adc_voltage = raw_snapshot * 0.000805664f;
    float battery_voltage = adc_voltage * 2.0f;

    if (battery_voltage < 0.5f || battery_voltage > 5.5f)
        return last_level;

    float v_filt = battery_voltage_filter(battery_voltage);
    float percent = battery_voltage_to_percent(v_filt);
    uint8_t level = battery_percent_to_level(percent);

    last_level = level;
#if 0
    PrintfToUart(M0P_UART2,
        "RAW=%d BAT=%d.%03dV FILT=%d.%03dV PCT=%d LV=%u\r\n",
        (int)raw_snapshot,
        (int)battery_voltage, ((int)(battery_voltage * 1000)) % 1000,
        (int)v_filt, ((int)(v_filt * 1000)) % 1000,
        (int)percent,
        level);
#endif
    return level;
}

