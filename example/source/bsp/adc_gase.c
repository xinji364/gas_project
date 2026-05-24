#include "adc_gase.h"
#include "gpio.h"
#include "adc.h"
#include "bgr.h"
#include "Flash_manager.h"
#include "sdk_data.h" // 鍔熻兘璇存槑
#include <stdlib.h> // 鍔熻兘璇存槑
#include <string.h>        // strncmp/strcmp/strchr
#include <stdbool.h>       // bool
#include <uart_printf.h>
#include <math.h>
#include "tjc_gui_interface.h"
#include "lora.h"
#include "ui_string.h"

extern volatile uint8_t g_sensor_fault_detection_disabled;

static uint8_t  s_eto_warmup[5] = {0};
static uint8_t  s_eto_prime_done[5] = {0};
static uint8_t  s_eto_prime_retry_log[5] = {0};
static uint8_t  s_eto_prime_wait_100ms[5] = {0};
#define ETO_PRIME_TIMEOUT_100MS 50u
#define ETO_WARMUP_ENTER_V 3.0f
#define ETO_WARMUP_EXIT_V  0.85f
#ifndef ETO_FMASK_DEBUG
#define ETO_FMASK_DEBUG 0
#endif

static uint8_t GasSensor_IsOxygenChannel(uint8_t ch);
static uint8_t GasSensor_IsEtoChannel(uint8_t ch);
static void EtoWarmup_Update(uint8_t ch, float v_sensor);
static void EtoWarmup_PrimeStartupOne(uint8_t ch);
static void EtoWarmup_PrimeTick100msOne(uint8_t ch);

#ifndef TWA_STEL_DEBUG
#define TWA_STEL_DEBUG 0
#endif
#ifndef ADC_TIMEOUT_DEBUG
#define ADC_TIMEOUT_DEBUG 1
#endif
#ifndef O2_LORA_GUARD_DEBUG
#define O2_LORA_GUARD_DEBUG 0
#endif
#ifndef ETO_CHANNEL_DEBUG
#define ETO_CHANNEL_DEBUG 0
#endif
#ifndef ETO_DEBUG
#define ETO_DEBUG 0
#endif
//---------------------------------------------------------------------
// 鍔熻兘璇存槑
//---------------------------------------------------------------------
// 鍔熻兘璇存槑
// 鍔熻兘璇存槑
// 鍔熻兘璇存槑
// 鍔熻兘璇存槑
// 鍔熻兘璇存槑
// 鍔熻兘璇存槑
// 鍔熻兘璇存槑
// 鍔熻兘璇存槑
// 鍔熻兘璇存槑
//---------------------------------------------------------------------
//ppm = k_ppm_per_v * max(0, direction(V - V0));

// 鍔熻兘璇存槑
// extern GasSensor_t g_sensors[ADC_GAS_CH_NUM];

// 鍔熻兘璇存槑
static void delay_us(uint32_t us)
{
    volatile uint32_t i;
    while (us--)
    {
        for (i = 0; i < 8; i++)
        {
            __NOP();
        }
    }
}




static float   g_conc_filt[5];
static uint8_t g_conc_filt_init[5];
static uint8_t s_gas_over_range[5] = {0};
static uint16_t s_o2_lora_last_stable_raw[5] = {0};
static float    s_o2_lora_last_stable_vgas[5] = {0.0f};
static float    s_o2_lora_last_stable_conc[5] = {0.0f};
static uint8_t  s_o2_lora_last_stable_valid[5] = {0};
static uint8_t  s_o2_lora_last_stable_run_valid[5] = {0};
static uint8_t  s_o2_lora_spike_confirm_cnt[5] = {0};
static float    s_o2_lora_clean_conc[5] = {0.0f};
static uint8_t  s_o2_lora_clean_valid[5] = {0};

#define OXYGEN_FIXED_ZERO_VOLTAGE_V 0.020f /* 姘ф皵閫氶亾鏍囧畾闆剁偣鍥哄畾 20mV */
#define O2_LORA_SPIKE_REJECT_V      0.010f
#define O2_LORA_SPIKE_CONFIRM_CNT   5u
#define O2_LORA_UP_STEP_LIMIT       0.10f
#define O2_LORA_DOWN_STEP_LIMIT     0.50f

static uint8_t GasSensor_IsOxygenChannel(uint8_t ch);

#if O2_LORA_GUARD_DEBUG
static void O2LoraGuard_Debug(const char *code, uint8_t ch)
{
    static uint8_t s_dbg_div[5] = {0};

    if (ch >= 5u)
        return;

    if (++s_dbg_div[ch] >= 10u)
    {
        s_dbg_div[ch] = 0u;
        PrintfToUart(M0P_UART2, "%s ch=%u\r\n", code, (unsigned)(ch + 1u));
    }
}
#else
#define O2LoraGuard_Debug(code, ch) do { (void)(code); (void)(ch); } while (0)
#endif

#if O2_LORA_GUARD_DEBUG
static void O2LoraGuardClamp_Debug(uint8_t ch, float base, float in_raw, float out_raw)
{
    static uint8_t s_dbg_div2[5] = {0};

    if (ch >= 5u)
        return;

    if (++s_dbg_div2[ch] >= 10u)
    {
        s_dbg_div2[ch] = 0u;
        PrintfToUart(M0P_UART2,
                     "[O2G] hit=1 ch=%u base=%.3f in=%.3f out=%.3f\r\n",
                     (unsigned)(ch + 1u),
                     base, in_raw, out_raw);
    }
}
#else
#define O2LoraGuardClamp_Debug(ch, base, in_raw, out_raw) \
    do { (void)(ch); (void)(base); (void)(in_raw); (void)(out_raw); } while (0)
#endif

#if O2_LORA_GUARD_DEBUG
static void O2LoraGuardDecision_Debug(uint8_t ch,
                                      uint8_t guarded,
                                      uint8_t budget,
                                      float base,
                                      float raw_before,
                                      float raw_after,
                                      float filt_before,
                                      float filt_after,
                                      uint8_t up_limited,
                                      uint8_t down_limited)
{
    static uint8_t s_dbg_div3[5] = {0};

    if (ch >= 5u)
        return;

    if (++s_dbg_div3[ch] >= 10u)
    {
        s_dbg_div3[ch] = 0u;
        PrintfToUart(M0P_UART2,
                     "[O2G] ch=%u guard=%u budget=%u base=%.3f raw=%.3f->%.3f filt=%.3f->%.3f upL=%u downL=%u\r\n",
                     (unsigned)(ch + 1u),
                     (unsigned)guarded,
                     (unsigned)budget,
                     base, raw_before, raw_after, filt_before, filt_after,
                     (unsigned)up_limited, (unsigned)down_limited);
    }
}
#else
#define O2LoraGuardDecision_Debug(ch, guarded, budget, base, raw_before, raw_after, filt_before, filt_after, up_limited, down_limited) \
    do { (void)(ch); (void)(guarded); (void)(budget); (void)(base); (void)(raw_before); (void)(raw_after); (void)(filt_before); (void)(filt_after); (void)(up_limited); (void)(down_limited); } while (0)
#endif

#if ETO_CHANNEL_DEBUG
static void EtoChannel_Debug(uint8_t ch, uint8_t is_eto)
{
    const char *name = (g_sensors[ch].gas_name != NULL) ? g_sensors[ch].gas_name : "";

    if (ch >= 5u)
        return;

    PrintfToUart(M0P_UART2,
                 "[ETO][CHK] ch=%u eto=%u name=%s\r\n",
                 (unsigned)(ch + 1u),
                 (unsigned)is_eto,
                 name);
}
#else
#define EtoChannel_Debug(ch, is_eto) do { (void)(ch); (void)(is_eto); } while (0)
#endif

#if ETO_DEBUG
static void EtoChannel_PrintStartup(void)
{
    for (uint8_t ch = 0; ch < 5u; ch++)
    {
        uint8_t is_eto = GasSensor_IsEtoChannel(ch);
        const char *name = (g_sensors[ch].gas_name != NULL) ? g_sensors[ch].gas_name : "";

        PrintfToUart(M0P_UART2,
                     "[ETO][BOOT] ch=%u out35=%u enable=%u eto=%u name=%s\r\n",
                     (unsigned)(ch + 1u),
                     (unsigned)((ch == 2u || ch == 4u) ? 1u : 0u),
                     (unsigned)g_sensors[ch].channel_enable,
                     (unsigned)is_eto,
                     name);
    }
}
#endif

