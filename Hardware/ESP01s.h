#ifndef _ESP01S_H
#define _ESP01S_H
#include "paper.h"

extern char ESP_TxBuf[256];
extern volatile uint8_t ESP_LineReady;
extern char ESP_LineBuf[];
extern char ESP_LineBuf_Main[];

extern volatile uint8_t ESP_GotPrompt;

extern volatile uint8_t ESP_IpdReady;
extern volatile uint8_t ipd_buf[1024];              // 按需要调大/调小

extern volatile uint32_t rx_count;

//extern volatile uint8_t ESP_IpdReady ;
extern volatile uint16_t ESP_IpdLen ; 


void ESP_Init(void);
void ESP_SendByte(uint8_t Byte);
void ESP_sendArray(uint8_t *Array,uint16_t Length);
void ESP_SendString(char *String);
uint32_t ESP_Pow(uint32_t X,uint32_t Y);
void ESP_SendNum(uint32_t Num,uint8_t Length);
void ESP_Printf(char *format, ...);

uint16_t ESP_GetRxFlag(void);
uint16_t ESP_GetRxData(void);
void USART2_IRQHandler(void);
void ESP_Clear(void);
void ESP_ResetISR(void);

uint8_t ESP_WaitEvent(ESP_EVENT event, uint32_t timeout);
#endif
