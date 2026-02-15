#include "stm32f10x.h"                  // Device header
#include "Delay.h"

void Key_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	GPIO_InitTypeDef GPIO_Init_Structure;
	GPIO_Init_Structure.GPIO_Mode = GPIO_Mode_IPU;  //上拉
	GPIO_Init_Structure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_11;
	GPIO_Init_Structure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB,&GPIO_Init_Structure);
}

uint8_t Key_GetNum(void)
{
	uint8_t KeyNum =0;  //没有按键按下，返回0按键值
	if(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_1) == 0)  //读取接口判断高/低电平，按键是否按下
	{
		Delay_ms(20);
		while(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_1) == 0); //判断是否松手，没松手就一直卡着
		Delay_ms(20);
		KeyNum = 1;
	
	}
	if(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_11) == 0)  //读取接口判断高/低电平，按键是否按下
	{
		Delay_ms(20);
		while(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_11) == 0); //判断是否松手，没松手就一直卡着
		Delay_ms(20);
		KeyNum = 2;
	
	}
	return KeyNum;
}
