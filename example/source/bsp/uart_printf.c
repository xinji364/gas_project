#include "ddl.h"
#include "gpio.h"
#include "uart.h"
#include "sysctrl.h"
#include <stdio.h>
#include <uart_printf.h>
#include <stdarg.h>
#include <string.h>
#include "Flash_Manager.h"
#include "stdlib.h"
#include "lora.h"
#include "gui_pages.h"
#include "wdt.h"
#define UART_BUF_SIZE 128

#ifndef UART2_PRINTF_DEBUG_EN
#define UART2_PRINTF_DEBUG_EN 1
#endif


// 功能说明
volatile uint8_t frameReceiving = 0;
volatile uint16_t uart0_rx_len = 0;
uint8_t uart0_rx_buf[UART_BUF_SIZE]; // 功能说明
volatile uint8_t frameCompleteFlag = 0;

// 功能说明

// 功能说明
extern void GasSensor_UART_Handler(char *buf, uint8_t len);
volatile uint8_t g_test_hang = 0;

static M0P_UART_TypeDef *g_PrintUart = M0P_UART1;
#define PRINTF_BUFFER_SIZE 128
#define FACTORY_SET_RX_LEN   91
// = 91

void Uart0_SendStr( const char *str)
{
    while(*str)
    {
        Uart_SendDataPoll(M0P_UART0, *str++);
    }
}
void PrintfToUart(M0P_UART_TypeDef *uartx, const char *fmt, ...)
{
    const uint32_t uart_wait_timeout = 100000u;
    char buffer[PRINTF_BUFFER_SIZE];
    va_list args;

#if (UART2_PRINTF_DEBUG_EN == 0)
    if (uartx == M0P_UART2)
        return;
#endif
    va_start(args, fmt);
    vsnprintf(buffer, PRINTF_BUFFER_SIZE, fmt, args);
    va_end(args);

    // 功能说明
    for (char *p = buffer; *p != '\0'; ++p)
    {
        uint32_t timeout = uart_wait_timeout;
        while (!Uart_GetStatus(uartx, UartTxe))
        {
            if (--timeout == 0u)
                return;
        } // 功能说明
        uartx->SBUF_f.DATA = (uint8_t)(*p); // 功能说明
        timeout = uart_wait_timeout;
        while (!Uart_GetStatus(uartx, UartTC))
        {
            if (--timeout == 0u)
                return;
        } // 功能说明
        Uart_ClrStatus(uartx, UartTC);
    }
}
int fputc(int ch, FILE *f)
{
    uint32_t timeout = 100000;

    // 功能说明
    while (!Uart_GetStatus(g_PrintUart, UartTxe))
    {
        if (--timeout == 0)
            return -1; // 功能说明
    }

    g_PrintUart->SBUF_f.DATA = (uint8_t)ch;

    timeout = 100000;
    // 功能说明
    while (!Uart_GetStatus(g_PrintUart, UartTC))
    {
        if (--timeout == 0)
            return -1; // 功能说明
    }

    Uart_ClrStatus(g_PrintUart, UartTC); // 功能说明
    return ch;
}

void Set_PrintUart(M0P_UART_TypeDef *uart)
{
    g_PrintUart = uart;
}

