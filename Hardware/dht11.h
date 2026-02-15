#ifndef _DHT11_H
#define _DHT11_H

void dht11_Init(void);
void dht11_Start(void);
uint8_t dht11_Check(void);
uint8_t dht11_ReadByte(void);
uint8_t dht11_ReadData(uint8_t *H_i, uint8_t *H_f, uint8_t *T_i, uint8_t *T_f);


#endif