/* 鍔熻兘璇存槑 */
#define ADC_EOC_TIMEOUT_LOOP   60000u
#define ADC_SAMPLE_CH_COUNT    6u
static uint16_t s_adc_last_valid_raw[ADC_SAMPLE_CH_COUNT] = {0};
static uint32_t s_adc_eoc_timeout_cnt = 0;

static int8_t adc_hw_ch_to_index(en_adc_samp_ch_sel_t ch)
{
    switch (ch)
    {
        case AdcExInputCH1: return 0;
        case AdcExInputCH2: return 1;
        case AdcExInputCH3: return 2;
        case AdcExInputCH4: return 3;
        case AdcExInputCH5: return 4;
        case AdcExInputCH6: return 5;
        default:            return -1;
    }
}

static TwaRuntime_t  g_twa_rt[5];
static StelRuntime_t g_stel_rt[5];
#if TWA_STEL_DEBUG
static void twa_stel_debug_dump(uint8_t did_reset, uint8_t did_update)
{
    float twa0 = (g_twa_rt[0].cnt > 0) ? (g_twa_rt[0].sum / (float)g_twa_rt[0].cnt) : 0.0f;
    float twa1 = (g_twa_rt[1].cnt > 0) ? (g_twa_rt[1].sum / (float)g_twa_rt[1].cnt) : 0.0f;
    float twa2 = (g_twa_rt[2].cnt > 0) ? (g_twa_rt[2].sum / (float)g_twa_rt[2].cnt) : 0.0f;
    float twa3 = (g_twa_rt[3].cnt > 0) ? (g_twa_rt[3].sum / (float)g_twa_rt[3].cnt) : 0.0f;
    float twa4 = (g_twa_rt[4].cnt > 0) ? (g_twa_rt[4].sum / (float)g_twa_rt[4].cnt) : 0.0f;
    float stel0 = (g_stel_rt[0].cnt > 0) ? (g_stel_rt[0].sum / (float)g_stel_rt[0].cnt) : 0.0f;
    float stel1 = (g_stel_rt[1].cnt > 0) ? (g_stel_rt[1].sum / (float)g_stel_rt[1].cnt) : 0.0f;
    float stel2 = (g_stel_rt[2].cnt > 0) ? (g_stel_rt[2].sum / (float)g_stel_rt[2].cnt) : 0.0f;
    float stel3 = (g_stel_rt[3].cnt > 0) ? (g_stel_rt[3].sum / (float)g_stel_rt[3].cnt) : 0.0f;
    float stel4 = (g_stel_rt[4].cnt > 0) ? (g_stel_rt[4].sum / (float)g_stel_rt[4].cnt) : 0.0f;

    PrintfToUart(M0P_UART2,
                 "[TWA_STEL] SYS_TWA=%u SYS_STEL=%u reset=%u update=%u | "
                 "TWA=[%.3f,%.3f,%.3f,%.3f,%.3f] STEL=[%.3f,%.3f,%.3f,%.3f,%.3f]\r\n",
                 READ_BIT(g_sysFlag, SYS_TWA) ? 1u : 0u,
                 READ_BIT(g_sysFlag, SYS_STEL) ? 1u : 0u,
                 did_reset,
                 did_update,
                 twa0, twa1, twa2, twa3, twa4,
                 stel0, stel1, stel2, stel3, stel4);
}
#endif
#define FLUCT_WIN 10

typedef struct
{
    float win[FLUCT_WIN];

    uint8_t idx;
    uint8_t cnt;

    float maxv;
    float minv;

    float fluct10;

} GasRun_t;

static GasRun_t s_vRun[5];

/* 鍔熻兘璇存槑 */
static void VRun_UpdateOne(uint8_t ch, float v)
{
    GasRun_t *r = &s_vRun[ch];

    float old = r->win[r->idx];

    r->win[r->idx] = v;
    r->idx = (r->idx + 1) % FLUCT_WIN;

    if (r->cnt < FLUCT_WIN)
    {
        r->cnt++;

        if (r->cnt == 1)
        {
            r->maxv = v;
            r->minv = v;
        }
        else
        {
            if (v > r->maxv) r->maxv = v;
            if (v < r->minv) r->minv = v;
        }

        r->fluct10 = -1.0f;
        return;
    }

    /* 鍔熻兘璇存槑 */
    if (v > r->maxv)
    {
        r->maxv = v;
    }
    else if (old == r->maxv)
    {
        r->maxv = r->win[0];
        for (uint8_t i = 1; i < FLUCT_WIN; i++)
            if (r->win[i] > r->maxv) r->maxv = r->win[i];
    }

    /* 鍔熻兘璇存槑 */
    if (v < r->minv)
    {
        r->minv = v;
    }
    else if (old == r->minv)
    {
        r->minv = r->win[0];
        for (uint8_t i = 1; i < FLUCT_WIN; i++)
            if (r->win[i] < r->minv) r->minv = r->win[i];
    }

    r->fluct10 = r->maxv - r->minv;
}

/* 鍔熻兘璇存槑 */
/* 鍔熻兘璇存槑 */
void GasSensor_UpdateVFluct10s_All(void)
{
    for (uint8_t ch = 0; ch < 5; ch++)
    {
        float vgas;

        if (GasSensor_IsOxygenChannel(ch) && LoraAdcGuard_RecentlyActive() &&
            s_o2_lora_last_stable_valid[ch])
        {
            vgas = s_o2_lora_last_stable_vgas[ch];
        }
        else
        {
            vgas = g_sensors[ch].raw * ADC_TO_VOLT;
        }
        VRun_UpdateOne(ch, vgas);
    }
}

static uint16_t median3_u16(uint16_t a, uint16_t b, uint16_t c)
{
    /* 鍔熻兘璇存槑 */
    if (a > b) { uint16_t t = a; a = b; b = t; }
    if (b > c) { uint16_t t = b; b = c; c = t; }
    if (a > b) { uint16_t t = a; a = b; b = t; }
    return b;
}

static uint16_t adc_sample_median3(en_adc_samp_ch_sel_t ch)
{
    uint16_t a, b, c;

    a = Adc_SampleChannel_Single(ch);
    delay_us(ADC_DELAY_US);

    b = Adc_SampleChannel_Single(ch);
    delay_us(ADC_DELAY_US);

    c = Adc_SampleChannel_Single(ch);

    return median3_u16(a, b, c);
}




static void conc_filter_reset(uint8_t ch)
{
    if (ch >= 5)
        return;

    g_conc_filt[ch] = 0.0f;
    g_conc_filt_init[ch] = 0;
}

static float conc_filter(uint8_t ch, float vin)
{
    float *pf;

    if (ch >= 5)
        return vin;

    pf = &g_conc_filt[ch];

    if (!g_conc_filt_init[ch])
    {
        *pf = vin;
        g_conc_filt_init[ch] = 1;
        return *pf;
    }

    /* 鍔熻兘璇存槑 */
    if (vin < *pf)
        *pf = *pf - 0.4f * (*pf - vin);
    else
        *pf = *pf + 0.4f * (vin - *pf);

    return *pf;
}