// 功能说明
void App_Uart0_Init(void)
{    
	 stc_gpio_cfg_t stcGpioCfg;
    DDL_ZERO_STRUCT(stcGpioCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    stcGpioCfg.enDir = GpioDirOut;
    stcGpioCfg.bOutputVal = TRUE;
    Gpio_Init(GpioPortA, GpioPin9, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortA, GpioPin9, GpioAf1);
    
	Gpio_Init(GpioPortB, GpioPin0, &stcGpioCfg);
    Gpio_SetIO(GpioPortB, GpioPin0);
	
	stcGpioCfg.enDir = GpioDirIn;
    Gpio_Init(GpioPortA, GpioPin10, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortA, GpioPin10, GpioAf1);
    
	
	
	stc_uart_cfg_t stcUartCfg;
    DDL_ZERO_STRUCT(stcUartCfg);

	
    Sysctrl_SetPeripheralGate(SysctrlPeripheralUart0, TRUE);

	 stc_uart_cfg_t stcCfg;
	DDL_ZERO_STRUCT(stcCfg);



	stcCfg.enRunMode = UartMskMode1; // 功能说明
	stcCfg.enStopBit = UartMsk1bit; // 功能说明
	stcCfg.stcBaud.u32Baud = 115200; // 功能说明
	stcCfg.stcBaud.enClkDiv = UartMsk8Or16Div;
	stcCfg.stcBaud.u32Pclk = Sysctrl_GetPClkFreq();

	Uart_Init(M0P_UART0, &stcCfg);






  // 功能说明
    Uart_ClrStatus(M0P_UART0, UartRC); // 功能说明
// 功能说明
    Uart_EnableIrq(M0P_UART0, UartRxIrq); // 功能说明
// 功能说明
    EnableNvic(UART0_2_IRQn, IrqLevel2, TRUE); // 功能说明


}
/**
 * 功能说明
 * 功能说明
 */
// 功能说明

//void Uart0_IRQHandler(void)
//{
//    if (Uart_GetStatus(M0P_UART0, UartRC))
//    {
//        uint8_t ch = Uart_ReceiveData(M0P_UART0);

// 功能说明
//        if (ch == '\r' || ch == '\n')
//        {
//            if (uart0_rx_len > 0)
//            {
// 功能说明
//                
// 功能说明
//                UART_CommandDispatch(uart0_rx_buf, uart0_rx_len);

//                uart0_rx_len = 0;
//            }
//        }
//        else
//        {
//            if (uart0_rx_len < UART_BUF_SIZE - 1)
//            {
//                uart0_rx_buf[uart0_rx_len++] = ch;
//            }
//            else
//            {
// 功能说明
//                uart0_rx_len = 0;
//            }
//        }

//        Uart_ClrStatus(M0P_UART0, UartRC);
//    }
//}
void UART_CommandDispatch(char *buf, uint16_t len)
{
    if (strncmp(buf, "TEST", 4) == 0)
    {
        if (strcmp(buf, "TEST HANG") == 0)
        {
            /* Disabled: prevent intentional hang command in normal builds. */
            return;
        }

        if (strcmp(buf, "TEST PAGE") == 0)
        {
            PrintfToUart(M0P_UART2, "TEST: current page=%d\r\n", g_ucPageNum);
            return;
        }

        if (strcmp(buf, "TEST HELP") == 0 || strcmp(buf, "TEST") == 0)
        {
            PrintfToUart(M0P_UART2,
                "TEST cmds:\r\n"
                "  TEST PAGE   (print current page)\r\n");
            return;
        }
    }

    /* 功能说明 */
    if (strncmp(buf, "ALARM", 5) == 0)
    {
        Alarm_UartDebug(buf);
        return;
    }

    /* 功能说明 */
  if (strncmp(buf, "GAS", 3) == 0 ||
    strcmp(buf, "SHOW") == 0 ||
    strncmp(buf, "ZERO,", 5) == 0 ||
    strncmp(buf, "SPAN,", 5) == 0)
{
    GasSensor_UART_Handler(buf, len);
    return;
}


    /* 功能说明 */
    if (strncmp(buf, "SYS", 3) == 0)
    {
        SystemSetting_UartDebug(buf);
        return;
    }

    /* 功能说明 */
    PrintfToUart(M0P_UART2,
                 "Unknown cmd: %s\r\n"
                 "Try: ALARM HELP\r\n",
                 buf);
}


// 功能说明
//--------------------------------------------------
// 功能说明
//--------------------------------------------------
void Uart0_IRQHandler(void)
{
	  
    if(Uart_GetStatus(M0P_UART0, UartRC))
    {
        uint8_t ch = Uart_ReceiveData(M0P_UART0);

        // 功能说明
        if(frameReceiving == 0)
        {
            if(ch == 0xAA)
            {
                uart0_rx_buf[0] = ch;
                uart0_rx_len = 1;
                frameReceiving = 1;
            }
        }
        else
        {
            uart0_rx_buf[uart0_rx_len++] = ch;

            // 功能说明
            if(uart0_rx_len >= UART_BUF_SIZE)
            {
                uart0_rx_len = 0;
                frameReceiving = 0;
            }

            // 功能说明
            if(uart0_rx_len >= 2 &&
               uart0_rx_buf[uart0_rx_len - 2] == 0x0D &&
               uart0_rx_buf[uart0_rx_len - 1] == 0x0A)
            {
                Frame_Parse(uart0_rx_buf, uart0_rx_len);
                uart0_rx_len = 0;
                frameReceiving = 0;
            }
        }

        Uart_ClrStatus(M0P_UART0, UartRC); // 功能说明
    }
}




//--------------------------------------------------
// 功能说明
//--------------------------------------------------
void UART0_SendByte(uint8_t data)
{
    Uart_SendDataPoll(M0P_UART0, data);
// 功能说明
//    Uart_ClrStatus(M0P_UART0, UartTC);
}


//--------------------------------------------------
// 功能说明
//--------------------------------------------------
void UART0_SendBytes(uint8_t *buf, uint8_t len)
{
    for(uint8_t i = 0; i < len; i++)
        UART0_SendByte(buf[i]);
}

//--------------------------------------------------
// 功能说明
//--------------------------------------------------
void UART0_SendAck(uint8_t funcCode, uint8_t status)
{
    uint8_t tx[7];
    tx[0] = 0x55;
    tx[1] = 0xAA;
    tx[2] = funcCode;
    tx[3] = status;
    tx[4] = funcCode ^ status;
    tx[5] = 0x0D;
    tx[6] = 0x0A;
    UART0_SendBytes(tx, 7);
}


//--------------------------------------------------
// 功能说明
// 功能说明
// 功能说明
//--------------------------------------------------

//void Frame_Parse(uint8_t *buf, uint16_t len)
//{
//    if(len < 7) return;
//  
// 功能说明
//    if(buf[0] != 0xAA || buf[1] != 0x55) return;
//    if(buf[len - 2] != 0x0D || buf[len - 1] != 0x0A) return;

//    uint8_t func = buf[2];
//    uint8_t dataLen = buf[3];
//    uint8_t *payload = &buf[4];


//  PrintfToUart(M0P_UART0, "FUNC=0x%02X, LEN=%u\r\n", func, dataLen);

//    //------------------------------------------------
// 功能说明
//    //------------------------------------------------
//    switch(func)
//    {
//			
//			
//			
// 功能说明
//			{
//					GasName_t gas;
//					memset(&gas, 0, sizeof(gas));

//					if(dataLen == 0)
//					{
// 功能说明
//							break;
//					}

//					uint16_t copyLen = (dataLen < sizeof(gas.name)) ? dataLen : sizeof(gas.name);
//					memcpy(gas.name, payload, copyLen);

// 功能说明
//					Flash_Save_GasName(gas.name);


// 功能说明
//					UART0_SendAck(func, 0x00);

// 功能说明
////					PrintfToUart(M0P_UART0, "Gas name saved: %.*s\r\n", copyLen, gas.name);
//			}
//			break;


// 功能说明
//			{
// 功能说明
//					if(dataLen != 10)
//					{
// 功能说明
//							break;
//					}

//					ZeroSet_t zero;

// 功能说明
//					for(int i = 0; i < 5; i++)
//					{
//							uint8_t low  = payload[i*2];
//							uint8_t high = payload[i*2 + 1];

//							zero.zero[i] = (uint16_t)(low | (high << 8));
//					}

// 功能说明
//					Flash_Save_ZeroSet(&zero);
//         GasSensor_MigrateZeroHide_All();
// 功能说明
//					UART0_SendAck(func, 0x00);

//					
//			}
//			break;



// 功能说明
//				{
//						BrandName_t brand;
// 功能说明

// 功能说明
//						if(dataLen == 0)
//						{
// 功能说明
//								break;
//						}

// 功能说明
//						uint16_t copyLen = (dataLen < sizeof(brand.name)) ? dataLen : sizeof(brand.name);
//						memcpy(brand.name, payload, copyLen);

// 功能说明
//						Flash_Save_Brand(&brand);

// 功能说明
// 功能说明

//						
//				}
//				break;

//					break;


// 功能说明
//            if(dataLen == sizeof(Precision_t))
//            {
//                Flash_Save_Precision((Precision_t*)payload);
//                UART0_SendAck(func, 0x00);
//							GasSensor_MigratePrecision_All();
//            }
//            else UART0_SendAck(func, 0x01);
//            break;

// 功能说明
//            if(dataLen == sizeof(PowerTime_t))
//            {
//                Flash_Save_PowerTime((PowerTime_t*)payload);
//                UART0_SendAck(func, 0x00);
//            }
//            else UART0_SendAck(func, 0x01);
//            break;

// 功能说明
//				{
//						if (dataLen == 6U)   // [ch][yearL][yearH][month][day][life]
//						{
//								uint8_t ch = payload[0];

//								if (ch >= 5)
//								{
//										UART0_SendAck(func, 0x01);
//										break;
//								}

//								SensorLife_t life;

// 功能说明
//								life.start_year  = (uint16_t)payload[1]
//																 | ((uint16_t)payload[2] << 8);
//								life.start_month = payload[3];
//								life.start_day   = payload[4];
//								life.life_year   = payload[5];

// 功能说明
//								if (life.start_year < 2000U || life.start_year > 2099U ||
//										life.start_month < 1U  || life.start_month > 12U  ||
//										life.start_day < 1U    || life.start_day > 31U)
//								{
//										UART0_SendAck(func, 0x01);
//										break;
//								}

// 功能说明
//								SensorLife_CalcExpiry(&life);

// 功能说明
//								Flash_Save_SensorLife(ch, &life);

//								UART0_SendAck(func, 0x00);
//						}
//						else
//						{
//								UART0_SendAck(func, 0x01);
//						}
//				}
//				break;


// 功能说明
//					{
//							if(dataLen >= 1)
//							{
// 功能说明
// 功能说明

// 功能说明
//							}
//							else
//							{
// 功能说明
//							}
//					}
//					break;
//						 
//								case 0x08:
//					{
//							

//							if(dataLen != 1)
//							{
//									UART0_SendAck(func, 0x01);
//									break;
//							}

//							uint8_t param = payload[0];

//							if(param != 0xEE)
//							{
//									UART0_SendAck(func, 0x01);
//									break;
//							}

//							Flash_Print_All();

//							UART0_SendAck(func, 0x00);
//					}
//					break;
// 功能说明
//					{
//							if (dataLen != FACTORY_SET_RX_LEN)
//							{
// 功能说明
////								   PrintfToUart(M0P_UART0,
////            "Factory len err: %u (expect %u)\r\n",
////            dataLen, FACTORY_SET_RX_LEN);
//									break;
//							}

//							uint16_t offset = 0;
////							PrintfToUart(M0P_UART0, "RX len=%u\r\n", dataLen);

//							GasSensor_Factory_t fac;

//							memset(&fac, 0, sizeof(fac));

// 功能说明
//							uint8_t ch = payload[offset++];
//							if (ch >= FACTORY_SENSOR_COUNT)
//							{
// 功能说明
//									break;
//							}

// 功能说明
//							memcpy(fac.gas_name, &payload[offset], GAS_NAME_SIZE);
//							offset += GAS_NAME_SIZE;

// 功能说明
//							fac.unit = payload[offset++];

// 功能说明
//							memcpy(&fac.range, &payload[offset], sizeof(float));
//							offset += sizeof(float);

// 功能说明
//							fac.decimal_places = payload[offset++];

// 功能说明
//							fac.flag_updown = payload[offset++];

// 功能说明
//							memcpy(&fac.high_alarm, &payload[offset], sizeof(float));
//							offset += sizeof(float);

//							memcpy(&fac.low_alarm, &payload[offset], sizeof(float));
//							offset += sizeof(float);

//							memcpy(&fac.twa, &payload[offset], sizeof(float));
//							offset += sizeof(float);

//							memcpy(&fac.stel, &payload[offset], sizeof(float));
//							offset += sizeof(float);

// 功能说明
//							fac.work_enable    = payload[offset++];
//							fac.alarm_enable   = payload[offset++];
//							fac.channel_enable = payload[offset++];

// 功能说明
//							if (Factory_SaveOne(ch, &fac) != 0)
//							{
// 功能说明
//									break;
//							}

// 功能说明
//					}
//					break;
// 功能说明
//						{
//								if (dataLen != 1)
//								{
//										UART0_SendAck(func, 0x01);
//										break;
//								}

//								uint8_t ch = payload[0];
//								if (ch >= FACTORY_SENSOR_COUNT)
//								{
//										UART0_SendAck(func, 0x02);
//										break;
//								}

//								GasSensor_Factory_t fac;
//								if (Factory_LoadOne(ch, &fac) != 0)
//								{
//										UART0_SendAck(func, 0x03);
//										break;
//								}

// 功能说明
//								UART0_SendAck(func, 0x00);

// 功能说明
// 功能说明

// 功能说明

// 功能说明
// 功能说明
//								switch (fac.unit)
//								{
//										case 0: PrintfToUart(M0P_UART0, "%%LEL"); break;
//										case 1: PrintfToUart(M0P_UART0, "ppm"); break;
//										case 2: PrintfToUart(M0P_UART0, "%%VOL"); break;
//										case 3: PrintfToUart(M0P_UART0, "umol/mol"); break;
//										case 4: PrintfToUart(M0P_UART0, "mg/m3"); break;
// 功能说明
//								}
//								PrintfToUart(M0P_UART0, ")\r\n");

// 功能说明
// 功能说明

// 功能说明
// 功能说明
//								if (fac.flag_updown == 0)
// 功能说明
//								else if (fac.flag_updown == 1)
// 功能说明
//								else
// 功能说明
//								PrintfToUart(M0P_UART0, ")\r\n");

// 功能说明
// 功能说明
//								PrintfToUart(M0P_UART0, "TWA: %.3f\r\n", fac.twa);
//								PrintfToUart(M0P_UART0, "STEL: %.3f\r\n", fac.stel);

// 功能说明
// 功能说明
//														 fac.work_enable,
// 功能说明

// 功能说明
//														 fac.alarm_enable,
// 功能说明

// 功能说明
//														 fac.channel_enable,
// 功能说明

//								PrintfToUart(M0P_UART0, "============================\r\n\r\n");
//						}
//						break;
//         
//            

// 功能说明
//					{
// 功能说明
//							if (dataLen != 3)
//							{
// 功能说明
//									break;
//							}

//							uint8_t node_id    = payload[0];
//							uint8_t alarm_type = payload[1];
//							uint8_t alarm_cnt  = payload[2];

// 功能说明
//							Alarm_Handle(node_id, alarm_type, alarm_cnt);

// 功能说明
//					}
//					break;

//															
//        default:
//            UART0_SendAck(func, 0xEE);
//            break;
//    }
//}










// 功能说明






volatile static uint8_t u8RxData;
volatile static uint8_t u8TxCnt = 0;
volatile static uint8_t u8RxCnt = 0;
volatile static uint8_t en_tx = 1;
extern volatile uint32_t g_tick_10ms;
static uint32_t s_tjc_tx01_last_log_10ms = 0u;
#define UART_TX_DEBUG 0

void bsp_uart_send_buf_with_txe(uint8_t *a, int b)
{
    uint32_t timeout = 50000u;
    u8TxCnt = 0;
    en_tx = 1;
    while (TRUE)
    {
        if (en_tx)
        {
            en_tx = 0;
            if (b == u8TxCnt)
                break;
            Uart_SendDataIt(M0P_UART1, a[u8TxCnt]); // 功能说明
            timeout = 50000u;
        }
        else
        {
            if ((timeout & 0x3FFFu) == 0u)
            {
                Wdt_Feed();
            }
            if (timeout-- == 0u)
            {
                if (UART_TX_DEBUG && ((uint32_t)(g_tick_10ms - s_tjc_tx01_last_log_10ms) >= 100u))
                {
                    s_tjc_tx01_last_log_10ms = g_tick_10ms;
                    PrintfToUart(M0P_UART2, "TX01 l=%d c=%u e=%u\r\n",
                                 b,
                                 (unsigned)u8TxCnt,
                                 (unsigned)en_tx);
                }
                Uart_ClrStatus(M0P_UART1, UartTC);
                u8TxCnt = 0u;
                en_tx = 1u;
                Wdt_Feed();
                break;
            }
        }
    }
}

// 功能说明
void Uart1_IRQHandler(void)
{
    if (Uart_GetStatus(M0P_UART1, UartTC)) // 功能说明
    {
        Uart_ClrStatus(M0P_UART1, UartTC); // 功能说明
        u8TxCnt++;
        en_tx = 1;
    }
}

// 功能说明
void App_PortInit(void)
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE); // 功能说明

    ///< TX
    stcGpioCfg.enDir = GpioDirOut;
    stcGpioCfg.bOutputVal = TRUE;
    Gpio_Init(GpioPortF, GpioPin0, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortF, GpioPin0, GpioAf3); // 功能说明

    ///< RX
    stcGpioCfg.enDir = GpioDirIn;
    Gpio_Init(GpioPortF, GpioPin1, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortF, GpioPin1, GpioAf3); // 功能说明
}

