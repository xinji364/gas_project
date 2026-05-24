#ifndef __UART_PRINTF_H__
#define __UART_PRINTF_H__

#include "ddl.h"
extern volatile uint8_t g_test_hang;
int fputc(int ch, FILE *f);
void Set_PrintUart(M0P_UART_TypeDef *uart);
void App_Uart0_Init(void);
void PrintfToUart(M0P_UART_TypeDef *uartx, const char *fmt, ...);
void App_Uart1_Init(void);
void App_Uart1_Init(void);
void App_Uart1_Deinit(void);
void bsp_uart_send_buf_with_txe(uint8_t *a, int b);
void Uart0_SendStr(const char *str);
void UART_CommandDispatch(char *buf, uint16_t len);
void Frame_Parse(uint8_t *buf, uint16_t len);
void UART0_SendAck(uint8_t funcCode, uint8_t status);
void UART0_SendBytes(uint8_t *buf, uint8_t len);
void UART_Process(void);
void UART0_SendByte(uint8_t data);
#endif
