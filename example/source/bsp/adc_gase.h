/* adc_gase.h */
#ifndef __adc_gase_H
#define __adc_gase_H


#include "ddl.h"
#include <stdbool.h>
#include "adc.h"
#include "Flash_manager.h"
// 功能说明


// 功能说明
//typedef struct
//{
// 功能说明
// 功能说明
// 功能说明
// 功能说明
// 功能说明
//} GasSensor_t;




//extern GasSensor_t g_sensors[ADC_GAS_CH_NUM];

/******************************************************************************
 * 功能说明
 * 功能说明
 * 功能说明
 * =========================
 * 功能说明
 *
 * 1. Adc_SampleChannel_Single()
 *    --------------------------
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 *
 * 2. adc_sample_median3()
 *    --------------------
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 *
 * 3. Adc_ReadChannel_Single()
 *    ------------------------
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 *
 * =========================
 * 功能说明
 *
 *    vgas = raw * vref / ADC_FULL_SCALE
 *
 * 功能说明
 *
 * =========================
 * 功能说明
 * =========================
 *
 * 功能说明
 *
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *
 * =========================
 * 功能说明
 *
 * 功能说明
 *      conc = deltaV / sensitivity
 *
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *          conc = deltaV / sens_low
 *
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 * =========================
 * 功能说明
 *
 * 功能说明
 *
 * 功能说明
 *
 *
 * =========================
 * 功能说明
 *
 * 功能说明
 *
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 *
 * =========================
 * 功能说明
 * =========================
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 */
#define ADC_TO_VOLT 0.000805664f   // 3.3 / 4096

#define ADC_MIN_V     0.0f
#define ADC_MAX_V     3.3f

#define FLUCT_LIMIT   0.015f   // 15mV



#define TWA_WINDOW_SEC   (8u * 60u * 60u)   /* 28800 绉?*/
#define STEL_WINDOW_SEC  (15u * 60u)        /* 900 绉?  */
#define ADC_OSR        64
#define ADC_DELAY_US  48 // 功能说明
typedef struct
{
    uint32_t sum;
    uint8_t  cnt;
    uint8_t  ready;
} adc_slice_acc_t;


static adc_slice_acc_t s_adc_acc[6];
static uint8_t s_adc_ch = 0;

typedef struct
{
    uint8_t volt_fault; // 功能说明
    uint8_t volt_cnt; // 功能说明
} GasFaultRt_t;

static GasFaultRt_t g_fault_rt[5];

#define SENSOR_FAULT_VOLTAGE_THRESHOLD_V 0.250f /* 低于 250mV 判定传感器故障（单位：V） */
#define GAS_VOLT_MIN   SENSOR_FAULT_VOLTAGE_THRESHOLD_V
#define GAS_VOLT_MAX   3.25f
#define SENSOR_FAULT_CONFIRM_COUNT 3u /* 连续 3 次电压异常才判定传感器故障 */
#define GAS_VOLT_FAULT_TIME  SENSOR_FAULT_CONFIRM_COUNT


typedef struct
{
    float    sum;        /* 娴撳害绱姞 */
    uint32_t cnt;        /* 绱姞鐐规暟 */
} TwaRuntime_t;

typedef struct
{
    float    buf[STEL_WINDOW_SEC];
    float    sum;
    uint16_t idx;
    uint16_t cnt;
} StelRuntime_t;


uint8_t GasSensor_IsVoltFault(void);
uint8_t GasSensor_GetVoltFaultMask(void);
uint8_t GasSensor_IsOverRange(uint8_t ch);
static void GasSensor_CheckVoltFault(uint8_t ch, float vgas);
void  GasSensor_TwaStel_Init(void);
void  GasSensor_TwaStel_Update_1s(void);

float GasSensor_GetTwa(uint8_t ch);
float GasSensor_GetStel(uint8_t ch);
uint8_t GasSensor_IsOxygenRuntimeChannel(uint8_t ch);
uint8_t EtoWarmup_IsActive(uint8_t ch);
uint8_t EtoWarmup_GetActiveMask(void);
uint8_t GasSensor_EtoShouldSuppressFault(uint8_t ch);
void GasSensor_EtoWarmup_PrimeStartup(void);
void GasSensor_EtoWarmup_PrimeTick100ms(void);

extern volatile bool g_bAdcDone;
// API
void App_AdcPortInit(void);
void App_AdcInit(void);
void App_AdcSQRCfg(void);
void Adc_IRQHandler(void);

void GasSensor_UpdateRaw(uint8_t ch, uint16_t new_raw);
void GasSensor_ZeroCalibration(uint8_t ch);
uint8_t GasSensor_SpanCalibration(uint8_t ch, float std_ppm);
void GasSensor_UpdateConc(uint8_t ch);
void GasSensor_SyncToSystemData(void);

void GasSensor_InitAll(void);
static void GasSensor_DefaultInitOne(GasSensor_t *s, uint8_t id);
static int GasSensor_IsReasonable(const GasSensor_t *cfg);

uint16_t GasSensor_GetVoltage_mV(uint8_t ch); // 功能说明

void GasSensor_UART_Handler(char *buf, uint8_t len);

void App_Adc_Init(void);
static uint16_t Adc_SampleChannel_Single(en_adc_samp_ch_sel_t ch);
static uint16_t Adc_ReadChannel_Single(en_adc_samp_ch_sel_t ch);
void Adc_ScanAllChannels_Single(void);
void GasSensor_UpdateVFluct10s_All(void);
float GasSensor_CalcConc(uint8_t ch, float vgas);
void Adc_SingleTask(void);
static uint16_t Adc_Sample(void);
 uint8_t Adc_AllChannelReady(void);
void Adc_ScanSlice_Once(void);
void Adc_ScanSlice_Init(void);
void Adc_TestTask(void);
uint16_t Adc_ReadChannel(void);
void Adc_TestInit(void);

#endif /* __adc_gase_H */