void GasSensor_TwaStel_Init(void)
{
    memset(g_twa_rt,  0, sizeof(g_twa_rt));
    memset(g_stel_rt, 0, sizeof(g_stel_rt));
}
void GasSensor_TwaStel_Update_1s(void)
{
    if (!READ_BIT(g_sysFlag, SYS_TWA) && !READ_BIT(g_sysFlag, SYS_STEL))
    {
        memset(g_twa_rt,  0, sizeof(g_twa_rt));
        memset(g_stel_rt, 0, sizeof(g_stel_rt));
#if TWA_STEL_DEBUG
        twa_stel_debug_dump(1u, 0u);
#endif
        return;
    }

    for (uint8_t ch = 0; ch < 5; ch++)
    {
        /* 鍔熻兘璇存槑 */
        if (g_struParam.struChannel[ch].channelState == 0)
            continue;

        if (EtoWarmup_IsActive(ch))
            continue;

        float conc = g_struSys.gapConcentration[ch];

        /* 鍔熻兘璇存槑 */
        {
            TwaRuntime_t *twa = &g_twa_rt[ch];

            twa->sum += conc;
            twa->cnt++;

            if (twa->cnt > TWA_WINDOW_SEC)
            {
                twa->cnt = TWA_WINDOW_SEC;
                twa->sum = (twa->sum / (float)twa->cnt) * (float)TWA_WINDOW_SEC;
            }
        }

        /* 鍔熻兘璇存槑 */
        {
            StelRuntime_t *stel = &g_stel_rt[ch];

            if (stel->cnt < STEL_WINDOW_SEC)
            {
                if (stel->idx >= STEL_WINDOW_SEC)
                    stel->idx = 0;

                stel->buf[stel->idx++] = conc;
                stel->sum += conc;
                stel->cnt++;
            }
            else
            {
                if (stel->idx >= STEL_WINDOW_SEC)
                    stel->idx = 0;

                stel->sum -= stel->buf[stel->idx];
                stel->buf[stel->idx] = conc;
                stel->sum += conc;
                stel->idx++;
            }
        }
    }
#if TWA_STEL_DEBUG
    twa_stel_debug_dump(0u, 1u);
#endif
}


float GasSensor_GetTwa(uint8_t ch)
{
    if (ch >= 5) return 0.0f;
    if (!READ_BIT(g_sysFlag, SYS_TWA)) return 0.0f;
    if (g_twa_rt[ch].cnt == 0) return 0.0f;

    return g_twa_rt[ch].sum / (float)g_twa_rt[ch].cnt;
}

float GasSensor_GetStel(uint8_t ch)
{
    if (ch >= 5) return 0.0f;
    if (!READ_BIT(g_sysFlag, SYS_STEL)) return 0.0f;
    if (g_stel_rt[ch].cnt == 0) return 0.0f;

    return g_stel_rt[ch].sum / (float)g_stel_rt[ch].cnt;
}



//---------------------------------------------------------------------
// 鍔熻兘璇存槑
//---------------------------------------------------------------------
void App_Adc_Init(void)
{
    stc_adc_cfg_t stcAdcCfg;
    DDL_ZERO_STRUCT(stcAdcCfg);

    // 鍔熻兘璇存槑
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);
    Sysctrl_SetPeripheralGate(SysctrlPeripheralAdcBgr, TRUE);

    // 鍔熻兘璇存槑
    Gpio_SetAnalogMode(GpioPortA, GpioPin1);  // ADC CH1
    Gpio_SetAnalogMode(GpioPortA, GpioPin2);  // ADC CH2
    Gpio_SetAnalogMode(GpioPortA, GpioPin3);  // ADC CH3
    Gpio_SetAnalogMode(GpioPortA, GpioPin4);  // ADC CH4
    Gpio_SetAnalogMode(GpioPortA, GpioPin5);  // ADC CH5
    Gpio_SetAnalogMode(GpioPortA, GpioPin6);  // ADC CH6

    // 鍔熻兘璇存槑
    stcAdcCfg.enAdcMode         = AdcSglMode; // 鍔熻兘璇存槑
    stcAdcCfg.enAdcClkDiv       = AdcMskClkDiv8;        // PCLK/8
    stcAdcCfg.enAdcSampCycleSel = AdcMskSampCycle12Clk; // 鍔熻兘璇存槑
    stcAdcCfg.enAdcRefVolSel    = AdcMskRefVolSelAVDD; // 鍔熻兘璇存槑
    stcAdcCfg.enAdcOpBuf        = AdcMskBufDisable; // 鍔熻兘璇存槑
    stcAdcCfg.enInRef           = AdcMskInRefDisable; // 鍔熻兘璇存槑
    stcAdcCfg.enAdcAlign        = AdcAlignRight; // 鍔熻兘璇存槑

    Adc_Init(&stcAdcCfg);
}

// 鍔熻兘璇存槑
static uint16_t Adc_SampleChannel_Single(en_adc_samp_ch_sel_t ch)
{
    uint16_t raw;
    uint32_t timeout = ADC_EOC_TIMEOUT_LOOP;
    int8_t ch_idx = adc_hw_ch_to_index(ch);

    Adc_CfgSglChannel(ch); // 鍔熻兘璇存槑
    delay_us(200); // 鍔熻兘璇存槑
    Adc_SGL_Start(); // 鍔熻兘璇存槑

    while ((FALSE == Adc_GetIrqStatus(AdcMskIrqSgl)) && (timeout > 0u))
    {
        timeout--;
    }

    if (timeout == 0u)
    {
        uint16_t fallback = 0u;

        /* 鍔熻兘璇存槑 */
        Adc_ClrIrqStatus(AdcMskIrqSgl);
        s_adc_eoc_timeout_cnt++;

        if (ch_idx >= 0 && ch_idx < (int8_t)ADC_SAMPLE_CH_COUNT)
        {
            fallback = s_adc_last_valid_raw[(uint8_t)ch_idx];

            /* 鍔熻兘璇存槑 */
            if (fallback == 0u)
            {
                float raw_f = g_sensors[(uint8_t)ch_idx].raw;
                if (raw_f < 0.0f) raw_f = 0.0f;
                if (raw_f > 4095.0f) raw_f = 4095.0f;
                fallback = (uint16_t)(raw_f + 0.5f);
            }
        }

#if ADC_TIMEOUT_DEBUG
        {
            float raw_cur = 0.0f;
            uint16_t last_raw = 0u;
            if (ch_idx >= 0 && ch_idx < (int8_t)ADC_SAMPLE_CH_COUNT)
            {
                raw_cur = g_sensors[(uint8_t)ch_idx].raw;
                last_raw = s_adc_last_valid_raw[(uint8_t)ch_idx];
            }
            PrintfToUart(M0P_UART2,
                         "[ADC][EOC_TO] hw_ch=%u idx=%d fallback=%u last=%u raw=%.1f cnt=%lu\\r\\n",
                         (unsigned)ch,
                         (int)ch_idx,
                         (unsigned)fallback,
                         (unsigned)last_raw,
                         raw_cur,
                         (unsigned long)s_adc_eoc_timeout_cnt);
        }
#endif

        return fallback;
    }

    Adc_ClrIrqStatus(AdcMskIrqSgl);

    raw = Adc_GetSglResult();

    if (ch_idx >= 0 && ch_idx < (int8_t)ADC_SAMPLE_CH_COUNT)
    {
        s_adc_last_valid_raw[(uint8_t)ch_idx] = raw;
    }

    return raw;
}
// 鍔熻兘璇存槑


static uint16_t Adc_ReadChannel_Single(en_adc_samp_ch_sel_t ch)
{
    uint32_t sum = 0;

    for (uint8_t i = 0; i < 64; i++)
    {
        sum += adc_sample_median3(ch);

        /* 鍔熻兘璇存槑 */
        delay_us(50 + (i & 0x03));
    }

    return (uint16_t)(sum / 64);
}




// 鍔熻兘璇存槑
uint16_t GasSensor_GetVoltage_mV(uint8_t ch)
{
    if (ch >= 5)
        return 0;

    float vgas;

    if (GasSensor_IsOxygenChannel(ch) && LoraAdcGuard_RecentlyActive() &&
        s_o2_lora_last_stable_valid[ch])
    {
        vgas = s_o2_lora_last_stable_vgas[ch];
    }
    else
    {
        vgas = g_sensors[ch].raw * ADC_TO_VOLT;
    }
//		float vgas = (g_sensors[ch].raw * g_sensors[ch].vref) / 32768.0f;
    if (vgas < 0.0f)
        vgas = 0.0f;

    uint32_t mv = (uint32_t)(vgas * 1000.0f + 0.5f);
    if (mv > 65535u)
        mv = 65535u;

    return (uint16_t)mv;
}

