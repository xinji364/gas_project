#ifndef __LORA_H__
#define __LORA_H__
#include "ddl.h"
#include "gpio.h"
#include "uart.h"
#include "sysctrl.h"
#include <stdio.h>
#include <uart_printf.h>
#include <stdarg.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

//===============================
// 功能说明
//===============================
#define LORA_NODE_ID_MIN  1u
#define LORA_NODE_ID_MAX  1000u
#define NODE_ID           1u // 功能说明
#if (NODE_ID < LORA_NODE_ID_MIN) || (NODE_ID > LORA_NODE_ID_MAX)
#error "NODE_ID must be in range 1~1000"
#endif
#define RX_BUF_SIZE    256 // 功能说明
#define LORA_ADC_GUARD_TICKS_100MS   20u
#define LORA_ADC_RECENT_TICKS_100MS  10u
// 功能说明
#define LORA_MD0_PORT   GpioPortB
#define LORA_MD0_PIN    GpioPin10
#define LORA_LOG(fmt, ...) \
    PrintfToUart(M0P_UART2, "[LORA] " fmt "\r\n", ##__VA_ARGS__)

//===============================
// 功能说明
//===============================
typedef struct
{
    uint16_t id; // 功能说明
    uint8_t alarm; // 功能说明
    uint8_t cnt; // 功能说明
    uint8_t crc; // 功能说明
} AlarmMsg_t;

typedef enum
{
    LTX_IDLE = 0,

    LTX_CFG_ENTER_1,
    LTX_CFG_WAIT_1,
    LTX_SEND_AT_MODE1,
    LTX_AT_WAIT_1,
    LTX_WAIT_COMM_READY_1,
    LTX_CFG_EXIT_1,
    LTX_RF_STABLE_WAIT,

    LTX_SEND_PAYLOAD,
    LTX_WAIT_RF_DONE,

    LTX_CFG_ENTER_2,
    LTX_CFG_WAIT_2,
    LTX_SEND_AT_MODE2,
    LTX_AT_WAIT_2,
    LTX_WAIT_SLEEP_READY_2,
    LTX_CFG_EXIT_2,
    LTX_MODE2_WAIT,

    LTX_DONE
} LoraTxState_t;

typedef struct
{
    uint8_t  busy;
    LoraTxState_t st;
    uint32_t tick;

    uint16_t len;
    uint16_t idx;
    uint8_t  alarm_frame;
    uint8_t  buf[64]; // 功能说明
} LoraTxCtrl_t;

static LoraTxCtrl_t g_ltx;


#define T10_CFG_ENTER     100  // 1000ms
#define T10_AT_EXEC       100  // 1000ms
#define T10_RF_STABLE     50   // 500ms
#define T10_MODE2_DONE    30   // 300ms






//===============================
// 功能说明
//===============================
void App_Uart2_Init(void); // 功能说明
void App_Uart2_Deinit(void);
uint8_t LoRa_Send_Alarm(uint16_t id, uint8_t alarm, uint8_t cnt); // 功能说明
void Alarm_Trigger(uint8_t alarmType); // 功能说明
void Lora_AT_AutoConfig(void);
bool Parse_Alarm_Frame(AlarmMsg_t *msg); // 功能说明
void Lora_Task_100ms(void);
void LoraAdcGuard_Start(uint8_t ticks);
uint8_t LoraAdcGuard_IsActive(void);
uint8_t LoraAdcGuard_RecentlyActive(void);
void LoraAdcGuard_Tick100ms(void);
void LoraAdcGuard_AlarmTxBegin(void);
void LoraAdcGuard_AlarmTxEnd(void);
uint8_t LoraAdcGuard_IsAlarmTxActive(void);
uint8_t LoraAdcGuard_ShouldGuardNextO2Sample(void);
void LoraAdcGuard_ConsumeO2GuardSample(void);
uint8_t LoraAdcGuard_GetO2GuardSampleBudget(void);
void Lora_LowPowerTx_Init(void);
uint8_t Lora_IsHealthFault(void);
uint8_t Lora_PopRxAlarmPopup(AlarmMsg_t *msg);
uint16_t LoRa_GetNodeId(void);
uint8_t LoRa_SetNodeId(uint16_t id);
void LoRa_LoadNodeIdConfig(void);
uint8_t Lora_GetSelectedRuntime(void);
void Lora_SetSelectedRuntime(uint8_t enable);
void Lora_MD0_Init(void);
static void Lora_AT_SendString(const char *s);
  void Lora_MD0_Set(uint8_t level);
	void Frame_Parse(uint8_t *buf, uint16_t len);
	void Uart2_FrameReceiveByte(uint8_t ch);
	void UART2_SendAck(uint8_t funcCode, uint8_t status);
	bool Alarm_Handle(uint16_t node_id,
                  uint8_t alarm_type,
                  uint8_t alarm_cnt,
                  AlarmMsg_t *msg);
	uint8_t LoRa_SelfTest(void);
	
#endif


