#include "lora.h"
#include "ddl.h"
#include "gpio.h"
#include "uart.h"
#include "sysctrl.h"
#include <stdio.h>
#include <uart_printf.h>
#include <stdarg.h>
#include <string.h>
#include "Flash_Manager.h"
#include "alarm_manager.h"
#include "tjc_gui_interface.h"
#include "stdlib.h"
#include "wdt.h"

#ifndef LORA_RX_ALARM_POPUP_DEBUG
#define LORA_RX_ALARM_POPUP_DEBUG 0
#endif
#ifndef LORA_RX_DEBUG
#define LORA_RX_DEBUG 1
#endif
#ifndef LORA_RX_ALARM_FRAME_DEBUG
#define LORA_RX_ALARM_FRAME_DEBUG 0
#endif
#ifndef LORA_ADC_GUARD_DEBUG
#define LORA_ADC_GUARD_DEBUG 0
#endif


// External functions
extern void GasSensor_UART_Handler(char *buf, uint8_t len);
/* UART2 work mode */
#define UART2_MODE_DEBUG     1   // CLI / debug
#define UART2_MODE_PROTOCOL  2   // protocol + LoRa

#define UART2_MODE   UART2_MODE_PROTOCOL   // Change mode here only

// ===============================
// DEBUG mode variables
// ===============================


#define UART2_DEBUG_BUF_SIZE  128
static char     uart2_dbg_buf[UART2_DEBUG_BUF_SIZE];
static uint16_t uart2_dbg_len = 0;



// ===============================
// PROTOCOL / LoRa mode variables
// ===============================


volatile uint8_t  rxBuf[RX_BUF_SIZE];
volatile uint16_t rxWrite = 0, rxRead = 0;

uint8_t alarmCnt = 0;

#define UART2_FRAME_MAX  128
#define UART2_RXQ_DEPTH  8u
static uint8_t  uart2_frame[UART2_FRAME_MAX];
static uint16_t uart2_len = 0;
static uint8_t  uart2_state = 0;   // 0=wait AA, 1=wait 55, 2=recv payload
static uint8_t  uart2_rxq_buf[UART2_RXQ_DEPTH][UART2_FRAME_MAX];
static uint16_t uart2_rxq_len[UART2_RXQ_DEPTH];
static volatile uint8_t uart2_rxq_head = 0u;
static volatile uint8_t uart2_rxq_tail = 0u;
static volatile uint8_t uart2_rxq_count = 0u;

extern volatile uint32_t g_tick_10ms;

static volatile uint8_t g_alarm_ready = 0;
static AlarmMsg_t g_alarm_cache;

#define LORA_HEALTH_PERIOD_SEC  20u   // 每30s检测一次
#define LORA_HEALTH_FAIL_LIMIT  2u    // 连续3次收不到即判定故障
#define LORA_HEALTH_AT_RSP_TIMEOUT_MS      2000u
#define LORA_HEALTH_MD0_SETTLE_MS         1000u
#define LORA_HEALTH_RESTORE_WAIT_MS        500u
#define LORA_HEALTH_CHECK_EN    1u    // 1: enable health check
#define LORA_LOW_POWER_WLTIME   1u    // ATK-LORA WLTIME valid range is 0..1
#define LORA_TX_CFG_ENTER_WAIT_T10         50u    // 0.5s
#define LORA_TX_MODE1_POST_OK_WAIT_T10     50u    // 0.5s
#define LORA_NO_AUX_AFTER_MODE1_WAIT_T10   80u    // 0.8s
#define LORA_NO_AUX_AFTER_MODE2_WAIT_T10   100u   // 1.0s
#define LORA_NO_AUX_RF_DONE_WAIT_T10       300u   // 3.0s
#define LORA_CWMODE1_RETRY_MAX             5u
#define LORA_ADC_GUARD_ALARM_TX_TAIL_MS    1000u
#define LORA_ALARM_O2_GUARD_SAMPLES        8u

/* 健康探测结束后恢复通信的统一模式命令，必须与 TX 状态机空闲模式一致 */
#define LORA_COMM_CWMODE_CMD    "AT+CWMODE=2\r\n"

/*
 * LORA_HEALTH_DEBUG: 健康探测调试日志
 * 输出到 M0P_UART2（LoRa 模块 UART），调试时临时开启即可，
 * 正常运行时请保持 0 避免干扰 LoRa 模块接收。
 */
#ifndef LORA_HEALTH_DEBUG
#define LORA_HEALTH_DEBUG 0
#endif
#ifndef LORA_AT_CONFIG_DEBUG
#define LORA_AT_CONFIG_DEBUG 0
#endif
#ifndef LORA_SLEEP_DISABLE
#define LORA_SLEEP_DISABLE 0
#endif
#ifndef LORA_SLEEP_DELAY_100MS
#define LORA_SLEEP_DELAY_100MS 30u
#endif
#define LORA_AT_CFG_UART M0P_UART0
#define LORA_UART_BAUD_RUN 115200u
#define LORA_AT_CMD_TIMEOUT_MS          800u
#define LORA_AT_CMD_OK_STABLE_DELAY_MS  150u
#define LORA_AT_RESET_WAIT_MS          3000u
#ifndef LORA_AT_LOG_ENABLE
#define LORA_AT_LOG_ENABLE 0
#endif
#ifndef LORA_AT_TIMEOUT_LOG_ENABLE
#define LORA_AT_TIMEOUT_LOG_ENABLE 0
#endif
#ifndef LIFE_LOG_ENABLE
#define LIFE_LOG_ENABLE 0
#endif

typedef enum
{
    LORA_HEALTH_IDLE = 0,
    LORA_HEALTH_WAIT_OK,
} LoraHealthState_t;

/* 非阻塞健康检测状态机 */
typedef enum
{
    LORA_HEALTH_SM_IDLE = 0,
    LORA_HEALTH_SM_ENTER_CFG,
    LORA_HEALTH_SM_WAIT_MD0,
    LORA_HEALTH_SM_SEND_AT,
    LORA_HEALTH_SM_WAIT_OK,
    LORA_HEALTH_SM_RESTORE,
    LORA_HEALTH_SM_DONE,
} LoraHealthSmState_t;

typedef struct
{
    uint8_t enabled;
    uint8_t fault;
    uint8_t state;
    uint8_t period_sec;
    uint8_t wait_sec;
    uint8_t fail_count;
} LoraHealthCtrl_t;

static LoraHealthCtrl_t g_lora_health;

static volatile uint8_t g_lora_ok_flag = 0;
static volatile uint8_t g_lora_at_cfg_ok_mask = 0u;
static uint8_t g_lora_ok_state = 0;
static volatile uint8_t g_lora_at_mode_active = 0u;
static volatile uint32_t g_lora_last_activity_t10 = 0u;
static uint16_t g_lora_node_id = NODE_ID;
static uint8_t g_lora_selected_runtime = 1u;
static uint8_t s_ltx_cwmode1_retry = 0u;
static uint8_t s_ltx_cwmode1_ok_wait = 0u;
static volatile uint8_t g_lora_rx_popup_pending = 0;
static volatile uint16_t g_lora_rx_popup_id = 0;
static volatile uint8_t g_lora_rx_popup_type = 0;
static volatile uint8_t g_lora_rx_popup_cnt = 0;
static uint16_t g_lora_rx_last_id = 0;
static uint8_t g_lora_rx_last_type = 0;
static uint8_t g_lora_rx_last_cnt = 0;
static volatile uint8_t s_lora_adc_guard_100ms = 0u;
static volatile uint8_t s_lora_adc_recent_100ms = 0u;
static volatile uint8_t s_lora_alarm_tx_active = 0u;
static volatile uint8_t s_lora_alarm_tx_tail_valid = 0u;
static volatile uint32_t s_lora_alarm_tx_end_t10 = 0u;
static volatile uint8_t s_lora_alarm_o2_guard_samples = 0u;
static SensorLife_t s_life_cache[5];
static uint8_t s_life_cache_valid = 0u;
static uint8_t s_life_dirty_mask = 0u;
static uint32_t s_life_last_rx_tick_t10 = 0u;
static uint8_t s_life_commit_pending = 0u;
static uint8_t Lora_Send_Request(const uint8_t *data, uint16_t len);
static uint8_t Lora_AT_Probe(uint32_t baud);
static uint8_t Lora_AT_SendWaitOk(const char *cmd, uint16_t timeout_ms, uint8_t ok_bit);
static void Lora_AT_DelayMsFeed(uint16_t ms);
static uint8_t Lora_AT_SendWaitOkWithTag(const char *cmd, const char *tag, uint16_t timeout_ms, uint8_t ok_bit);

#define LIFE_CACHE_COMMIT_DELAY_T10 50u /* 500ms */