static uint8_t GasSensor_O2LoraAcceptRaw(uint8_t ch, uint16_t new_raw)
{
    float new_v;
    float stable_v;

    if (ch >= 5u || !GasSensor_IsOxygenChannel(ch))
        return 1u;

    if (!s_o2_lora_last_stable_valid[ch])
    {
        if (LoraAdcGuard_IsActive())
        {
            O2LoraGuard_Debug("O2G1", ch);
            return 0u;
        }

        s_o2_lora_last_stable_raw[ch] = new_raw;
        s_o2_lora_last_stable_vgas[ch] = (float)new_raw * ADC_TO_VOLT;
        s_o2_lora_last_stable_valid[ch] = 1u;
        s_o2_lora_spike_confirm_cnt[ch] = 0u;
        O2LoraGuard_Debug("O2G3", ch);
        return 1u;
    }

    if (LoraAdcGuard_IsActive())
    {
        s_o2_lora_spike_confirm_cnt[ch] = 0u;
        O2LoraGuard_Debug("O2G1", ch);
        return 0u;
    }

    new_v = (float)new_raw * ADC_TO_VOLT;
    stable_v = (float)s_o2_lora_last_stable_raw[ch] * ADC_TO_VOLT;

    if (LoraAdcGuard_RecentlyActive() &&
        (new_v > (stable_v + O2_LORA_SPIKE_REJECT_V)))
    {
        if (s_o2_lora_spike_confirm_cnt[ch] < O2_LORA_SPIKE_CONFIRM_CNT)
            s_o2_lora_spike_confirm_cnt[ch]++;

        if (s_o2_lora_spike_confirm_cnt[ch] < O2_LORA_SPIKE_CONFIRM_CNT)
        {
            O2LoraGuard_Debug("O2G2", ch);
            return 0u;
        }
    }

    s_o2_lora_last_stable_raw[ch] = new_raw;
    s_o2_lora_last_stable_vgas[ch] = new_v;
    s_o2_lora_last_stable_valid[ch] = 1u;
    s_o2_lora_spike_confirm_cnt[ch] = 0u;
    O2LoraGuard_Debug("O2G3", ch);
    return 1u;
}

void Adc_ScanSlice_Init(void)
{
    memset(s_adc_acc, 0, sizeof(s_adc_acc));
    s_adc_ch = 0;
}
 uint8_t Adc_AllChannelReady(void)
{
    for (uint8_t i = 0; i < 6; i++)
    {
        if (s_adc_acc[i].ready == 0)
            return 0;
    }
    return 1;
}

void Adc_ScanSlice_Once(void)
{
    en_adc_samp_ch_sel_t adc_ch;
    uint16_t val;

    /* 鍔熻兘璇存槑 */
    switch (s_adc_ch)
    {
        case 0: adc_ch = AdcExInputCH1; break;
        case 1: adc_ch = AdcExInputCH2; break;
        case 2: adc_ch = AdcExInputCH3; break;
        case 3: adc_ch = AdcExInputCH4; break;
        case 4: adc_ch = AdcExInputCH5; break;
        case 5: adc_ch = AdcExInputCH6; break;
        default:
            s_adc_ch = 0;
            return;
    }

    /* 鍔熻兘璇存槑 */
    val = adc_sample_median3(adc_ch);

    /* 鍔熻兘璇存槑 */
    s_adc_acc[s_adc_ch].sum += val;
    s_adc_acc[s_adc_ch].cnt++;

    /* 鍔熻兘璇存槑 */
						if (s_adc_acc[s_adc_ch].cnt >= 64)
				{
						uint16_t avg_raw = (uint16_t)(s_adc_acc[s_adc_ch].sum / 64u);

						if ((s_adc_ch >= 5u) || GasSensor_O2LoraAcceptRaw(s_adc_ch, avg_raw))
						{
								g_sensors[s_adc_ch].raw = (float)avg_raw;
						}

						s_adc_acc[s_adc_ch].sum = 0;
						s_adc_acc[s_adc_ch].cnt = 0;
						s_adc_acc[s_adc_ch].ready = 1; // 鍔熻兘璇存槑

						s_adc_ch++;
						if (s_adc_ch >= 6)
								s_adc_ch = 0;
				}

}

uint8_t GasSensor_GetVoltFaultMask(void)
{
    uint8_t mask = 0;
#if ETO_FMASK_DEBUG
    static uint8_t s_fmask_trace_budget = 12u;
#endif

    GasSensor_EtoWarmup_PrimeStartup();

    for (uint8_t i = 0; i < 5; i++)
    {
        uint8_t is_eto = GasSensor_IsEtoChannel(i);
        uint8_t suppress = GasSensor_EtoShouldSuppressFault(i);
        uint16_t mv = GasSensor_GetVoltage_mV(i);
        const char *name = (g_sensors[i].gas_name != NULL) ? g_sensors[i].gas_name : "";

        if (g_sensors[i].channel_enable && g_fault_rt[i].volt_fault && !suppress)
        {
            mask |= (uint8_t)(1u << i);
        }

#if ETO_FMASK_DEBUG
        if ((s_fmask_trace_budget > 0u) || (is_eto != 0u) || (suppress != 0u) || (mask != 0u))
        {
            PrintfToUart(M0P_UART2,
                         "[ETO][FMASK] idx=%u ch=%u name=%s iseto=%u done=%u wait=%u mv=%u active=%u skip=%u\r\n",
                         (unsigned)i,
                         (unsigned)(i + 1u),
                         name,
                         (unsigned)is_eto,
                         (unsigned)s_eto_prime_done[i],
                         (unsigned)s_eto_prime_wait_100ms[i],
                         (unsigned)mv,
                         (unsigned)EtoWarmup_IsActive(i),
                         (unsigned)suppress);
        }
#endif
    }

#if ETO_FMASK_DEBUG
    if (s_fmask_trace_budget > 0u)
        s_fmask_trace_budget--;
#endif

    return mask;
}

static void GasSensor_CheckVoltFault(uint8_t ch, float vgas)
{
    uint8_t is_fault_voltage;
    if (ch >= 5u)
    {
        return;
    }

    GasFaultRt_t *rt = &g_fault_rt[ch];

    /* 鍔熻兘璇存槑 */
    if (!g_sensors[ch].channel_enable)
    {
        rt->volt_cnt = 0;
        rt->volt_fault = 0;
        return;
    }

    if (GasSensor_EtoShouldSuppressFault(ch))
    {
        rt->volt_cnt = 0;
        rt->volt_fault = 0;
        return;
    }

    /* 功能说明 */
    if (g_sensor_fault_detection_disabled)
    {
        rt->volt_cnt = 0;
        rt->volt_fault = 0;
        return;
    }

    if (GasSensor_IsOxygenChannel(ch) && LoraAdcGuard_IsActive())
    {
        rt->volt_cnt = 0;
        O2LoraGuard_Debug("O2G6", ch);
        return;
    }

    is_fault_voltage = (uint8_t)((vgas < GAS_VOLT_MIN || vgas > GAS_VOLT_MAX) ? 1u : 0u);
    if (is_fault_voltage)
    {
        if (rt->volt_cnt < SENSOR_FAULT_CONFIRM_COUNT)
            rt->volt_cnt++;

        if (rt->volt_cnt >= SENSOR_FAULT_CONFIRM_COUNT)
            rt->volt_fault = 1;
    }
    else
    {
        rt->volt_cnt = 0;
        rt->volt_fault = 0;
    }
}

static uint8_t GasSensor_IsOxygenChannel(uint8_t ch)
{
    uint8_t gi;
    const char *name0;
    const char *name1;
    const char *runtime_name;

    if (ch >= 5)
        return 0;

    if (g_struParam.struChannel[ch].channelState == 0)
        return 0;

    if (g_struParam.struChannel[ch].workModeIndex == WORK_MODE_OXYGEN)
        return 1;

    gi = g_struParam.struChannel[ch].gapIndex;
    if (gi < 92)
    {
        name0 = gc_szGapName[gi][0];
        name1 = gc_szGapName[gi][1];
        if (name0 && strcmp(name0, "姘ф皵") == 0)
            return 1;
        if (name1 && strcmp(name1, "O2") == 0)
            return 1;
    }

    runtime_name = g_sensors[ch].gas_name;
    if (runtime_name)
    {
        if (strcmp(runtime_name, "姘ф皵") == 0) return 1;
        if (strcmp(runtime_name, "O2") == 0) return 1;
        if (strcmp(runtime_name, "姘ф皵,O2") == 0) return 1;
        if (strcmp(runtime_name, "姘ф皵锛孫2") == 0) return 1;
    }

    return 0;
}
// 鍔熻兘璇存槑
uint8_t GasSensor_IsOxygenRuntimeChannel(uint8_t ch)
{
    return GasSensor_IsOxygenChannel(ch);
}

