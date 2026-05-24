#ifndef __ALARM_MANAGER_H
#define __ALARM_MANAGER_H

#include "misc_includes.h"
#include "lora.h"

void AlarmManager_Init(void);
void AlarmManager_SetBootReady(u8 ready);
void AlarmManager_Tick100ms(void);
void AlarmManager_Tick1s(void);

void AlarmManager_SetSuppressed(u8 on);
u8 AlarmManager_IsSuppressed(void);

u8 AlarmManager_GetWarnState(void);
u8 AlarmManager_IsGasChannelRed(u8 ch);
u8 AlarmManager_IsFallRed(void);
u8 AlarmManager_IsSelfTestActive(void);

void AlarmManager_SetMuteLatched(u8 on);
void AlarmManager_ToggleMuteLatched(void);
u8 AlarmManager_IsMuteLatched(void);

void AlarmManager_OnLoRaRx(const AlarmMsg_t *msg);
void AlarmManager_SetSos(u8 on);

void AlarmManager_SetSelfTestActive(u8 on);
#endif