static void Lora_LifeCache_InitIfNeeded(void)
{
    uint8_t i;
    if (s_life_cache_valid)
        return;

    for (i = 0u; i < 5u; i++)
    {
        Flash_Read_SensorLife(i, &s_life_cache[i]);
    }
    s_life_cache_valid = 1u;
}

static void Lora_LifeCache_MarkUpdate(uint8_t ch, const SensorLife_t *life, uint32_t now_t10)
{
    if ((ch >= 5u) || (life == NULL))
        return;
    Lora_LifeCache_InitIfNeeded();
    s_life_cache[ch] = *life;
    s_life_dirty_mask |= (uint8_t)(1u << ch);
    s_life_last_rx_tick_t10 = now_t10;
    s_life_commit_pending = 1u;
#if LIFE_LOG_ENABLE
    PrintfToUart(M0P_UART2, "[LIFE][CACHE] ch=%u dirty=0x%02X\r\n", (unsigned)(ch + 1u), (unsigned)s_life_dirty_mask);
#endif
}

static void Lora_LifeCache_CommitIfNeeded(uint32_t now_t10, uint8_t force)
{
    int rc;
    if (!s_life_commit_pending || s_life_dirty_mask == 0u)
        return;

    if (!force)
    {
        if ((now_t10 - s_life_last_rx_tick_t10) < LIFE_CACHE_COMMIT_DELAY_T10)
            return;
    }

#if LIFE_LOG_ENABLE
    PrintfToUart(M0P_UART2, "[LIFE][CACHE] commit dirty=0x%02X\r\n", (unsigned)s_life_dirty_mask);
#endif
    rc = Flash_Save_SensorLife_Multi(s_life_cache, 5u);
    if (rc == 0)
    {
#if LIFE_LOG_ENABLE
        PrintfToUart(M0P_UART2, "[LIFE][CACHE] commit ok\r\n");
#endif
        s_life_dirty_mask = 0u;
        s_life_commit_pending = 0u;
    }
    else
    {
        PrintfToUart(M0P_UART2, "[LIFE][CACHE] commit failed\r\n");
    }
}

/* Post-health sleep state machine: re-enter CWMODE=2 after health probe */
static uint8_t s_ph_sleep_delay = 0;    /* countdown in 100ms ticks, 0=idle */
static uint8_t s_ph_sleep_step  = 0;    /* 0=idle, 1=MD0=1, 2=wait, 3=send, 4=wait, 5=MD0=0 */
static uint32_t s_ph_sleep_tick = 0;    /* timestamp for step timing */

/* 非阻塞健康检测状态机变量 */
static LoraHealthSmState_t s_hsm_state = LORA_HEALTH_SM_IDLE;
static uint32_t s_hsm_tick_t10 = 0;


void LoraAdcGuard_Start(uint8_t ticks)
{
    if (s_lora_adc_guard_100ms < ticks)
        s_lora_adc_guard_100ms = ticks;

    if (s_lora_adc_recent_100ms < LORA_ADC_RECENT_TICKS_100MS)
        s_lora_adc_recent_100ms = LORA_ADC_RECENT_TICKS_100MS;

#if LORA_ADC_GUARD_DEBUG
    PrintfToUart(M0P_UART2, "LG01 guard=%u recent=%u\r\n",
                 (unsigned)s_lora_adc_guard_100ms,
                 (unsigned)s_lora_adc_recent_100ms);
#endif
}

uint8_t LoraAdcGuard_IsActive(void)
{
    return (s_lora_adc_guard_100ms > 0u) ? 1u : 0u;
}

uint8_t LoraAdcGuard_RecentlyActive(void)
{
    return ((s_lora_adc_guard_100ms > 0u) || (s_lora_adc_recent_100ms > 0u)) ? 1u : 0u;
}

void LoraAdcGuard_Tick100ms(void)
{
    if (s_lora_adc_guard_100ms > 0u)
    {
        s_lora_adc_guard_100ms--;
        if (s_lora_adc_guard_100ms == 0u)
            s_lora_adc_recent_100ms = LORA_ADC_RECENT_TICKS_100MS;
        return;
    }

    if (s_lora_adc_recent_100ms > 0u)
        s_lora_adc_recent_100ms--;
}

void LoraAdcGuard_AlarmTxBegin(void)
{
    s_lora_alarm_tx_active = 1u;
    s_lora_alarm_o2_guard_samples = LORA_ALARM_O2_GUARD_SAMPLES;
#if LORA_ADC_GUARD_DEBUG
    PrintfToUart(M0P_UART2, "[LORA][O2G] ALARM_TX_BEGIN tick=%lu budget=%u\r\n",
                 (unsigned long)g_tick_10ms,
                 (unsigned)s_lora_alarm_o2_guard_samples);
#endif
}

void LoraAdcGuard_AlarmTxEnd(void)
{
    s_lora_alarm_tx_active = 0u;
    s_lora_alarm_tx_end_t10 = g_tick_10ms;
    s_lora_alarm_tx_tail_valid = 1u;
    s_lora_alarm_o2_guard_samples = LORA_ALARM_O2_GUARD_SAMPLES;
#if LORA_ADC_GUARD_DEBUG
    PrintfToUart(M0P_UART2, "[LORA][O2G] ALARM_TX_END tick=%lu budget=%u\r\n",
                 (unsigned long)g_tick_10ms,
                 (unsigned)s_lora_alarm_o2_guard_samples);
#endif
}

uint8_t LoraAdcGuard_IsAlarmTxActive(void)
{
    if (s_lora_alarm_tx_active)
        return 1u;

    if (s_lora_alarm_tx_tail_valid &&
        ((uint32_t)(g_tick_10ms - s_lora_alarm_tx_end_t10) <=
         (uint32_t)(LORA_ADC_GUARD_ALARM_TX_TAIL_MS / 10u)))
    {
        return 1u;
    }

    return 0u;
}

uint8_t LoraAdcGuard_ShouldGuardNextO2Sample(void)
{
    uint8_t ret = (s_lora_alarm_o2_guard_samples > 0u) ? 1u : 0u;
#if LORA_ADC_GUARD_DEBUG
    if (ret)
    {
        PrintfToUart(M0P_UART2, "[LORA][O2G] SHOULD_GUARD tick=%lu active=%u budget=%u\r\n",
                     (unsigned long)g_tick_10ms,
                     (unsigned)LoraAdcGuard_IsAlarmTxActive(),
                     (unsigned)s_lora_alarm_o2_guard_samples);
    }
#endif
    return ret;
}

void LoraAdcGuard_ConsumeO2GuardSample(void)
{
    if (s_lora_alarm_o2_guard_samples > 0u)
    {
#if LORA_ADC_GUARD_DEBUG
        uint8_t before = s_lora_alarm_o2_guard_samples;
#endif
        s_lora_alarm_o2_guard_samples--;
#if LORA_ADC_GUARD_DEBUG
        PrintfToUart(M0P_UART2, "[LORA][O2G] CONSUME budget_before=%u budget_after=%u\r\n",
                     (unsigned)before,
                     (unsigned)s_lora_alarm_o2_guard_samples);
#endif
    }
}

uint8_t LoraAdcGuard_GetO2GuardSampleBudget(void)
{
    return s_lora_alarm_o2_guard_samples;
}

static inline uint32_t BSP_GetTick10ms(void)
{
    return g_tick_10ms;
}


static uint32_t Lora_AirWait_T10(uint16_t len)
{
    (void)len;
    return LORA_NO_AUX_RF_DONE_WAIT_T10;
}

static uint8_t Frame_CalcCrc(uint8_t func, uint8_t len, uint8_t *payload)
{
    uint8_t crc = func ^ len;
    for (uint8_t i = 0; i < len; i++)
        crc ^= payload[i];
    return crc;
}