static uint8_t GasSensor_IsEtoChannel(uint8_t ch)
{
    uint8_t is_eto;
    const char *name;

    if (ch >= 5u)
        return 0u;

    if ((ch != 2u) && (ch != 4u))
        return 0u;

    if (g_sensors[ch].channel_enable == 0u)
        return 0u;

    name = g_sensors[ch].gas_name;
    if (name == NULL || name[0] == '\0')
        return 0u;

    is_eto = GasName_HasEtoTag(name);
    EtoChannel_Debug(ch, is_eto);
    return is_eto;
}

uint8_t GasSensor_EtoShouldSuppressFault(uint8_t ch)
{
    if (ch >= 5u)
        return 0u;

    if (!GasSensor_IsEtoChannel(ch))
        return 0u;

    if (EtoWarmup_IsActive(ch))
        return 1u;

    if (!s_eto_prime_done[ch] && (s_eto_prime_wait_100ms[ch] < ETO_PRIME_TIMEOUT_100MS))
        return 1u;

    return 0u;
}

static void EtoWarmup_PrimeStartupOne(uint8_t ch)
{
    uint16_t mv;
    float v_sensor;
    uint8_t active;
    uint8_t valid;

    if (ch >= 5u)
        return;

    if (!GasSensor_IsEtoChannel(ch))
    {
        s_eto_prime_done[ch] = 1u;
        return;
    }

    if (s_eto_prime_done[ch])
        return;

    mv = GasSensor_GetVoltage_mV(ch);
    valid = (mv != 0u) ? 1u : 0u;

    if (!valid)
    {
        if (s_eto_prime_wait_100ms[ch] >= ETO_PRIME_TIMEOUT_100MS)
        {
            s_eto_prime_done[ch] = 1u;
            s_eto_prime_wait_100ms[ch] = 0u;
            if (!s_eto_prime_retry_log[ch])
            {
#if ETO_DEBUG
                PrintfToUart(M0P_UART2,
                             "[ETO][WARM] ch=%u mv=%u active=0 valid=0 retry=0 timeout=1\r\n",
                             (unsigned)(ch + 1u),
                             (unsigned)mv);
#endif
                s_eto_prime_retry_log[ch] = 1u;
            }
        }
        else if (!s_eto_prime_retry_log[ch])
        {
#if ETO_DEBUG
            PrintfToUart(M0P_UART2,
                         "[ETO][WARM] ch=%u mv=%u active=0 valid=0 retry=1\r\n",
                         (unsigned)(ch + 1u),
                         (unsigned)mv);
#endif
            s_eto_prime_retry_log[ch] = 1u;
        }
        return;
    }

    v_sensor = (float)mv / 1000.0f;
    EtoWarmup_Update(ch, v_sensor);
    active = EtoWarmup_IsActive(ch);

    if (active)
    {
        GasSensor_CheckVoltFault(ch, v_sensor);
    }

#if ETO_DEBUG
    PrintfToUart(M0P_UART2,
                 "[ETO][WARM] ch=%u mv=%u active=%u valid=1 retry=0\r\n",
                 (unsigned)(ch + 1u),
                 (unsigned)mv,
                 (unsigned)active);
#endif

    s_eto_prime_done[ch] = 1u;
    s_eto_prime_retry_log[ch] = 0u;
    s_eto_prime_wait_100ms[ch] = 0u;
}

static void EtoWarmup_Update(uint8_t ch, float v_sensor)
{
    if (ch >= 5u)
        return;

    if (!GasSensor_IsEtoChannel(ch))
    {
        s_eto_warmup[ch] = 0u;
        return;
    }

    if (s_eto_warmup[ch] == 0u)
    {
        if (v_sensor >= ETO_WARMUP_ENTER_V)
            s_eto_warmup[ch] = 1u;
    }
    else if (v_sensor <= ETO_WARMUP_EXIT_V)
    {
        s_eto_warmup[ch] = 0u;
    }
}

static void EtoWarmup_PrimeTick100msOne(uint8_t ch)
{
    if (ch >= 5u)
        return;

    if (!GasSensor_IsEtoChannel(ch))
    {
        s_eto_prime_done[ch] = 1u;
        return;
    }

    if (s_eto_prime_done[ch])
        return;

    if (s_eto_prime_wait_100ms[ch] < 0xFFu)
    {
        s_eto_prime_wait_100ms[ch]++;
    }

    if (s_eto_prime_wait_100ms[ch] >= ETO_PRIME_TIMEOUT_100MS)
    {
        s_eto_prime_done[ch] = 1u;
        s_eto_prime_wait_100ms[ch] = 0u;
        if (!s_eto_prime_retry_log[ch])
        {
#if ETO_DEBUG
            uint16_t mv = GasSensor_GetVoltage_mV(ch);
            PrintfToUart(M0P_UART2,
                         "[ETO][WARM] ch=%u mv=%u active=0 valid=0 retry=0 timeout=1\r\n",
                         (unsigned)(ch + 1u),
                         (unsigned)mv);
#endif
            s_eto_prime_retry_log[ch] = 1u;
        }
    }
}

uint8_t EtoWarmup_IsActive(uint8_t ch)
{
    if (ch >= 5u)
        return 0u;

    if (!GasSensor_IsEtoChannel(ch))
        return 0u;

    return (s_eto_warmup[ch] != 0u) ? 1u : 0u;
}

uint8_t EtoWarmup_GetActiveMask(void)
{
    uint8_t mask = 0u;

    for (uint8_t ch = 0u; ch < 5u; ch++)
    {
        if (EtoWarmup_IsActive(ch))
        {
            mask |= (uint8_t)(1u << ch);
        }
    }

    return mask;
}

uint8_t GasSensor_IsVoltFault(void)
{
    return (GasSensor_GetVoltFaultMask() != 0u) ? 1u : 0u;
}

void Adc_ScanAllChannels_Single(void)
{
    uint16_t raw;

    raw = Adc_ReadChannel_Single(AdcExInputCH1);
    if (GasSensor_O2LoraAcceptRaw(0u, raw)) g_sensors[0].raw = raw; // CH1
    raw = Adc_ReadChannel_Single(AdcExInputCH2);
    if (GasSensor_O2LoraAcceptRaw(1u, raw)) g_sensors[1].raw = raw; // CH2
    raw = Adc_ReadChannel_Single(AdcExInputCH3);
    if (GasSensor_O2LoraAcceptRaw(2u, raw)) g_sensors[2].raw = raw; // CH3
    raw = Adc_ReadChannel_Single(AdcExInputCH4);
    if (GasSensor_O2LoraAcceptRaw(3u, raw)) g_sensors[3].raw = raw; // CH4
    raw = Adc_ReadChannel_Single(AdcExInputCH5);
    if (GasSensor_O2LoraAcceptRaw(4u, raw)) g_sensors[4].raw = raw; // CH5
    g_sensors[5].raw = Adc_ReadChannel_Single(AdcExInputCH6); // CH6
}



