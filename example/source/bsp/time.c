#include "time.h"


// 功能说明
void App_TimeCfg(void)
{
    uint16_t u16ArrValue;
    uint16_t u16CntValue;
    stc_tim3_mode0_cfg_t stcTim3BaseCfg;

    // 功能说明
    DDL_ZERO_STRUCT(stcTim3BaseCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralTim3, TRUE); // 功能说明

    stcTim3BaseCfg.enWorkMode = Tim3WorkMode0; // 功能说明
    stcTim3BaseCfg.enCT = Tim3Timer; // 功能说明
    stcTim3BaseCfg.enPRS = Tim3PCLKDiv16;        // PCLK/16
    stcTim3BaseCfg.enCntMode = Tim316bitArrMode; // 功能说明
    stcTim3BaseCfg.bEnTog = FALSE;
    stcTim3BaseCfg.bEnGate = FALSE;
    stcTim3BaseCfg.enGateP = Tim3GatePositive;

    Tim3_Mode0_Init(&stcTim3BaseCfg); // 功能说明

    u16ArrValue = 0x10000 - 30000;

    Tim3_M0_ARRSet(u16ArrValue); // 功能说明

    u16CntValue = 0x10000 - 30000;

    Tim3_M0_Cnt16Set(u16CntValue); // 功能说明

    Tim3_ClearIntFlag(Tim3UevIrq); // 功能说明
    Tim3_Mode0_EnableIrq(); // 功能说明
    EnableNvic(TIM3_IRQn, IrqLevel3, TRUE);
    Tim3_M0_Run(); // 功能说明
}