static void Lora_SetRxAlarmPopupPending(uint16_t node_id, uint8_t alarm_type, uint8_t cnt)
{
    if ((node_id == g_lora_rx_last_id) &&
        (alarm_type == g_lora_rx_last_type) &&
        (cnt == g_lora_rx_last_cnt))
    {
#if LORA_RX_ALARM_POPUP_DEBUG
        PrintfToUart(M0P_UART2, "[LoRaRxAlarm] duplicate ignored id=%u type=%u cnt=%u\r\n",
                     (unsigned)node_id, (unsigned)alarm_type, (unsigned)cnt);
#endif
        return;
    }

    g_lora_rx_last_id = node_id;
    g_lora_rx_last_type = alarm_type;
    g_lora_rx_last_cnt = cnt;

    g_lora_rx_popup_id = node_id;
    g_lora_rx_popup_type = alarm_type;
    g_lora_rx_popup_cnt = cnt;
    g_lora_rx_popup_pending = 1u;

#if LORA_RX_ALARM_POPUP_DEBUG
    PrintfToUart(M0P_UART2, "[LoRaRxAlarm] pending id=%u type=%u cnt=%u\r\n",
                 (unsigned)node_id, (unsigned)alarm_type, (unsigned)cnt);
#endif
}
void Frame_Parse(uint8_t *buf, uint16_t len)
{
     /* Minimum frame length: AA 55 func len crc 0D 0A */
    if (len < 7)
        return;

    /* Frame header check */
    if (buf[0] != 0xAA || buf[1] != 0x55)
        return;

    /* Frame tail check */
    if (buf[len - 2] != 0x0D || buf[len - 1] != 0x0A)
        return;

    uint8_t func     = buf[2];
    uint8_t dataLen  = buf[3];

    /* Length consistency check */
    if (len != (uint16_t)(dataLen + 7U))
        return;

    uint8_t *payload = &buf[4];
    uint8_t crc_rx   = buf[len - 3];

    /* CRC check */
    {
        uint8_t crc_calc = Frame_CalcCrc(func, dataLen, payload);
        if (crc_rx != crc_calc)
        {
#if LORA_RX_DEBUG
            if (func == 0x11u)
            {
                PrintfToUart(M0P_UART2, "[LORA RX] crc bad recv=%02X calc=%02X len=%u\r\n",
                             (unsigned)crc_rx, (unsigned)crc_calc, (unsigned)dataLen);
            }
#endif
            return;
        }
    }

		switch(func)
    {
			
			
			
	  	case 0x01: // comment
			{
					GasName_t gas;
					memset(&gas, 0, sizeof(gas));

					if(dataLen == 0)
					{
							UART2_SendAck(func, 0x01); // comment
							break;
					}

					uint16_t copyLen = (dataLen < sizeof(gas.name)) ? dataLen : sizeof(gas.name);
					memcpy(gas.name, payload, copyLen);

					// comment
					Flash_Save_GasName(gas.name);


					// comment
					UART2_SendAck(func, 0x00);

// comment
//					PrintfToUart(M0P_UART2, "Gas name saved: %.*s\r\n", copyLen, gas.name);
			}
			break;


						case 0x02:  // Zero setting: channels x uint16 LE
			{
					// comment
					if(dataLen != 10)
					{
							UART2_SendAck(func, 0x01); // comment
							break;
					}

					ZeroSet_t zero;

					// comment
					for(int i = 0; i < 5; i++)
					{
							uint8_t low  = payload[i*2];
							uint8_t high = payload[i*2 + 1];

							zero.zero[i] = (uint16_t)(low | (high << 8));
					}

					// comment
					Flash_Save_ZeroSet(&zero);
         GasSensor_MigrateZeroHide_All();
					// comment
					UART2_SendAck(func, 0x00);

					
			}
			break;



			case 0x03: // comment
				{
						BrandName_t brand;
						memset(&brand, 0, sizeof(brand)); // comment

						// comment
						if(dataLen == 0)
						{
								UART2_SendAck(func, 0x01); // comment
								break;
						}

						// comment
						uint16_t copyLen = (dataLen < sizeof(brand.name)) ? dataLen : sizeof(brand.name);
						memcpy(brand.name, payload, copyLen);

						// comment
						Flash_Save_Brand(&brand);

						// comment
						UART2_SendAck(func, 0x00); // comment

						
				}
				break;



        case 0x04: // comment
            if(dataLen == sizeof(Precision_t))
            {
                Flash_Save_Precision((Precision_t*)payload);
                UART2_SendAck(func, 0x00);
							GasSensor_MigratePrecision_All();
            }
            else UART2_SendAck(func, 0x01);
            break;

             case 0x05:
							{
									if (dataLen != 2U && dataLen != 4U)
									{
											UART2_SendAck(func, 0x01);
											break;
									}

									OptionalSet_t opt;
									uint16_t node_id = 0u;
									if (Flash_Read_OptionalSet(&opt) != 0)
									{
											memset(&opt, 0, sizeof(opt));
									}

									opt.lora_enable = payload[0] ? 1 : 0;
									opt.twa_enable  = payload[1] ? 1 : 0;

									if (dataLen == 4U)
									{
											node_id = (uint16_t)payload[2] | ((uint16_t)payload[3] << 8);
											if (node_id < LORA_NODE_ID_MIN || node_id > LORA_NODE_ID_MAX)
											{
													UART2_SendAck(func, 0x01);
													break;
											}
                                            /* OptionalSet.reserved[0..1] stores LoRa node_id in little-endian. */
											opt.reserved[0] = payload[2];
											opt.reserved[1] = payload[3];
									}


									Flash_Save_OptionalSet(&opt);
									g_lora_selected_runtime = opt.lora_enable ? 1u : 0u;
									if (dataLen == 4U)
									{
											g_lora_node_id = node_id;
									}
									if (opt.twa_enable)
										g_sysFlag |= (SYS_TWA | SYS_STEL);
									else
										g_sysFlag &= ~(SYS_TWA | SYS_STEL);
									UART2_SendAck(func, 0x00);
							}
							break;
					 case 0x06: // comment
					{
							if (dataLen == 6U)   // [ch][yearL][yearH][month][day][life_half_year]
							{
									uint8_t ch = payload[0];

							/* comment */
									if (ch >= 5U)
									{
											UART2_SendAck(func, 0x01);
											break;
									}

									SensorLife_t life;

							/* comment */
									life.start_year  = (uint16_t)payload[1]
																	 | ((uint16_t)payload[2] << 8);
									life.start_month = payload[3];
									life.start_day   = payload[4];
							/* comment */
									life.life_year   = payload[5];

							/* comment */
									if (life.start_year < 2000U || life.start_year > 2099U ||
											life.start_month < 1U   || life.start_month > 12U  ||
											life.start_day < 1U     || life.start_day > 31U)
									{
											UART2_SendAck(func, 0x01);
											break;
									}

							/* comment */
									SensorLife_CalcExpiry(&life);

                                    /* 上位机连续下发寿命时做合并提交，避免同扇区短时间连续擦写 */
                                    Lora_LifeCache_MarkUpdate(ch, &life, BSP_GetTick10ms());
                                    if (s_life_dirty_mask == 0x1Fu)
                                    {
                                        Lora_LifeCache_CommitIfNeeded(BSP_GetTick10ms(), 1u);
                                    }

									UART2_SendAck(func, 0x00);
							}
							else
							{
									UART2_SendAck(func, 0x01);
							}
					}
					break;



			case 0x07: // comment
					{
							if(dataLen >= 1)
							{
							uint8_t alarmType = payload[0]; // comment
									Alarm_Trigger(alarmType); // comment

							UART2_SendAck(func, 0x00); // comment
							}
							else
							{
							UART2_SendAck(func, 0x01); // comment
							}
					}
					break;
						 
								case 0x08:
					{
							

							if(dataLen != 1)
							{
									UART2_SendAck(func, 0x01);
									break;
							}

							uint8_t param = payload[0];

							if(param != 0xEE)
							{
									UART2_SendAck(func, 0x01);
									break;
							}

							Flash_Print_All();

							UART2_SendAck(func, 0x00);
					}
					break;
            case 0x09: // comment
					{
							if (dataLen != 91)
							{
							UART2_SendAck(func, 0x01); // comment
//								   PrintfToUart(M0P_UART2,
//            "Factory len err: %u (expect %u)\r\n",
//            dataLen, FACTORY_SET_RX_LEN);
									break;
							}

							uint16_t offset = 0;
//							PrintfToUart(M0P_UART2, "RX len=%u\r\n", dataLen);

							GasSensor_Factory_t fac;

							memset(&fac, 0, sizeof(fac));

							/* comment */
							uint8_t ch = payload[offset++];
							if (ch >= FACTORY_SENSOR_COUNT)
							{
									UART2_SendAck(func, 0x02); // comment
									break;
							}

							/* comment */
							memcpy(fac.gas_name, &payload[offset], GAS_NAME_SIZE);
							offset += GAS_NAME_SIZE;

							/* comment */
							fac.unit = payload[offset++];

							/* comment */
							memcpy(&fac.range, &payload[offset], sizeof(float));
							offset += sizeof(float);

							/* comment */
							fac.decimal_places = payload[offset++];

							/* comment */
							fac.flag_updown = payload[offset++];

							/* comment */
							memcpy(&fac.high_alarm, &payload[offset], sizeof(float));
							offset += sizeof(float);

							memcpy(&fac.low_alarm, &payload[offset], sizeof(float));
							offset += sizeof(float);

							memcpy(&fac.twa, &payload[offset], sizeof(float));
							offset += sizeof(float);

							memcpy(&fac.stel, &payload[offset], sizeof(float));
							offset += sizeof(float);

							/* comment */
							fac.work_enable    = payload[offset++];
							fac.alarm_enable   = payload[offset++];
							fac.channel_enable = payload[offset++];

							/* comment */
							if (Factory_SaveOne(ch, &fac) != 0)
							{
							UART2_SendAck(func, 0x03); // comment
									break;
							}

							UART2_SendAck(func, 0x00); // comment
					}
					break;
				case 0x10: // comment
						{
								if (dataLen != 1)
								{
										UART2_SendAck(func, 0x01);
										break;
								}

								uint8_t ch = payload[0];
								if (ch >= FACTORY_SENSOR_COUNT)
								{
										UART2_SendAck(func, 0x02);
										break;
								}

								GasSensor_Factory_t fac;
								if (Factory_LoadOne(ch, &fac) != 0)
								{
										UART2_SendAck(func, 0x03);
										break;
								}

                                /* comment */
								UART2_SendAck(func, 0x00);

                                /* comment */
                                PrintfToUart(M0P_UART2, "====== 传感器参数 CH%d ======\r\n", ch + 1);

                                PrintfToUart(M0P_UART2, "气体名称: %s\r\n", fac.gas_name);

                                /* comment */
                                PrintfToUart(M0P_UART2, "单位: %u (", fac.unit);
								switch (fac.unit)
								{
										case 0: PrintfToUart(M0P_UART2, "%%LEL"); break;
										case 1: PrintfToUart(M0P_UART2, "ppm"); break;
										case 2: PrintfToUart(M0P_UART2, "%%VOL"); break;
										case 3: PrintfToUart(M0P_UART2, "umol/mol"); break;
										case 4: PrintfToUart(M0P_UART2, "mg/m3"); break;
                                        default: PrintfToUart(M0P_UART2, "未知"); break;
								}
								PrintfToUart(M0P_UART2, ")\r\n");
                                PrintfToUart(M0P_UART2, "本机ID: %u\r\n", (unsigned int)LoRa_GetNodeId());

                                PrintfToUart(M0P_UART2, "量程: %.3f\r\n", fac.range);
                                PrintfToUart(M0P_UART2, "小数位数: %u\r\n", fac.decimal_places);

                                /* comment */
                                PrintfToUart(M0P_UART2, "工作模式: %u (", fac.flag_updown);
								if (fac.flag_updown == 0)
                                        PrintfToUart(M0P_UART2, "下降");
                                else if (fac.flag_updown == 1)
                                        PrintfToUart(M0P_UART2, "上升");
                                else if (fac.flag_updown == 2)
                                        PrintfToUart(M0P_UART2, "O2");
                                else
                                        PrintfToUart(M0P_UART2, "未知");
                                PrintfToUart(M0P_UART2, ")\r\n");
                                PrintfToUart(M0P_UART2, "高报: %.3f\r\n", fac.high_alarm);
                                PrintfToUart(M0P_UART2, "低报: %.3f\r\n", fac.low_alarm);
								PrintfToUart(M0P_UART2, "TWA: %.3f\r\n", fac.twa);
								PrintfToUart(M0P_UART2, "STEL: %.3f\r\n", fac.stel);

                                /* Enable flags */
                                PrintfToUart(M0P_UART2, "工作使能: %u (%s)\r\n",
														 fac.work_enable,
                                                         fac.work_enable ? "开" : "关");

                                PrintfToUart(M0P_UART2, "报警使能: %u (%s)\r\n",
														 fac.alarm_enable,
                                                         fac.alarm_enable ? "开" : "关");

                                PrintfToUart(M0P_UART2, "通道使能: %u (%s)\r\n",
														 fac.channel_enable,
                                                         fac.channel_enable ? "开" : "关");

								PrintfToUart(M0P_UART2, "============================\r\n\r\n");
						}
						break;
         
           

                case 0x11: // comment
			{
                    /* Support new len=4 and old len=3 alarm frames. */

					if (dataLen == 4u)
					{
							uint8_t id_l = payload[0];
							uint8_t id_h = payload[1];
							uint16_t node_id = (uint16_t)id_l | ((uint16_t)id_h << 8);
							uint8_t alarm_type = payload[2];
							uint8_t alarm_cnt = payload[3];
							uint8_t crc_calc = (uint8_t)(func ^ dataLen ^ id_l ^ id_h ^ alarm_type ^ alarm_cnt);
#if LORA_RX_ALARM_FRAME_DEBUG
                            PrintfToUart(M0P_UART2,
                                         "[LORA RX] alarm frame len=%u raw_id_l=%02X raw_id_h=%02X id=%u type=%u cnt=%u crc=%02X calc=%02X\r\n",
                                         (unsigned)dataLen,
                                         (unsigned)id_l,
                                         (unsigned)id_h,
                                         (unsigned)node_id,
                                         (unsigned)alarm_type,
                                         (unsigned)alarm_cnt,
                                         (unsigned)crc_rx,
                                         (unsigned)crc_calc);
#endif

							if (node_id < LORA_NODE_ID_MIN || node_id > LORA_NODE_ID_MAX)
							{
#if LORA_RX_DEBUG
                                PrintfToUart(M0P_UART2, "[LORA RX] invalid node_id=%u drop\r\n", (unsigned)node_id);
#endif
									break;
							}

							g_alarm_cache.id    = node_id;
							g_alarm_cache.alarm = alarm_type;
							g_alarm_cache.cnt   = alarm_cnt;
							g_alarm_cache.crc   = crc_calc;
					}
					else if (dataLen == 3u)
					{
							uint8_t node_id = payload[0];
							uint8_t alarm_type = payload[1];
							uint8_t alarm_cnt = payload[2];
							uint8_t crc_calc = (uint8_t)(func ^ dataLen ^ node_id ^ alarm_type ^ alarm_cnt);
#if LORA_RX_DEBUG
                            PrintfToUart(M0P_UART2,
                                         "[LORA RX] alarm old frame len=3 id=%u type=%u cnt=%u crc=%02X calc=%02X\r\n",
                                         (unsigned)node_id,
                                         (unsigned)alarm_type,
                                         (unsigned)alarm_cnt,
                                         (unsigned)crc_rx,
                                         (unsigned)crc_calc);
#endif

							if (node_id < LORA_NODE_ID_MIN || node_id > 255u)
							{
#if LORA_RX_DEBUG
                                PrintfToUart(M0P_UART2, "[LORA RX] invalid old node_id=%u drop\r\n", (unsigned)node_id);
#endif
									break;
							}

							g_alarm_cache.id    = node_id;
							g_alarm_cache.alarm = alarm_type;
							g_alarm_cache.cnt   = alarm_cnt;
							g_alarm_cache.crc   = crc_calc;
					}
					else
					{
							break;
					}

                    g_alarm_ready = 1; // comment
                    Lora_SetRxAlarmPopupPending(g_alarm_cache.id, g_alarm_cache.alarm, g_alarm_cache.cnt);
			}
			break;
    

						
															
        default:
            UART2_SendAck(func, 0xEE);
            break;
    }
}