//---------------------------------------------------------------------
// 鍔熻兘璇存槑
// 鍔熻兘璇存槑
//---------------------------------------------------------------------
void GasSensor_ZeroCalibration(uint8_t ch)
{
    float raw;
    float vzero;
    GasSensor_t cfg;

    if (ch >= 5)
        return;

    if (EtoWarmup_IsActive(ch))
        return;

    if (GasSensor_IsOxygenChannel(ch) && LoraAdcGuard_IsActive())
        return;

    if (GasSensor_IsOxygenChannel(ch))
        return;

    /* 鍔熻兘璇存槑 */
    if (!s_adc_acc[ch].ready)
        return;

    /* 鍔熻兘璇存槑 */
    raw = g_sensors[ch].raw;

    /* 鍔熻兘璇存槑 */
    vzero = raw *  ADC_TO_VOLT;

    /* 鍔熻兘璇存槑 */
    if (CurrentSensor_LoadOne(ch, &cfg) != 0)
    {
        memset(&cfg, 0, sizeof(cfg));
        cfg.id = ch;
    }

    /* 鍔熻兘璇存槑 */
    cfg.vzero = vzero;

    CurrentSensor_SaveOne(ch, &cfg);

    /* 鍔熻兘璇存槑 */
    g_sensors[ch].vzero = vzero;

    conc_filter_reset(ch);
}




//---------------------------------------------------------------------
// 鍔熻兘璇存槑
//---------------------------------------------------------------------
uint8_t GasSensor_SpanCalibration(uint8_t ch, float std_ppm)
{
    GasSensor_t cfg;
    float vgas, sens, vfull, dir;
    float dv;

    /* 鍔熻兘璇存槑 */
    if (ch >= 5)
        return 1;

    if (EtoWarmup_IsActive(ch))
        return 3;

    /* 鍔熻兘璇存槑 */
    if (GasSensor_IsOxygenChannel(ch) && LoraAdcGuard_RecentlyActive())
        return 3;

    if (std_ppm <= 0.0f)
        return 2;

    /* 鍔熻兘璇存槑 */
    if (!s_adc_acc[ch].ready)
        return 3;

    /* 鍔熻兘璇存槑 */
    if (!GasSensor_IsOxygenChannel(ch) && (s_vRun[ch].fluct10 > FLUCT_LIMIT))
        return 4;

    /* 鍔熻兘璇存槑 */
    if (CurrentSensor_LoadOne(ch, &cfg) != 0)
        return 5;

    if (GasSensor_IsOxygenChannel(ch))
        cfg.vzero = OXYGEN_FIXED_ZERO_VOLTAGE_V;

    /* 鍔熻兘璇存槑 */
    if (cfg.vzero <= 0.0f || cfg.range <= 0.0f)
        return 6;

    /* 鍔熻兘璇存槑 */
    vgas = g_sensors[ch].raw * ADC_TO_VOLT;

    /* 鍔熻兘璇存槑 */
    dir = (cfg.flag_updown) ? 1.0f : -1.0f;

    /* 鍔熻兘璇存槑 */
    dv = dir * (vgas - cfg.vzero);

    /* 鍔熻兘璇存槑 */
    if (dv < 0.005f)
        return 10;

    /* 鍔熻兘璇存槑 */
    sens = dv / std_ppm;

    /* 鍔熻兘璇存槑 */
    if (sens <= 0.0f)
        return 7;

    /* 鍔熻兘璇存槑 */
    vfull = cfg.vzero + dir * sens * cfg.range;

    /* 鍔熻兘璇存槑 */
    if (vfull < ADC_MIN_V || vfull > ADC_MAX_V)
        return 8;

    /* 鍔熻兘璇存槑 */
    cfg.sensitivity = sens;

    if (CurrentSensor_SaveOne(ch, &cfg) != 0)
        return 9;

    /* 鍔熻兘璇存槑 */
    g_sensors[ch].sensitivity = cfg.sensitivity;
    g_sensors[ch].vzero = cfg.vzero;

    conc_filter_reset(ch);

#if 0
    PrintfToUart(M0P_UART2,
        "[SPAN] CH%u std=%.1fppm V=%.4f V0=%.4f dV=%.4f sens=%.6f\r\n",
        ch, std_ppm, vgas, cfg.vzero, dv, cfg.sensitivity);
#endif

    return 0;
}
/**
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 *       ch >= 5
 *
 * 鍔熻兘璇存槑
 *       std_ppm <= 0
 *
 * 鍔熻兘璇存槑
 *       s_adc_acc[ch].ready == 0
 *
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 *       sens <= 0
 *
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 *   E1 ~ E10
 * 鍔熻兘璇存槑
 */




float GasSensor_CalcConc(uint8_t ch, float vgas)
{
    GasSensor_t *cfg = &g_sensors[ch];
    float dir;
    float dv;
    float zero_v;

    /* 鍔熻兘璇存槑 */
    if (cfg->sensitivity <= 0.0f)
        return 0.0f;

    /* 鍔熻兘璇存槑 */
    dir = (cfg->flag_updown) ? 1.0f : -1.0f;

    /* 姘ф皵閫氶亾娴撳害璁＄畻鍥哄畾浣跨敤20mV闆剁偣锛屼笉渚濊禆鍙厤缃畍zero */
    if (GasSensor_IsOxygenChannel(ch))
        zero_v = OXYGEN_FIXED_ZERO_VOLTAGE_V;
    else
        zero_v = cfg->vzero;

    /* 鍔熻兘璇存槑 */
    dv = dir * (vgas - zero_v);

    /* 鍔熻兘璇存槑 */
    if (dv <= 0.0f)
        return 0.0f;

    /* 鍔熻兘璇存槑 */
    return dv / cfg->sensitivity;
}
////--------------------------------------------------------
// 鍔熻兘璇存槑
////--------------------------------------------------------



