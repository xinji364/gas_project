#ifndef __SELF_TEST_H
#define __SELF_TEST_H

#include "ddl.h"

// 自检状态枚举
typedef enum {
    SELF_TEST_IDLE = 0,
    SELF_TEST_SPEAKER,
    SELF_TEST_VIBRATION,
    SELF_TEST_BUZZER,
    SELF_TEST_ALARM_LED,
    SELF_TEST_LORA,
    SELF_TEST_COMPLETE
} self_test_state_t;

// 功能说明
void SelfTest_Init(void);
void SelfTest_Start(void);
void SelfTest_Stop(void);
void SelfTest_Task(void);
uint8_t SelfTest_IsComplete(void);
uint8_t SelfTest_GetResult(void);
void SelfTest_KeyConfirm(void);
uint8_t SelfTest_IsWaitingForKey(void);
uint8_t LoRa_SelfTest(void);

#endif /* __SELF_TEST_H */