// ===============================
// comment
// ===============================
static void App_Uart2_SetBaud(uint32_t baud)
{
    stc_gpio_cfg_t stcGpioCfg;
    stc_uart_cfg_t stcCfg;

    DDL_ZERO_STRUCT(stcGpioCfg);
    DDL_ZERO_STRUCT(stcCfg);

    Uart_DisableIrq(M0P_UART2, UartRxIrq);
    Uart_DisableIrq(M0P_UART2, UartTxIrq);
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    /* UART2 TX PC03 AF5 */
    stcGpioCfg.enDir = GpioDirOut;
    stcGpioCfg.bOutputVal = TRUE;
    Gpio_Init(GpioPortC, GpioPin3, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortC, GpioPin3, GpioAf5);

    /* UART2 RX PC02 AF4 */
    stcGpioCfg.enDir = GpioDirIn;
    Gpio_Init(GpioPortC, GpioPin2, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortC, GpioPin2, GpioAf4);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralUart2, TRUE);

    stcCfg.enRunMode = UartMskMode1;
    stcCfg.enStopBit = UartMsk1bit;
    stcCfg.stcBaud.u32Baud   = baud;
    stcCfg.stcBaud.enClkDiv  = UartMsk8Or16Div;
    stcCfg.stcBaud.u32Pclk   = Sysctrl_GetPClkFreq();

    Uart_Init(M0P_UART2, &stcCfg);

    Uart_ClrStatus(M0P_UART2, UartRC);
    Uart_EnableIrq(M0P_UART2, UartRxIrq);

    EnableNvic(UART0_2_IRQn, IrqLevel2, TRUE);
}

void App_Uart2_Init(void)
{
    App_Uart2_SetBaud(LORA_UART_BAUD_RUN);
}

