#ifndef _SERIAL_H
#define _SERIAL_H
#include <stdio.h>

//extern uint8_t Serial_RxPacket[];
extern uint8_t Serial_TxPacket[];
extern char Serial_RxPacket[];
extern uint16_t RxFlag;

void Serial_Init(void);
void Serial_SendByte(uint8_t Byte);
void Serial_sendArray(uint8_t *Array,uint16_t Length);
void Serial_SendString(char *String);
void Serial_SendNum(uint32_t Num,uint8_t Length);
void Serial_Printf(char *format, ...);
uint16_t Serial_GetRxFlag(void);
void Serial_SendPacket(void);

#endif