void GasSensor_UpdateConc(uint8_t ch)
{
    if (ch >= 5)
        return;

    GasSensor_t *cfg = &g_sensors[ch];
    s_gas_over_range[ch] = 0u;

    /* 閸旂喕鍏樼拠瀛樻 */
    float vgas = cfg->raw * ADC_TO_VOLT;

    EtoWarmup_Update(ch, vgas);
    if (EtoWarmup_IsActive(ch))
    {
        GasSensor_CheckVoltFault(ch, vgas);
        cfg->conc = 0.0f;
        g_struSys.gapConcentration[ch] = 0.0f;
        conc_filter_reset(ch);
        return;
    }

    /* 鍔熻兘璇存槑 */
    /* vgas already declared above */
    GasSensor_CheckVoltFault(ch, vgas);
    /* 鍔熻兘璇存槑 */
    float conc_raw = GasSensor_CalcConc(ch, vgas);
    float conc_raw_before = conc_raw;
    uint8_t conc_raw_over_range = 0u;
    uint8_t o2_is_channel = GasSensor_IsOxygenChannel(ch);
    uint8_t o2_lora_guard = (o2_is_channel && LoraAdcGuard_ShouldGuardNextO2Sample()) ? 1u : 0u;
    uint8_t o2_up_limited = 0u;
    uint8_t o2_down_limited = 0u;
    float o2_base = 0.0f;
    uint8_t o2_budget = 0u;

#if O2_LORA_GUARD_DEBUG
    if (o2_is_channel)
    {
        o2_budget = LoraAdcGuard_GetO2GuardSampleBudget();
        if (s_o2_lora_clean_valid[ch])
            o2_base = s_o2_lora_clean_conc[ch];

        PrintfToUart(M0P_UART2,
                     "[O2G] ch=%u guard=%u valid=%u budget=%u base=%.3f raw_before=%.3f\r\n",
                     (unsigned)(ch + 1u),
                     (unsigned)o2_lora_guard,
                     (unsigned)s_o2_lora_clean_valid[ch],
                     (unsigned)o2_budget,
                     o2_base,
                     conc_raw_before);
    }
#endif

    /* 鍔熻兘璇存槑 */
    if (conc_raw <= cfg->zero_hide)
        conc_raw = 0.0f;

    if (o2_lora_guard)
    {
        if (s_o2_lora_clean_valid[ch])
        {
            o2_base = s_o2_lora_clean_conc[ch];

            if (conc_raw > (o2_base + O2_LORA_UP_STEP_LIMIT))
            {
                float raw_before = conc_raw;
                conc_raw = o2_base + O2_LORA_UP_STEP_LIMIT;
                o2_up_limited = 1u;
                O2LoraGuard_Debug("O2G4", ch);
                O2LoraGuardClamp_Debug(ch, o2_base, conc_raw_before, conc_raw);
#if O2_LORA_GUARD_DEBUG
                PrintfToUart(M0P_UART2,
                             "[O2G] PRE_CLAMP ch=%u base=%.3f raw_before=%.3f raw_after=%.3f\r\n",
                             (unsigned)(ch + 1u),
                             o2_base,
                             raw_before,
                             conc_raw);
#endif
            }
            else if (conc_raw < (o2_base - O2_LORA_DOWN_STEP_LIMIT))
            {
                float raw_before = conc_raw;
                conc_raw = o2_base - O2_LORA_DOWN_STEP_LIMIT;
                o2_down_limited = 1u;
#if O2_LORA_GUARD_DEBUG
                PrintfToUart(M0P_UART2,
                             "[O2G] PRE_CLAMP ch=%u base=%.3f raw_before=%.3f raw_after=%.3f\r\n",
                             (unsigned)(ch + 1u),
                             o2_base,
                             raw_before,
                             conc_raw);
#endif
            }
        }
    }

    /* 鍔熻兘璇存槑 */
    if ((cfg->range > 0.0f) && (conc_raw > cfg->range))
    {
        conc_raw_over_range = 1u;
        conc_raw = cfg->range;
    }

    /* 鍔熻兘璇存槑 */
    float conc_f = conc_filter(ch, conc_raw);
    float conc_f_before = conc_f;

    if (o2_lora_guard && s_o2_lora_clean_valid[ch])
    {
        if (conc_f > (o2_base + O2_LORA_UP_STEP_LIMIT))
        {
            float conc_f_raw = conc_f;
            conc_f = o2_base + O2_LORA_UP_STEP_LIMIT;
            o2_up_limited = 1u;
#if O2_LORA_GUARD_DEBUG
            PrintfToUart(M0P_UART2,
                         "[O2G] POST_CLAMP ch=%u base=%.3f conc_f_before=%.3f conc_f_after=%.3f\r\n",
                         (unsigned)(ch + 1u),
                         o2_base,
                         conc_f_raw,
                         conc_f);
#endif
        }
        else if (conc_f < (o2_base - O2_LORA_DOWN_STEP_LIMIT))
        {
            float conc_f_raw = conc_f;
            conc_f = o2_base - O2_LORA_DOWN_STEP_LIMIT;
            o2_down_limited = 1u;
#if O2_LORA_GUARD_DEBUG
            PrintfToUart(M0P_UART2,
                         "[O2G] POST_CLAMP ch=%u base=%.3f conc_f_before=%.3f conc_f_after=%.3f\r\n",
                         (unsigned)(ch + 1u),
                         o2_base,
                         conc_f_raw,
                         conc_f);
#endif
        }
    }

    if (cfg->range > 0.0f)
    {
        float ol_trigger_value = cfg->range * 0.995f;
        float ol_release_value = cfg->range * 0.98f;

        if (s_gas_over_range[ch])
        {
            if (conc_f < ol_release_value)
                s_gas_over_range[ch] = 0u;
        }
        else
        {
            if (conc_raw_over_range && (conc_f >= ol_trigger_value))
                s_gas_over_range[ch] = 1u;
        }
    }
    else
    {
        s_gas_over_range[ch] = 0u;
    }

    /* 鍔熻兘璇存槑 */
    cfg->conc = conc_f;

    if (GasSensor_IsOxygenChannel(ch))
    {
        s_o2_lora_last_stable_raw[ch] = (uint16_t)(cfg->raw + 0.5f);
        s_o2_lora_last_stable_vgas[ch] = vgas;
        s_o2_lora_last_stable_conc[ch] = conc_f;
        s_o2_lora_last_stable_valid[ch] = 1u;
        s_o2_lora_last_stable_run_valid[ch] = 1u;

        s_o2_lora_clean_conc[ch] = conc_f;
        s_o2_lora_clean_valid[ch] = 1u;

        if (!o2_lora_guard)
        {
#if O2_LORA_GUARD_DEBUG
            {
                static uint8_t s_o2_base_log_div[5] = {0};
                if (++s_o2_base_log_div[ch] >= 10u)
                {
                    s_o2_base_log_div[ch] = 0u;
                    PrintfToUart(M0P_UART2,
                                 "[O2G] BASE_UPDATE ch=%u base=%.3f conc_f=%.3f\r\n",
                                 (unsigned)(ch + 1u),
                                 s_o2_lora_clean_conc[ch],
                                 conc_f);
                }
            }
#endif
        }
        else
        {
            LoraAdcGuard_ConsumeO2GuardSample();
        }

#if O2_LORA_GUARD_DEBUG
        if (o2_lora_guard)
        {
            o2_budget = LoraAdcGuard_GetO2GuardSampleBudget();
        }
#endif
        O2LoraGuardDecision_Debug(ch,
                                  o2_lora_guard,
                                  o2_budget,
                                  o2_base,
                                  conc_raw_before,
                                  conc_raw,
                                  conc_f_before,
                                  conc_f,
                                  o2_up_limited,
                                  o2_down_limited);

        O2LoraGuard_Debug("O2G3", ch);
    }

#if 0
    PrintfToUart(M0P_UART2,
        "[GAS] CH%u "
        "ADC=%4u "
        "V=%.4f "
        "V0=%.4f "
        "S=%.6f "
        "Range=%.2f "
        "PPMraw=%6.2f "
        "PPMfilt=%6.2f\r\n",
        ch,
        (unsigned)cfg->raw,
        vgas,
        cfg->vzero,
        cfg->sensitivity,
        cfg->range,
        conc_raw,
        cfg->conc);
#endif
}

uint8_t GasSensor_IsOverRange(uint8_t ch)
{
    if (ch >= 5u)
        return 0u;

    return s_gas_over_range[ch] ? 1u : 0u;
}

//---------------------------------------------------------------------
// 鍔熻兘璇存槑
// 鍔熻兘璇存槑
//---------------------------------------------------------------------
void GasSensor_SyncToSystemData(void)
{
    for (uint8_t i = 0; i < 5; i++)
    {
        g_struSys.gapConcentration[i] = g_sensors[i].conc;
    }
}

//---------------------------------------------------------------------
// 鍔熻兘璇存槑
//---------------------------------------------------------------------
static int GasSensor_IsReasonable(const GasSensor_t *cfg)
{
    if (cfg->id >= 5)
        return 0;

    if (!isfinite(cfg->vzero))
        return 0;

    if (cfg->flag_updown > 8)
        return 0;

    if (!isfinite(cfg->zero_hide) || cfg->zero_hide < 0.0f)
        return 0;

   
    return 1;
}


static void GasSensor_DefaultInitOne(GasSensor_t *s, uint8_t id)
{
    memset(s, 0, sizeof(GasSensor_t));

    s->id = id;

    s->vref = 3.3f;
    s->raw  = 0;
    s->conc = 0.0f;

    strncpy(s->gas_name, "GAS", GAS_NAME_SIZE - 1);
    s->gas_name[GAS_NAME_SIZE - 1] = '\0';

    s->vzero       = 0.0f;
    s->sensitivity = 0.1f;   /* 0.01 V / ppm = 10 mV / ppm锛堝畨鍏ㄥ崰浣嶏級 */

    s->zero_hide   = 0.0f;
    s->flag_updown = 1;

    s->work_enable    = 1;
    s->alarm_enable   = 1;
    s->channel_enable = 1;
	  

}

