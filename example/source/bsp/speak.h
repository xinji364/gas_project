#ifndef __speak_H
#define __speak_H

#include "gpio.h"

// 功能说明
#define CLK_2A_GPIO      GpioPortA
#define CLK_2A_PIN       GpioPin7
#define P_DATA_2A_GPIO   GpioPortc
#define P_DATA_2A_PIN    GpioPin5
#define BUSY_2A_GPIO   GpioPortc
#define BUSY_2A_PIN    GpioPin4

#define CLK_2A_HIGH()     Gpio_SetIO(GpioPortA, GpioPin7)
#define CLK_2A_LOW()     Gpio_ClrIO(GpioPortA, GpioPin7)
#define P_DATA_2A_HIGH()  Gpio_SetIO(GpioPortC, GpioPin5)
#define P_DATA_2A_LOW()  Gpio_ClrIO(GpioPortC, GpioPin5)
#define MOTER_START()     Gpio_SetIO(GpioPortC, GpioPin13)
#define MOTER_ST0P()     Gpio_ClrIO(GpioPortC, GpioPin13)


typedef enum
{
    CHARGE_STATE_UNKNOWN = 0,
    CHARGE_STATE_CHARGING = 1,   // PC10=0, PA15=1
    CHARGE_STATE_FULL     = 2   // PC10=1, PA15=0
} charge_state_t;

extern uint8_t g_testboard_power_on;
// 功能说明
void WT588F_GPIO_Init(void);
void WT588F_Play(uint8_t id);
void Line_2A_WT588F(uint8_t ddata);
void List_2A_Play_WT588F(void);
void Motor_GPIO_Init(void);
void V_CTR_init(void);
void V_CTR_Disable(void);
void V_CTR_Enable(void);
charge_state_t Charge_GetStateStable(void);
static charge_state_t Charge_GetStateRaw(void);
void Charge_GPIO_Init(void);
void TestBoard_0_SetPower(uint8_t on);
void TestBoard_0_Enable(void);
void TestBoard_0_Disable(void);
void TestBoard_0_Init(void);
void TestBoard_1_Enable(void);
void TestBoard_1_Disable(void);
void TestBoard_1_Init(void);
void SensorPower_PowerOffHandle(void);
static uint8_t IsETOSensor(const char *name);
static uint8_t IsO2Sensor(const char *name);
#endif 