void App_Uart2_Deinit(void)
{
    stc_gpio_cfg_t stcGpioCfg;
    DDL_ZERO_STRUCT(stcGpioCfg);

    Uart_DisableIrq(M0P_UART2, UartRxIrq);
    Uart_DisableIrq(M0P_UART2, UartTxIrq);
    Uart_ClrStatus(M0P_UART2, UartRC);
    Uart_ClrStatus(M0P_UART2, UartTC);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralUart2, FALSE);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    /* Power-off pin states for LoRa module. */
    stcGpioCfg.enDir = GpioDirOut;
    stcGpioCfg.enPu  = GpioPuDisable;
    stcGpioCfg.enPd  = GpioPdDisable;
    stcGpioCfg.enOD  = GpioOdDisable;
    Gpio_Init(GpioPortC, GpioPin2, &stcGpioCfg);
    Gpio_ClrIO(GpioPortC, GpioPin2);   /* PC2: UART2 RX pin, drive low in power-off path. */

    Gpio_Init(GpioPortB, GpioPin10, &stcGpioCfg);
    Gpio_ClrIO(GpioPortB, GpioPin10);  /* MD0 = LOW, keep data mode. */

    stcGpioCfg.enDir = GpioDirIn;
    Gpio_Init(GpioPortC, GpioPin3, &stcGpioCfg);   /* PC3: UART2 TX pin as input in power-off path. */
}

//void Uart2_IRQHandler(void)
//{
//    if (Uart_GetStatus(M0P_UART2, UartRC))
//    {
//        uint8_t ch = Uart_ReceiveData(M0P_UART2);

//#if (UART2_MODE == UART2_MODE_DEBUG)

// comment
//        if (ch == '\r' || ch == '\n')
//        {
//            if (uart2_dbg_len > 0)
//            {
//                uart2_dbg_buf[uart2_dbg_len] = '\0';
//                UART_CommandDispatch(uart2_dbg_buf, uart2_dbg_len);
//                uart2_dbg_len = 0;
//            }
//        }
//        else
//        {
//            if (uart2_dbg_len < UART2_DEBUG_BUF_SIZE - 1)
//                uart2_dbg_len +=
//                    (uart2_dbg_buf[uart2_dbg_len] = (char)ch, 1);
//            else
//                uart2_dbg_len = 0;
//        }

//#elif (UART2_MODE == UART2_MODE_PROTOCOL)

// comment
//        Uart2_FrameReceiveByte(ch);

//#endif

//        Uart_ClrStatus(M0P_UART2, UartRC);
//    }
//}

void Uart2_IRQHandler(void)
{
    if (Uart_GetStatus(M0P_UART2, UartRC))
    {
        uint8_t ch = Uart_ReceiveData(M0P_UART2);

        /* AT command success marker. */
        if (g_lora_ok_state == 0)
        {
            if (ch == 'O')
                g_lora_ok_state = 1;
            else if (ch == 'E')
                g_lora_ok_state = 2;
        }
        else if (g_lora_ok_state == 1)
        {
            if (ch == 'K')
                g_lora_ok_flag = 1;

            g_lora_ok_state = 0;
        }
        else if (g_lora_ok_state == 2)
        {
            g_lora_ok_state = (ch == 'R') ? 3u : 0u;
        }
        else if (g_lora_ok_state == 3)
        {
            g_lora_ok_state = (ch == 'R') ? 4u : 0u;
        }
        else if (g_lora_ok_state == 4)
        {
            g_lora_ok_state = (ch == 'O') ? 5u : 0u;
        }
        else if (g_lora_ok_state == 5)
        {
            if (ch == 'R')
                g_lora_ok_flag = 1u;
            g_lora_ok_state = 0;
        }
        else
        {
            g_lora_ok_state = 0;
        }

#if (UART2_MODE == UART2_MODE_DEBUG)

        /* comment */
        if (ch == '\r' || ch == '\n')
        {
            if (uart2_dbg_len > 0)
            {
                uart2_dbg_buf[uart2_dbg_len] = '\0';
                UART_CommandDispatch(uart2_dbg_buf, uart2_dbg_len);
                uart2_dbg_len = 0;
            }
        }
        else
        {
            if (uart2_dbg_len < UART2_DEBUG_BUF_SIZE - 1)
                uart2_dbg_len +=
                    (uart2_dbg_buf[uart2_dbg_len] = (char)ch, 1);
            else
                uart2_dbg_len = 0;
        }

#elif (UART2_MODE == UART2_MODE_PROTOCOL)

        /* Do not feed AT OK/ERROR bytes into LoRa frame parser. */
        if (!g_lora_at_mode_active)
        {
            g_lora_last_activity_t10 = g_tick_10ms;
            Uart2_FrameReceiveByte(ch);
        }

#endif

        Uart_ClrStatus(M0P_UART2, UartRC);
    }
}

void Uart2_FrameReceiveByte(uint8_t ch)
{
    switch (uart2_state)
    {
    case 0:
        if (ch == 0xAA)
        {
            uart2_frame[0] = ch;
            uart2_len = 1;
            uart2_state = 1;
        }
        break;

    case 1:
        if (ch == 0x55)
        {
            uart2_frame[1] = ch;
            uart2_len = 2;
            uart2_state = 2;
        }
        else
        {
            uart2_state = 0;
        }
        break;

    case 2:
        if (uart2_len < UART2_FRAME_MAX)
        {
            uart2_frame[uart2_len++] = ch;

            if (uart2_len >= 2 &&
                uart2_frame[uart2_len - 2] == 0x0D &&
                uart2_frame[uart2_len - 1] == 0x0A)
            {
                if (uart2_len <= UART2_FRAME_MAX)
                {
                    if (uart2_rxq_count < UART2_RXQ_DEPTH)
                    {
                        uint8_t tail = uart2_rxq_tail;
                        memcpy(uart2_rxq_buf[tail], uart2_frame, uart2_len);
                        uart2_rxq_len[tail] = uart2_len;
                        uart2_rxq_tail = (uint8_t)((tail + 1u) % UART2_RXQ_DEPTH);
                        uart2_rxq_count++;
                    }
                    else
                    {
                        PrintfToUart(M0P_UART2, "[LORA][RXQ] full drop\r\n");
                    }
                }
                uart2_len = 0;
                uart2_state = 0;
            }
        }
        else
        {
            uart2_len = 0;
            uart2_state = 0;
        }
        break;
    }
}
bool Alarm_Handle(uint16_t node_id,
                  uint8_t alarm_type,
                  uint8_t alarm_cnt,
                  AlarmMsg_t *msg)
{
    if (msg == NULL)
        return false;

    /* comment */
    msg->id    = node_id;
    msg->alarm = alarm_type;
    msg->cnt   = alarm_cnt;

    /* comment */
    msg->crc   = (uint8_t)(((uint8_t)node_id) ^ ((uint8_t)(node_id >> 8)) ^ alarm_type ^ alarm_cnt);

    return true;
}

void UART2_SendAck(uint8_t funcCode, uint8_t status)
{
    uint8_t tx[7];

    tx[0] = 0x55;
    tx[1] = 0xAA;
    tx[2] = funcCode;
    tx[3] = status;
    tx[4] = funcCode ^ status;
    tx[5] = 0x0D;
    tx[6] = 0x0A;

    for (uint8_t i = 0; i < sizeof(tx); i++)
        Uart_SendDataPoll(M0P_UART2, tx[i]);
}