void GasSensor_InitAll(void)
{
    GasSensor_t cfg;
    memset(s_eto_warmup, 0, sizeof(s_eto_warmup));
    memset(s_eto_prime_done, 0, sizeof(s_eto_prime_done));
    memset(s_eto_prime_retry_log, 0, sizeof(s_eto_prime_retry_log));
    memset(s_eto_prime_wait_100ms, 0, sizeof(s_eto_prime_wait_100ms));

    for (uint8_t i = 0; i < 5; i++)
    {
        /* =====================================================
         * 鍔熻兘璇存槑
         * ===================================================== */
        GasSensor_DefaultInitOne(&g_sensors[i], i);

        /* =====================================================
         * 鍔熻兘璇存槑
         * ===================================================== */
        if (CurrentSensor_LoadOne(i, &cfg) == 0 &&
            GasSensor_IsReasonable(&cfg))
        {
            /* 鍔熻兘璇存槑 */
            g_sensors[i].id = cfg.id;

            memcpy(g_sensors[i].gas_name, cfg.gas_name, GAS_NAME_SIZE);
            g_sensors[i].gas_name[GAS_NAME_SIZE - 1] = '\0';

            g_sensors[i].unit            = cfg.unit;
            g_sensors[i].decimal_places  = cfg.decimal_places;

            /* 鍔熻兘璇存槑 */
            g_sensors[i].vzero           = cfg.vzero;
            g_sensors[i].sensitivity     = cfg.sensitivity;   /* V / ppm */
            g_sensors[i].flag_updown     = cfg.flag_updown;

            /* 鍔熻兘璇存槑 */
            g_sensors[i].zero_hide       = cfg.zero_hide;
            g_sensors[i].range           = cfg.range;

            /* 鍔熻兘璇存槑 */
            g_sensors[i].high_alarm      = cfg.high_alarm;
            g_sensors[i].low_alarm       = cfg.low_alarm;
            g_sensors[i].twa             = cfg.twa;
            g_sensors[i].stel            = cfg.stel;
            

            /* 鍔熻兘璇存槑 */
            g_sensors[i].work_enable     = cfg.work_enable;
            g_sensors[i].alarm_enable    = cfg.alarm_enable;
            g_sensors[i].channel_enable  = cfg.channel_enable;

            g_sensors[i].reserve         = cfg.reserve;
        }
        else
        {
            /* =================================================
             * 鍔熻兘璇存槑
             * ================================================= */
//            GasSensor_t save = g_sensors[i];

//            save.head.magic   = GAS_SENSOR_MAGIC;
//            save.head.version = GAS_SENSOR_VERSION;
//            save.head.length  = sizeof(GasSensor_t);

            /* 鍔熻兘璇存槑 */
            // CurrentSensor_SaveOne(i, &save);
        }

        /* 鍔熻兘璇存槑 */
    }

#if ETO_DEBUG
    EtoChannel_PrintStartup();
#endif

}

void GasSensor_EtoWarmup_PrimeStartup(void)
{
    for (uint8_t ch = 0; ch < 5u; ch++)
    {
        EtoWarmup_PrimeStartupOne(ch);
    }
}

void GasSensor_EtoWarmup_PrimeTick100ms(void)
{
    for (uint8_t ch = 0u; ch < 5u; ch++)
    {
        EtoWarmup_PrimeTick100msOne(ch);
    }
}


/**
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 *
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 * 鍔熻兘璇存槑
 */
void GasSensor_UART_Handler(char *buf, uint8_t len)
{
    buf[len] = 0; // 鍔熻兘璇存槑

    // 鍔熻兘璇存槑
    // 鍔熻兘璇存槑
    if (strncmp(buf, "ZERO,", 5) == 0)
    {
        uint8_t ch = (uint8_t)atoi(buf + 5);
        if (ch < 5)
        {
            GasSensor_ZeroCalibration(ch);
            PrintfToUart(M0P_UART2, "闆剁偣鏍″噯锛欳H%d vzero=%.3f V\r\n", ch, g_sensors[ch].vzero);
        }
        else
        {
            PrintfToUart(M0P_UART2, "閫氶亾鍙锋棤鏁圽r\n");
        }
        return;
    }

    // 鍔熻兘璇存槑
    // 鍔熻兘璇存槑
    if (strncmp(buf, "SPAN,", 5) == 0)
    {
        char *p = buf + 5;
        uint8_t ch = (uint8_t)atoi(p);

        p = strchr(p, ','); // 鍔熻兘璇存槑
        if (p)
        {
            float std_ppm = (float)atof(p + 1);
            if (ch < 5 && std_ppm > 0)
            {
                GasSensor_SpanCalibration(ch, std_ppm);
                PrintfToUart(M0P_UART2, "璺ㄥ害鏍″噯锛欳H%d sensitivity=%.3f V/ppm\r\n",
                             ch, g_sensors[ch].sensitivity);
            }
            else
            {
                PrintfToUart(M0P_UART2, "鍙傛暟鏃犳晥\r\n");
            }
        }
        return;
    }

 // 鍔熻兘璇存槑
// 鍔熻兘璇存槑
if (strcmp(buf, "SHOW") == 0)
{
    GasSensor_t cfg;

    PrintfToUart(M0P_UART2,
        "================ Flash GasSensor (Single-Point Model) ================\r\n");

    for (uint8_t i = 0; i < 5; i++)
    {
        if (CurrentSensor_LoadOne(i, &cfg) == 0)
        {
            /* 鍔熻兘璇存槑 */
            cfg.gas_name[GAS_NAME_SIZE - 1] = '\0';

            PrintfToUart(M0P_UART2,
                "----------------------------------------------------------------\r\n");
            PrintfToUart(M0P_UART2, "CH%u\r\n", i);

            /* 鍔熻兘璇存槑 */
            PrintfToUart(M0P_UART2, "id=%u\r\n", cfg.id);
            PrintfToUart(M0P_UART2, "gas_name=%s\r\n", cfg.gas_name);
            PrintfToUart(M0P_UART2, "unit=%u\r\n", cfg.unit);

            /* 鍔熻兘璇存槑 */
            PrintfToUart(M0P_UART2, "vzero=%.6f V\r\n", cfg.vzero);
            PrintfToUart(M0P_UART2, "sensitivity=%.6f V/ppm\r\n", cfg.sensitivity);
            PrintfToUart(M0P_UART2, "flag_updown=%u (1=up,0=down)\r\n", cfg.flag_updown);

            /* 鍔熻兘璇存槑 */
            if (cfg.sensitivity > 0.0f)
            {
                float slope_ppm_per_v = 1.0f / cfg.sensitivity;
                PrintfToUart(M0P_UART2,
                    "slope=%.3f ppm/V\r\n", slope_ppm_per_v);
            }
            else
            {
                PrintfToUart(M0P_UART2,
                    "slope=INVALID (sensitivity <= 0)\r\n");
            }

            /* 鍔熻兘璇存槑 */
            

            /* 鍔熻兘璇存槑 */
            PrintfToUart(M0P_UART2, "range=%.3f ppm\r\n", cfg.range);
            PrintfToUart(M0P_UART2, "zero_hide=%.3f ppm\r\n", cfg.zero_hide);
            PrintfToUart(M0P_UART2, "decimal_places=%u\r\n", cfg.decimal_places);

            /* 鍔熻兘璇存槑 */
            PrintfToUart(M0P_UART2, "high_alarm=%.3f ppm\r\n", cfg.high_alarm);
            PrintfToUart(M0P_UART2, "low_alarm=%.3f ppm\r\n", cfg.low_alarm);
            PrintfToUart(M0P_UART2, "twa=%.3f ppm\r\n", cfg.twa);
            PrintfToUart(M0P_UART2, "stel=%.3f ppm\r\n", cfg.stel);

            /* 鍔熻兘璇存槑 */
            PrintfToUart(M0P_UART2, "work_enable=%u\r\n", cfg.work_enable);
            PrintfToUart(M0P_UART2, "alarm_enable=%u\r\n", cfg.alarm_enable);
            PrintfToUart(M0P_UART2, "channel_enable=%u\r\n", cfg.channel_enable);

            /* 鍔熻兘璇存槑 */
            PrintfToUart(M0P_UART2, "raw=%.3f (runtime)\r\n", cfg.raw);
            PrintfToUart(M0P_UART2, "vref=%.3f V (runtime)\r\n", cfg.vref);
            PrintfToUart(M0P_UART2, "conc=%.3f ppm (runtime)\r\n", cfg.conc);
        }
        else
        {
            PrintfToUart(M0P_UART2,
                "CH%u | 鏃犳湁鏁堝弬鏁帮紙CRC閿欒鎴栨湭鍐欏叆锛塡r\n", i);
        }
    }

    PrintfToUart(M0P_UART2,
        "================================================================\r\n");
    return;
}



    // 鍔熻兘璇存槑
    PrintfToUart(M0P_UART2, "鏈煡鍛戒护锛?s\r\n", buf);
}





