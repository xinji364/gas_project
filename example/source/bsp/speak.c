#include "ddl.h"
#include "gpio.h"
#include "speak.h"
#include "Flash_manager.h"
#include "ui_string.h"
static charge_state_t Charge_GetStateRaw(void)
{
    uint8_t pc10 = Gpio_GetInputIO(GpioPortC, GpioPin10);
    uint8_t pa15 = Gpio_GetInputIO(GpioPortA, GpioPin15);

    if ((pc10 == 0) && (pa15 == 1))
        return CHARGE_STATE_CHARGING;

    if ((pc10 == 1) && (pa15 == 0))
        return CHARGE_STATE_FULL;

    return CHARGE_STATE_UNKNOWN;
}
#define CHARGE_STABLE_CNT   3 // 功能说明

charge_state_t Charge_GetStateStable(void)
{
    static charge_state_t last_raw = CHARGE_STATE_UNKNOWN;
    static charge_state_t stable   = CHARGE_STATE_UNKNOWN;
    static uint8_t same_cnt = 0;

    charge_state_t raw = Charge_GetStateRaw();

    if (raw == last_raw)
    {
        if (same_cnt < CHARGE_STABLE_CNT)
            same_cnt++;
    }
    else
    {
        last_raw = raw;
        same_cnt = 1;
    }

    if (same_cnt >= CHARGE_STABLE_CNT)
    {
        stable = raw;
    }

    return stable;
}
void Charge_GPIO_Init(void)
{
    stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir = GpioDirIn;
    cfg.enPu  = GpioPuEnable;
    cfg.enPd  = GpioPdDisable;

    /* PC10 */
    Gpio_Init(GpioPortC, GpioPin10, &cfg);

    /* PA15 */
    Gpio_Init(GpioPortA, GpioPin15, &cfg);
}

void Motor_GPIO_Init(void)  //
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg); // 功能说明

    // 功能说明
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);
    // 功能说明
    stcGpioCfg.enDir = GpioDirOut;
    // 功能说明
    Gpio_Init(GpioPortC, GpioPin13, &stcGpioCfg);
   
	
    MOTER_ST0P(); // 功能说明
}

 uint8_t g_testboard_power_on = 0;

void TestBoard_0_SetPower(uint8_t on)
{
    g_testboard_power_on = on ? 1 : 0;

    if (g_testboard_power_on)
        TestBoard_0_Enable();
    else
        TestBoard_0_Disable();
}
void TestBoard_0_Enable(void)
{
   

    Gpio_SetIO(GpioPortB, GpioPin0); // 功能说明
}
void TestBoard_0_Disable(void)
{
    Gpio_ClrIO(GpioPortB, GpioPin0);
}

void TestBoard_0_Init(void)
{
     stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir = GpioDirOut;
    cfg.enOD  = GpioOdDisable;
    cfg.enPu  = GpioPuDisable;
    cfg.enPd  = GpioPdDisable;

    Gpio_Init(GpioPortB, GpioPin0, &cfg);
}

void TestBoard_1_Enable(void)
{
   

    Gpio_SetIO(GpioPortF, GpioPin4); // 功能说明
}
void TestBoard_1_Disable(void)
{
    Gpio_ClrIO(GpioPortF, GpioPin4);
}
void TestBoard_1_Init(void)
{
     stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir = GpioDirOut;
    cfg.enOD  = GpioOdDisable;
    cfg.enPu  = GpioPuDisable;
    cfg.enPd  = GpioPdDisable;

    Gpio_Init(GpioPortF, GpioPin4, &cfg);
}

void V_CTR_Enable(void)
{
   

    Gpio_SetIO(GpioPortB, GpioPin5); // 功能说明
}
void V_CTR_Disable(void)
{
    Gpio_ClrIO(GpioPortB, GpioPin5);
}
void V_CTR_init(void)
{
     stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir = GpioDirOut;
    cfg.enOD  = GpioOdDisable;
    cfg.enPu  = GpioPuDisable;
    cfg.enPd  = GpioPdDisable;

    Gpio_Init(GpioPortB, GpioPin5, &cfg);
}


void WT588F_GPIO_Init(void)  //
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg); // 功能说明

    // 功能说明
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    // 功能说明
    stcGpioCfg.enDir = GpioDirOut;

    // 功能说明
    Gpio_Init(GpioPortC, GpioPin5, &stcGpioCfg);
    // 功能说明
    Gpio_Init(GpioPortA, GpioPin7, &stcGpioCfg);
    Gpio_Init(GpioPortC, GpioPin4, &stcGpioCfg);
    // 功能说明
    P_DATA_2A_HIGH(); // 功能说明
    CLK_2A_HIGH(); // 功能说明
}

void WT588F_Play(uint8_t id)
{
    Line_2A_WT588F(0xF3);
    delay1ms(2);
    Line_2A_WT588F(id);
    delay1ms(2);
    Line_2A_WT588F(0xEF);
    delay1ms(2);
}

void Line_2A_WT588F(uint8_t ddata)
{
    uint8_t s_data = ddata;
    CLK_2A_HIGH();
    P_DATA_2A_HIGH();

    CLK_2A_LOW();
    delay1ms(5);

    for (uint8_t j = 0; j < 8; j++)
    {
        CLK_2A_LOW();

        if (s_data & 0x01)
            P_DATA_2A_HIGH();
        else
            P_DATA_2A_LOW();

        delay10us(30);
        CLK_2A_HIGH();
        delay10us(30);

        s_data >>= 1;
    }

    P_DATA_2A_HIGH();
    CLK_2A_HIGH();
}

void List_2A_Play_WT588F(void)
{
    Line_2A_WT588F(0xF3);
    delay1ms(2);
    Line_2A_WT588F(0x00);
    delay1ms(2);
    Line_2A_WT588F(0xef);
    delay1ms(2);

}



static uint8_t IsO2Sensor(const char *name)
{
    if (strcmp(name, "氧气") == 0) return 1;
    if (strcmp(name, "O2") == 0) return 1;
    if (strcmp(name, "氧气,O2") == 0) return 1;
    if (strcmp(name, "氧气，O2") == 0) return 1;
    return 0;
}

static uint8_t IsETOSensor(const char *name)
{
    return GasName_HasEtoTag(name);
}

void SensorPower_PowerOffHandle(void)
{
    uint8_t i;
    uint8_t has_o2  = 0;
    uint8_t has_eto = 0;
    TestBoard_0_SetPower(0);
	
    for (i = 0; i < 5; i++)
    {  
        if (IsO2Sensor(g_sensors[i].gas_name))
        {
            has_o2 = 1;
        }
        else if (IsETOSensor(g_sensors[i].gas_name))
        {
            has_eto = 1;
        }
    }

    /* 功能说明 */
    if (has_o2 || has_eto)
    {
        TestBoard_1_Enable();
    }
    else
    {
        TestBoard_1_Disable();
    }
}

