// ===============================
// comment
// ===============================
void Lora_MD0_Init(void)
{
    stc_gpio_cfg_t cfg;
    DDL_ZERO_STRUCT(cfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir = GpioDirOut;
    cfg.bOutputVal = FALSE; // comment
    Gpio_Init(LORA_MD0_PORT, LORA_MD0_PIN, &cfg);
}

void Lora_MD0_Set(uint8_t level)
{
    if (level)
    {
        Gpio_SetIO(LORA_MD0_PORT, LORA_MD0_PIN);
//        LORA_LOG("MD0 set -> CONFIG (1)");
    }
    else
    {
        Gpio_ClrIO(LORA_MD0_PORT, LORA_MD0_PIN);
//        LORA_LOG("MD0 set -> COMM (0)");
    }
}

// ===============================
// comment
// ===============================
static void Lora_DisableUart2Rx(void)
{
    Uart_DisableIrq(M0P_UART2, UartRxIrq);
    Uart_ClrStatus(M0P_UART2, UartRC);
    rxWrite = rxRead = 0; // comment
}

static void Lora_EnableUart2Rx(void)
{
    Uart_ClrStatus(M0P_UART2, UartRC);
    Uart_EnableIrq(M0P_UART2, UartRxIrq);
}

static void Lora_AT_ClearRxState(void)
{
    g_lora_ok_flag = 0u;
    g_lora_ok_state = 0u;
    rxWrite = rxRead = 0u;
    uart2_len = 0u;
    uart2_state = 0u;
    Uart_ClrStatus(M0P_UART2, UartRC);
}

// ===============================
// comment
// ===============================
static void Lora_AT_SendString(const char *s)
{
    while (*s)
    {
        Uart_SendDataPoll(M0P_UART2, (uint8_t)*s++);
    }
}

/* 健康检测专用清状态：只清 AT OK 标志，不清 AA55 半包状态 */
static void Lora_AT_ClearOkState(void)
{
    g_lora_ok_flag = 0u;
    g_lora_ok_state = 0u;
    Uart_ClrStatus(M0P_UART2, UartRC);
}
// ===============================
// comment
// ===============================
void Lora_LowPowerTx_Init(void)
{
    s_lora_adc_guard_100ms = 0u;
    s_lora_adc_recent_100ms = 0u;
    s_lora_alarm_tx_active = 0u;
    s_lora_alarm_tx_tail_valid = 0u;
    s_lora_alarm_tx_end_t10 = 0u;
    s_lora_alarm_o2_guard_samples = 0u;
    g_ltx.busy = 0;
    g_ltx.st   = LTX_IDLE;
    g_ltx.tick = 0;
    g_ltx.len  = 0;
    g_ltx.idx  = 0;
    g_ltx.alarm_frame = 0u;

    memset(&g_lora_health, 0, sizeof(g_lora_health));
    LoRa_LoadNodeIdConfig();
}

// ===============================
// comment
// comment
// ===============================
static uint8_t Lora_Send_Request(const uint8_t *data, uint16_t len)
{
    uint8_t is_alarm_frame;

    if (g_ltx.busy || len == 0 || len > sizeof(g_ltx.buf))
        return 0;

    for (uint16_t i = 0; i < len; i++)
        g_ltx.buf[i] = data[i];

    is_alarm_frame = (len >= 8u && data[0] == 0xAAu && data[1] == 0x55u &&
                      data[2] == 0x11u && data[3] == 4u) ? 1u : 0u;

    g_ltx.len  = len;
    g_ltx.idx  = 0;
    g_ltx.alarm_frame = is_alarm_frame;
    if (is_alarm_frame)
        LoraAdcGuard_AlarmTxBegin();
    g_ltx.busy = 1;
    g_ltx.st   = LTX_CFG_ENTER_1;
    s_ltx_cwmode1_retry = 0u;
    s_ltx_cwmode1_ok_wait = 0u;

    return 1;
}
uint8_t LoRa_SelfTest(void)
{
    uint8_t ok;

    Lora_MD0_Set(1);
    Wdt_Feed();

    ok = Lora_AT_Probe(LORA_UART_BAUD_RUN);

    App_Uart2_SetBaud(LORA_UART_BAUD_RUN);
    Lora_MD0_Set(0);
    delay1ms(50);
    Lora_EnableUart2Rx();
    g_lora_at_mode_active = 0u;

    return ok ? 1u : 0u;
}
static uint8_t Lora_AT_WaitOk(uint16_t timeout_ms)
{
    while (timeout_ms--)
    {
        if (g_lora_ok_flag)
            return 1u;

        delay1ms(1);
        if ((timeout_ms % 50u) == 0u)
            Wdt_Feed();
    }

    return 0u;
}

static uint8_t Lora_AT_Probe(uint32_t baud)
{
    g_lora_at_mode_active = 1u;
    App_Uart2_SetBaud(baud);
    delay1ms(LORA_HEALTH_MD0_SETTLE_MS);
    Lora_AT_ClearRxState();
    Lora_AT_SendString("AT\r\n");
    return Lora_AT_WaitOk(LORA_HEALTH_AT_RSP_TIMEOUT_MS);
}
static uint8_t Lora_AT_SendWaitOk(const char *cmd, uint16_t timeout_ms, uint8_t ok_bit)
{
    uint8_t ok;

    g_lora_at_mode_active = 1u;

    Lora_AT_ClearRxState();
    Lora_AT_SendString(cmd);
    ok = Lora_AT_WaitOk(timeout_ms);
    if (ok)
        g_lora_at_cfg_ok_mask |= ok_bit;

#if LORA_AT_CONFIG_DEBUG
    PrintfToUart(LORA_AT_CFG_UART, "[LORA_AT] bit=0x%02X ok=%u mask=0x%02X\r\n",
                 (unsigned)ok_bit, (unsigned)ok, (unsigned)g_lora_at_cfg_ok_mask);
#endif

    return ok;
}

static void Lora_AT_DelayMsFeed(uint16_t ms)
{
    while (ms-- > 0u)
    {
        delay1ms(1u);
        if ((ms % 50u) == 0u)
            Wdt_Feed();
    }
}

static uint8_t Lora_AT_SendWaitOkWithTag(const char *cmd, const char *tag, uint16_t timeout_ms, uint8_t ok_bit)
{
    uint8_t ok = Lora_AT_SendWaitOk(cmd, timeout_ms, ok_bit);
    if (!ok)
    {
#if LORA_AT_TIMEOUT_LOG_ENABLE
        PrintfToUart(M0P_UART2, "[LORA][AT] timeout: %s\r\n", tag);
#endif
    }
    return ok;
}

void Lora_AT_AutoConfig(void)
{
    /* 1. Enter config mode */
    g_lora_at_cfg_ok_mask = 0u;
    g_lora_at_mode_active = 1u;
    App_Uart2_SetBaud(LORA_UART_BAUD_RUN);
    Lora_MD0_Set(1);          // MD0 = 1
    Lora_AT_DelayMsFeed(LORA_AT_CMD_OK_STABLE_DELAY_MS);
    Wdt_Feed();

    /* 2. Send startup AT config: wait OK with timeout, then short stable delay. */
    (void)Lora_AT_SendWaitOkWithTag("AT+UART=7,0\r\n", "AT+UART=7,0", LORA_AT_CMD_TIMEOUT_MS, 0x01u);
    App_Uart2_SetBaud(LORA_UART_BAUD_RUN);
    Lora_AT_DelayMsFeed(LORA_AT_CMD_OK_STABLE_DELAY_MS);

    (void)Lora_AT_SendWaitOkWithTag(LORA_COMM_CWMODE_CMD, "AT+CWMODE=2", LORA_AT_CMD_TIMEOUT_MS, 0x02u);
    Lora_AT_DelayMsFeed(LORA_AT_CMD_OK_STABLE_DELAY_MS);

    (void)Lora_AT_SendWaitOkWithTag("AT+WLTIME=1\r\n", "AT+WLTIME=1", LORA_AT_CMD_TIMEOUT_MS, 0x04u);
    Lora_AT_DelayMsFeed(LORA_AT_CMD_OK_STABLE_DELAY_MS);

    (void)Lora_AT_SendWaitOkWithTag("AT+TMODE=0\r\n", "AT+TMODE=0", LORA_AT_CMD_TIMEOUT_MS, 0x08u);
    Lora_AT_DelayMsFeed(LORA_AT_CMD_OK_STABLE_DELAY_MS);

    (void)Lora_AT_SendWaitOkWithTag("AT+FLASH=1\r\n", "AT+FLASH=1", LORA_AT_CMD_TIMEOUT_MS, 0x10u);
    Lora_AT_DelayMsFeed(LORA_AT_CMD_OK_STABLE_DELAY_MS);

    (void)Lora_AT_SendWaitOkWithTag("AT+RESET\r\n", "AT+RESET", LORA_AT_CMD_TIMEOUT_MS, 0x20u);
    /* RESET requires module reboot settle time. */
    Lora_AT_DelayMsFeed(LORA_AT_RESET_WAIT_MS);

    if ((g_lora_at_cfg_ok_mask & 0x01u) != 0u)
    {
        App_Uart2_SetBaud(LORA_UART_BAUD_RUN);
    }

    /* 3. Exit config mode and keep runtime baud. */
    App_Uart2_SetBaud(LORA_UART_BAUD_RUN);
    Lora_MD0_Set(0);
    delay1ms(200);
    Lora_EnableUart2Rx();
    g_lora_at_mode_active = 0u;
}

static uint8_t Lora_IsSelectedRuntime(void)
{
    return g_lora_selected_runtime;
}

uint8_t Lora_GetSelectedRuntime(void)
{
    return g_lora_selected_runtime ? 1u : 0u;
}

void Lora_SetSelectedRuntime(uint8_t enable)
{
    g_lora_selected_runtime = enable ? 1u : 0u;
}

uint16_t LoRa_GetNodeId(void)
{
    return g_lora_node_id;
}

uint8_t LoRa_SetNodeId(uint16_t id)
{
    OptionalSet_t opt;

    if (id < LORA_NODE_ID_MIN || id > LORA_NODE_ID_MAX)
        return 0u;

    if (Flash_Read_OptionalSet(&opt) != 0)
    {
        memset(&opt, 0, sizeof(opt));
        opt.lora_enable = g_lora_selected_runtime ? 1u : 0u;
        opt.twa_enable  = READ_BIT(g_sysFlag, SYS_TWA) ? 1u : 0u;
    }

    opt.lora_enable = opt.lora_enable ? 1u : 0u;
    opt.twa_enable  = opt.twa_enable  ? 1u : 0u;
    opt.reserved[0] = (uint8_t)(id & 0xFFu);
    opt.reserved[1] = (uint8_t)((id >> 8) & 0xFFu);
    Flash_Save_OptionalSet(&opt);

    g_lora_node_id = id;
    g_lora_selected_runtime = opt.lora_enable ? 1u : 0u;
    return 1u;
}

void LoRa_LoadNodeIdConfig(void)
{
    OptionalSet_t opt;
    uint16_t id = NODE_ID;

    if (Flash_Read_OptionalSet(&opt) == 0)
    {
        uint16_t rid = (uint16_t)opt.reserved[0] | ((uint16_t)opt.reserved[1] << 8);
        g_lora_selected_runtime = opt.lora_enable ? 1u : 0u;
        /* OptionalSet.reserved[0..1] stores LoRa node_id in little-endian. */
        if (rid >= LORA_NODE_ID_MIN && rid <= LORA_NODE_ID_MAX)
            id = rid;
    }

    g_lora_node_id = id;
}

static uint8_t Lora_HostActivity_IsActive(void)
{
    uint32_t now = BSP_GetTick10ms();
    /* 1秒内有UART2字节活动则认为上位机/远程报警活跃 */
    return ((now - g_lora_last_activity_t10) < 100u) ? 1u : 0u;
}

static uint8_t Lora_Health_CanStart(void)
{
    if (!Lora_IsSelectedRuntime())
        return 0u;

    if (AlarmManager_GetWarnState() == 2u)
        return 0u;

    if (g_ltx.busy)
        return 0u;

    if (Lora_HostActivity_IsActive())
        return 0u;

    return 1u;
}

static void Lora_Health_Abort(void)
{
    Lora_MD0_Set(0);
    Lora_EnableUart2Rx();
    g_lora_at_mode_active = 0u;
    g_lora_ok_flag = 0u;
    g_lora_ok_state = 0u;
    s_hsm_state = LORA_HEALTH_SM_IDLE;
    g_lora_health.state = LORA_HEALTH_IDLE;
}

static void Lora_Health_ResetDisabled(void)
{
    /* 如果状态机正在运行，立即中止 */
    if (s_hsm_state != LORA_HEALTH_SM_IDLE)
    {
        Lora_Health_Abort();
    }

    g_lora_health.enabled = 0;
    g_lora_health.fault = 0;
    g_lora_health.state = LORA_HEALTH_IDLE;
    g_lora_health.period_sec = 0;
    g_lora_health.wait_sec = 0;
    g_lora_health.fail_count = 0;

    /* 健康检测被禁用时一并清除睡眠序列 */
    if (s_ph_sleep_step >= 2u)
        Lora_MD0_Set(0);
    s_ph_sleep_step = 0u;
    s_ph_sleep_delay = 0u;
}

static void Lora_Health_FinishProbe(uint8_t ok)
{
    g_lora_ok_flag = 0;
    g_lora_ok_state = 0;
    if (ok)
    {
        g_lora_health.fail_count = 0u;
        g_lora_health.fault = 0u;
    }
    else
    {
        if (g_lora_health.fail_count < LORA_HEALTH_FAIL_LIMIT)
            g_lora_health.fail_count++;

        if (g_lora_health.fail_count >= LORA_HEALTH_FAIL_LIMIT)
            g_lora_health.fault = 1u;
    }
    g_lora_health.state = LORA_HEALTH_IDLE;
    g_lora_health.period_sec = 0;
    g_lora_health.wait_sec = 0;
    s_hsm_state = LORA_HEALTH_SM_RESTORE;

#if LORA_HEALTH_DEBUG
    PrintfToUart(M0P_UART2, "[LH] %s fault=%u fail=%u\r\n",
                 ok ? "ok" : "fail",
                 (unsigned)g_lora_health.fault,
                 (unsigned)g_lora_health.fail_count);
#endif

    /* 运行时健康检测本身已发送 CWMODE=2，这里不再重复排队睡眠序列。 */
    s_ph_sleep_delay = 0u;
    s_ph_sleep_step = 0u;
}

static void Lora_Health_StartProbe(void)
{
    if (!Lora_Health_CanStart())
        return;

#if LORA_HEALTH_DEBUG
    PrintfToUart(M0P_UART2, "[LH] start\r\n");
#endif

    /* 清 AT OK 标志，不清 AA55 半包状态 */
    Lora_AT_ClearOkState();

    g_lora_at_mode_active = 1u;
    Lora_EnableUart2Rx();
    Lora_MD0_Set(1);

    /* 启动非阻塞状态机，不进 delay，不 while，不调 Lora_AT_Probe */
    s_hsm_state = LORA_HEALTH_SM_ENTER_CFG;
    s_hsm_tick_t10 = BSP_GetTick10ms();
}

static void Lora_Health_Run100ms(void)
{
    uint32_t now_t10 = BSP_GetTick10ms();

    /* 状态机运行中被上位机活动或 LoRa 发送打断 → 安全中止不计失败 */
    if (s_hsm_state != LORA_HEALTH_SM_IDLE)
    {
        if ((AlarmManager_GetWarnState() == 2u) || g_ltx.busy || Lora_HostActivity_IsActive())
        {
            Lora_Health_Abort();
            return;
        }
    }

    switch (s_hsm_state)
    {
    case LORA_HEALTH_SM_ENTER_CFG:
        /* MD0=1 已设，进入等待稳定 */
        s_hsm_state = LORA_HEALTH_SM_WAIT_MD0;
        s_hsm_tick_t10 = now_t10;
        break;

    case LORA_HEALTH_SM_WAIT_MD0:
        if ((now_t10 - s_hsm_tick_t10) >= (LORA_HEALTH_MD0_SETTLE_MS / 10u))
        {
            /* 稳定时间到，发 AT+CWMODE=2；收到 OK 即认为在线，同时保持省电模式。 */
            Lora_AT_ClearOkState();
            Lora_AT_SendString(LORA_COMM_CWMODE_CMD);
            s_hsm_state = LORA_HEALTH_SM_WAIT_OK;
            s_hsm_tick_t10 = now_t10;
        }
        break;

    case LORA_HEALTH_SM_WAIT_OK:
        if (g_lora_ok_flag)
        {
            /* 收到 OK → 本次成功 */
            Lora_Health_FinishProbe(1u);
        }
        else if ((now_t10 - s_hsm_tick_t10) >= (LORA_HEALTH_AT_RSP_TIMEOUT_MS / 10u))
        {
            /* 超时 → 本次失败 */
            Lora_Health_FinishProbe(0u);
        }
        break;

    case LORA_HEALTH_SM_RESTORE:
        /* 恢复 MD0/RX/at_mode_active（不进 delay） */
        Lora_MD0_Set(0);
        Lora_EnableUart2Rx();
        g_lora_at_mode_active = 0u;
        s_hsm_state = LORA_HEALTH_SM_DONE;
        break;

    case LORA_HEALTH_SM_DONE:
        s_hsm_state = LORA_HEALTH_SM_IDLE;
        break;

    default:
        break;
    }
}

static void Lora_Health_Task_1s(void)
{
#if (LORA_HEALTH_CHECK_EN == 0u)
    Lora_Health_ResetDisabled();
    return;
#endif

    if (!Lora_IsSelectedRuntime())
    {
        Lora_Health_ResetDisabled();
        return;
    }

    g_lora_health.enabled = 1u;

    /* 状态机运行中不干扰 */
    if (s_hsm_state != LORA_HEALTH_SM_IDLE)
        return;

    if (g_lora_health.period_sec < 0xFFu)
        g_lora_health.period_sec++;

    if (g_lora_health.period_sec >= LORA_HEALTH_PERIOD_SEC)
    {
        Lora_Health_StartProbe();
    }
}

uint8_t Lora_IsHealthFault(void)
{
    return g_lora_health.fault;
}

void Lora_Task_100ms(void)
{
    uint32_t now = BSP_GetTick10ms();
    static uint8_t s_health_tick_div_100ms = 0u;
    uint8_t parse_budget = 2u;

    /* Parse protocol frame in task context to avoid Flash erase/write inside UART ISR. */
    while (parse_budget > 0u)
    {
        uint16_t frame_len;
        uint8_t frame_local[UART2_FRAME_MAX];
        uint8_t head;

        __disable_irq();
        if (uart2_rxq_count == 0u)
        {
            __enable_irq();
            break;
        }
        head = uart2_rxq_head;
        frame_len = uart2_rxq_len[head];
        if (frame_len > UART2_FRAME_MAX)
            frame_len = UART2_FRAME_MAX;
        memcpy(frame_local, uart2_rxq_buf[head], frame_len);
        uart2_rxq_head = (uint8_t)((head + 1u) % UART2_RXQ_DEPTH);
        uart2_rxq_count--;
        __enable_irq();

        if (frame_len >= 7u && frame_len <= UART2_FRAME_MAX)
        {
            Frame_Parse(frame_local, frame_len);
        }
        parse_budget--;
    }

    /* 寿命写入延迟合并提交：避免 CH1~CH5 连续写入触发同扇区多次擦写 */
    Lora_LifeCache_CommitIfNeeded(now, 0u);

    /* 1. 先进商非阻塞健康状态机 */
    Lora_Health_Run100ms();

    /* 2. 每 1s 处理是否需要启动健康检测 */
    if (++s_health_tick_div_100ms >= 10u)
    {
        s_health_tick_div_100ms = 0u;
        Lora_Health_Task_1s();
    }

    /* 3. 健康检测后延迟睡眠: 等待 3s, 发 AT+CWMODE=2 进入省电模式 */
    if (s_ph_sleep_delay > 0u)
    {
        s_ph_sleep_delay--;
        if (s_ph_sleep_delay == 0u)
            s_ph_sleep_step = 1u;
    }
    if (s_ph_sleep_step != 0u)
    {
        if (g_ltx.busy)
        {
            /* 发送过程中断睡眠序列，立即终止 */
            if (s_ph_sleep_step >= 2u)
                Lora_MD0_Set(0);
            s_ph_sleep_step = 0u;
            s_ph_sleep_delay = 0u;
        }
        else
        {
            switch (s_ph_sleep_step)
            {
            case 1u:
                Lora_MD0_Set(1);
                s_ph_sleep_tick = now;
                s_ph_sleep_step = 2u;
                break;
            case 2u:
                if (now - s_ph_sleep_tick >= T10_CFG_ENTER)
                {
                    Lora_AT_SendString(LORA_COMM_CWMODE_CMD);
                    s_ph_sleep_tick = now;
                    s_ph_sleep_step = 3u;
                }
                break;
            case 3u:
                if (now - s_ph_sleep_tick >= T10_AT_EXEC)
                {
                    Lora_MD0_Set(0);
                    s_ph_sleep_step = 0u;
                }
                break;
            }
        }
    }

    if (!g_ltx.busy)
        return;

    switch (g_ltx.st)
    {
    case LTX_CFG_ENTER_1:
        g_lora_at_mode_active = 1u;
        Lora_EnableUart2Rx();
        Lora_MD0_Set(1);
        g_ltx.tick = now;
        g_ltx.st = LTX_CFG_WAIT_1;
        break;

    case LTX_CFG_WAIT_1:
        if (now - g_ltx.tick >= LORA_TX_CFG_ENTER_WAIT_T10)
            g_ltx.st = LTX_SEND_AT_MODE1;
        break;

    case LTX_SEND_AT_MODE1:
        s_ltx_cwmode1_ok_wait = 0u;
        Lora_AT_ClearOkState();
        Lora_AT_SendString("AT+CWMODE=1\r\n");
        g_ltx.tick = now;
        g_ltx.st = LTX_AT_WAIT_1;
        break;

    case LTX_AT_WAIT_1:
        if (s_ltx_cwmode1_ok_wait)
        {
            if (now - g_ltx.tick >= LORA_TX_MODE1_POST_OK_WAIT_T10)
            {
                s_ltx_cwmode1_ok_wait = 0u;
                Lora_MD0_Set(0);
                Lora_EnableUart2Rx();
                g_lora_at_mode_active = 0u;
                g_ltx.tick = now;
                g_ltx.st = LTX_WAIT_COMM_READY_1;
            }
        }
        else if (g_lora_ok_flag)
        {
            g_lora_ok_flag = 0u;
            g_lora_ok_state = 0u;
            s_ltx_cwmode1_retry = 0u;
            s_ltx_cwmode1_ok_wait = 1u;
            g_ltx.tick = now;
            g_ltx.st = LTX_AT_WAIT_1;
        }
        else if (now - g_ltx.tick >= T10_AT_EXEC)
        {
            if (++s_ltx_cwmode1_retry < LORA_CWMODE1_RETRY_MAX)
            {
                g_ltx.st = LTX_SEND_AT_MODE1;
            }
            else
            {
                s_ltx_cwmode1_retry = 0u;
                s_ltx_cwmode1_ok_wait = 0u;
                Lora_MD0_Set(0);
                Lora_EnableUart2Rx();
                g_lora_at_mode_active = 0u;
                if (g_ltx.alarm_frame)
                    LoraAdcGuard_AlarmTxEnd();
                g_ltx.alarm_frame = 0u;
                g_ltx.busy = 0u;
                g_ltx.st = LTX_IDLE;
            }
        }
        break;

    case LTX_WAIT_COMM_READY_1:
        if (now - g_ltx.tick >= LORA_NO_AUX_AFTER_MODE1_WAIT_T10)
            g_ltx.st = LTX_SEND_PAYLOAD;
        break;

    /* comment */
//    case LTX_SEND_PAYLOAD:
//        if (g_ltx.idx < g_ltx.len)
//        {
//              if (Uart_GetStatus(M0P_UART2, UartTxe))
//							{
//									M0P_UART2->SBUF_f.DATA = g_ltx.buf[g_ltx.idx++];
//							}

//        }
//        else
//        {
//            g_ltx.tick = now;
//            g_ltx.st = LTX_WAIT_RF_DONE;
//        }
//        break;
     case LTX_SEND_PAYLOAD:

    for (; g_ltx.idx < g_ltx.len; g_ltx.idx++)
    {
        Uart_SendDataPoll(M0P_UART2, g_ltx.buf[g_ltx.idx]); // comment
    }

    g_ltx.tick = now;
    g_ltx.st = LTX_WAIT_RF_DONE;
    break;

    case LTX_WAIT_RF_DONE:
        if (now - g_ltx.tick >= Lora_AirWait_T10(g_ltx.len))
        {
            g_ltx.st = LTX_DONE;
        }
        break;

    case LTX_DONE:
    default:
        if (g_ltx.alarm_frame)
            LoraAdcGuard_AlarmTxEnd();
        s_ltx_cwmode1_retry = 0u;
        s_ltx_cwmode1_ok_wait = 0u;
        g_ltx.alarm_frame = 0u;
        g_ltx.busy = 0;
        g_ltx.st = LTX_IDLE;
        break;
    }
}

// ===============================
// comment
// ===============================
uint8_t LoRa_Send_Alarm(uint16_t node_id, uint8_t alarm_type, uint8_t cnt)
{
    uint8_t buf[11];
    uint8_t id_l;
    uint8_t id_h;

    if (!Lora_IsSelectedRuntime())
    {
        return 0u;
    }

    if (node_id < LORA_NODE_ID_MIN)
    {
        node_id = LORA_NODE_ID_MIN;
    }
    else if (node_id > LORA_NODE_ID_MAX)
    {
        node_id = LORA_NODE_ID_MAX;
    }

    id_l = (uint8_t)(node_id & 0xFFu);
    id_h = (uint8_t)((node_id >> 8) & 0xFFu);

    buf[0] = 0xAA;
    buf[1] = 0x55;
    buf[2] = 0x11;  // 0x11
    buf[3] = 4;

    buf[4] = id_l;
    buf[5] = id_h;
    buf[6] = alarm_type;
    buf[7] = cnt;

    buf[8] = (uint8_t)(0x11 ^ 4 ^ id_l ^ id_h ^ alarm_type ^ cnt);
    buf[9] = 0x0D;
    buf[10] = 0x0A;
    return Lora_Send_Request(buf, 11); // comment
}

// ===============================
// comment
// ===============================
void Alarm_Trigger(uint8_t alarmType)
{
    alarmCnt++;
    (void)LoRa_Send_Alarm(LoRa_GetNodeId(), alarmType, alarmCnt);
}

// ===============================
// comment
// ===============================

bool Parse_Alarm_Frame(AlarmMsg_t *msg)
{
    if (msg == NULL)
        return false;

    if (!g_alarm_ready)
        return false;

    /* comment */
    *msg = g_alarm_cache;

    /* comment */
    g_alarm_ready = 0;

    return true;
}

uint8_t Lora_PopRxAlarmPopup(AlarmMsg_t *msg)
{
    if (msg == NULL)
        return 0u;

    __disable_irq();
    if (!g_lora_rx_popup_pending)
    {
        __enable_irq();
        return 0u;
    }

    msg->id = g_lora_rx_popup_id;
    msg->alarm = g_lora_rx_popup_type;
    msg->cnt = g_lora_rx_popup_cnt;
    msg->crc = 0u;
    g_lora_rx_popup_pending = 0u;
    __enable_irq();

#if LORA_RX_ALARM_POPUP_DEBUG
    PrintfToUart(M0P_UART2, "[LoRaRxAlarm] popup pop id=%u type=%u cnt=%u\r\n",
                 (unsigned)msg->id, (unsigned)msg->alarm, (unsigned)msg->cnt);
#endif
    return 1u;
}