// 功能说明
void App_UartCfg(void)
{
    stc_uart_cfg_t stcCfg;

    DDL_ZERO_STRUCT(stcCfg);

    // 功能说明
    Sysctrl_SetPeripheralGate(SysctrlPeripheralUart1, TRUE); // 功能说明

    ///< UART Init
    stcCfg.enRunMode = UartMskMode3; // 功能说明
    stcCfg.enStopBit = UartMsk1bit; // 功能说明
    stcCfg.enMmdorCk = UartMskEven; // 功能说明
    stcCfg.stcBaud.u32Baud = 115200; // 功能说明
    stcCfg.stcBaud.enClkDiv = UartMsk8Or16Div; // 功能说明
    stcCfg.stcBaud.u32Pclk = Sysctrl_GetPClkFreq(); // 功能说明
    Uart_Init(M0P_UART1, &stcCfg); // 功能说明

    // 功能说明
    Uart_ClrStatus(M0P_UART1, UartRC); // 功能说明
    Uart_ClrStatus(M0P_UART1, UartTC); // 功能说明
    Uart_EnableIrq(M0P_UART1, UartRxIrq); // 功能说明
    Uart_EnableIrq(M0P_UART1, UartTxIrq); // 功能说明
    EnableNvic(UART1_3_IRQn, IrqLevel2, TRUE); // 功能说明
}

void App_Uart1_Init(void)
{
    // 功能说明
    App_PortInit();

    // 功能说明
    App_UartCfg();
}

void App_Uart1_Deinit(void)
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg);

    Uart_DisableIrq(M0P_UART1, UartRxIrq);
    Uart_DisableIrq(M0P_UART1, UartTxIrq);
    Uart_ClrStatus(M0P_UART1, UartRC);
    Uart_ClrStatus(M0P_UART1, UartTC);

    en_tx = 1;
    u8TxCnt = 0;
    u8RxCnt = 0;

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    /* 功能说明 */
    stcGpioCfg.enDir = GpioDirIn;
    stcGpioCfg.enPu  = GpioPuDisable;
    stcGpioCfg.enPd  = GpioPdDisable;
    stcGpioCfg.enOD  = GpioOdDisable;

    Gpio_Init(GpioPortF, GpioPin0, &stcGpioCfg);
    Gpio_Init(GpioPortF, GpioPin1, &stcGpioCfg);
}


