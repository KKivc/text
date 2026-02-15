#include "stm32f10x.h"                  // Device header
#include "Delay.h"

void dht11_PortOut(uint8_t x)
{
	GPIO_WriteBit(GPIOB,GPIO_Pin_14,(BitAction)x);
}

uint8_t dht11_PortIn(void)
{
	uint8_t x;
	x = GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_14);
	return x;
}

void dht11_IN(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}

void dht11_OUT(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}



void dht11_Start(void)
{
	dht11_OUT();
	dht11_PortOut(0);
	Delay_ms(20);
	dht11_PortOut(1);
	Delay_us(30);
	dht11_IN();


}	

// 0成功 ，1失败 
uint8_t dht11_Check(void)
{
	uint8_t retry = 100;
	dht11_IN();
	while (dht11_PortIn() == 1)  //while+delay = 轮询
	{
		retry--;
		Delay_us(1); //1us问一遍
		if(retry == 0)
		{
			return 1;
		}
	}
	retry = 100;
	while (dht11_PortIn() == 0)
	{
		retry--;
		Delay_us(1); 
		if(retry == 0)
		{
			return 1;
		}
	}
	retry = 100;
	while (dht11_PortIn() == 1)  
	{
		retry--;
		Delay_us(1); 
		if(retry == 0)
		{
			return 1;
		}
	}
	return 0;
}

uint8_t dht11_ReadByte(void)
{
	uint8_t Byte = 0x00;
	uint8_t i;
	
	for(i=0;i<8;i++)
	{
		
		while (dht11_PortIn() == 0);
		Delay_us(30);
		if(dht11_PortIn() == 1)
		{
			Byte |= (0x80>>i);
			
			while(dht11_PortIn() == 1);
			
		}
	}
	return Byte;
}

void dht11_ReadData(uint8_t *H_i, uint8_t *H_f, uint8_t *T_i, uint8_t *T_f)
{
	uint8_t i, buf[5];
	dht11_Start();
	if(dht11_Check() == 0)
	{
		for(i=0;i<5;i++)
		{
			buf[i] = dht11_ReadByte();
		}
		if((buf[0]+buf[1]+buf[2]+buf[3]) == buf[4])
		{
			*H_i = buf[0];
			*H_f = buf[1];
			*T_i = buf[2];
			*T_f = buf[3];
		}
	}
	Delay_us(50);
	dht11_PortOut(1);
}

void dht11_Init(void)
{
	dht11_Start();
	dht11_Check();
}
