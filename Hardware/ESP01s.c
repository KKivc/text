#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Serial.h"
#include "paper.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>



char ESP_TxBuf[256];
//uint8_t RX, Flag;
void ESP_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);
	
	GPIO_InitTypeDef GPIO_Init_Structure;
	GPIO_Init_Structure.GPIO_Mode = GPIO_Mode_AF_PP;  
	GPIO_Init_Structure.GPIO_Pin = GPIO_Pin_2;
	GPIO_Init_Structure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_Init_Structure);
	
	GPIO_Init_Structure.GPIO_Mode = GPIO_Mode_IN_FLOATING;  
	GPIO_Init_Structure.GPIO_Pin = GPIO_Pin_3;
	GPIO_Init_Structure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_Init_Structure);
	
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 115200;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; //硬件流控制
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART2,&USART_InitStructure);
	
	USART_ITConfig(USART2,USART_IT_RXNE,ENABLE);  //中断
//	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init(&NVIC_InitStructure);
	
	USART_Cmd(USART2,ENABLE);
}

void ESP_SendByte(uint8_t Byte)
{
	USART_SendData(USART2,Byte);
	while (USART_GetFlagStatus(USART2,USART_FLAG_TXE) == RESET);
	
}

void ESP_sendArray(uint8_t *Array,uint16_t Length)
{
	uint16_t i;
	for(i=0;i<Length;i++)
	{
		ESP_SendByte(Array[i]);
	}
}

void ESP_SendString(char *str)
{
    while(*str)
    {
        USART_SendData(USART2, *str++);
        while(USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
//        Delay_ms(2);   
    }
}

void ES_Printf(char *format, ...)
{
	char buf[256];
	va_list arg;
	va_start(arg, format);
	vsprintf(buf, format, arg);
	va_end(arg);
	
	ESP_SendString(buf);
}

uint32_t ESP_Pow(uint32_t X,uint32_t Y)
{
	uint32_t Result = 1;
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

void ESP_SendNum(uint32_t Num,uint8_t Length)
{
	uint8_t i;
	for(i=0;i<Length;i++)
	{
		ESP_SendByte(Num / ESP_Pow(10,Length-i-1) % 10 + 0x30);
	}
}

//uint16_t ESP01s_GetRxFlag(void)
//{
//	if(Flag == 1)
//	{
//		Flag = 0;
//		return 1;
//	}
//	return 0;
//}
//	
//uint16_t ESP01s_GetRxData(void)
//{
//	return RX;
//}

typedef enum{Rx_Wait,
Rx_Reing,
}RX_STATE; //状态列表 

volatile RX_STATE rx_state = Rx_Wait; //当前状态
volatile uint8_t ESP_LineReady = 0;
char ESP_LineBuf[256];
volatile uint16_t Rx_index = 0; 
char ESP_LineBuf_Main[256];


typedef enum {
    RX_MODE_LINE = 0,   // 普通文本行（OK/ERROR/WIFI GOT IP/SEND OK等）
    RX_MODE_IPD_LEN,    // 正在解析 +IPD,<len> 的数字部分
    RX_MODE_IPD_PAYLOAD // 正在接收 <len> 字节二进制payload
} RX_MODE;

volatile RX_MODE rx_mode = RX_MODE_LINE;

static char line_buf[256];
static volatile uint16_t line_idx = 0;

volatile uint8_t ipd_buf[1024];              // 按需要调大/调小
static volatile uint16_t ipd_idx = 0;
static volatile uint16_t ipd_need = 0;

volatile uint8_t ESP_IpdReady = 0;
volatile uint16_t ESP_IpdLen  = 0;         // 本次IPD payload长度

// 用于识别 "+IPD," 前缀
static const char ipd_prefix[] = "+IPD,";
static volatile uint8_t ipd_prefix_idx = 0;

volatile uint8_t ESP_GotPrompt = 0;

volatile uint32_t rx_count = 0;

void USART2_IRQHandler(void)
{
    if (USART_GetITStatus(USART2, USART_IT_RXNE) == SET)
    {
        uint8_t ch = (uint8_t)USART_ReceiveData(USART2);
		
		rx_count++; 
		USART_SendData(USART1, ch);
        while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);

        switch (rx_mode)
        {
        case RX_MODE_LINE:  // 只能有一个！
            
            // 【修改点】用独立标志检测 '>'
            if (ch == '>') {
                ESP_GotPrompt = 1;
                // 不设置 ESP_Event
            }

            // 存入行缓冲区
            if (line_idx < 255) {
                line_buf[line_idx++] = (char)ch;
                line_buf[line_idx] = '\0';
            }

            // 检测 "+IPD,"
            if (line_idx >= 5) {
                if (strncmp(&line_buf[line_idx - 5], "+IPD,", 5) == 0) {
                    rx_mode = RX_MODE_IPD_LEN;
                    ipd_need = 0;
                    ipd_idx = 0;
                    line_idx = 0;
                    memset(line_buf, 0, sizeof(line_buf));
                    break;
                }
            }

            // 换行时解析
            if (ch == '\n') {
                if (line_idx > 0 && (line_buf[line_idx-1] == '\n' || line_buf[line_idx-1] == '\r'))
                    line_buf[line_idx-1] = '\0';
                if (line_idx > 1 && (line_buf[line_idx-2] == '\r'))
                    line_buf[line_idx-2] = '\0';

                if (strlen(line_buf) > 0) {
                    ESP_ParseLine(line_buf);
                }

                line_idx = 0;
                memset(line_buf, 0, sizeof(line_buf));
            }
            break;

        case RX_MODE_IPD_LEN:
            if (ch >= '0' && ch <= '9') {
                ipd_need = ipd_need * 10 + (ch - '0');
                if (ipd_need > 1020) ipd_need = 1020;
            }
            else if (ch == ':') {
                rx_mode = RX_MODE_IPD_PAYLOAD;
                ipd_idx = 0;
                if (ipd_need == 0) rx_mode = RX_MODE_LINE;
            }
            else {
                rx_mode = RX_MODE_LINE;
                line_idx = 0;
            }
            break;

        case RX_MODE_IPD_PAYLOAD:
            if (ipd_idx < 1024) {
                ipd_buf[ipd_idx++] = ch;
            }
            if (ipd_idx >= ipd_need) {
                ESP_IpdLen = ipd_need;
                ESP_IpdReady = 1;
                ESP_Event = ESP_EVT_IPD_READY;
                rx_mode = RX_MODE_LINE;
                line_idx = 0;
                memset(line_buf, 0, sizeof(line_buf));
            }
            break;
        }

        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
    }
}



void ESP_Clear(void)
{
    ESP_LineReady = 0;
    Rx_index = 0;
    memset(ESP_LineBuf, 0, sizeof(ESP_LineBuf));

    // ---- 如果你用了 IPD 状态机，一定要重置 ----
    rx_mode = RX_MODE_LINE;
    ipd_prefix_idx = 0;
    ipd_need = 0;
    ipd_idx = 0;
    ESP_IpdReady = 0;
    ESP_IpdLen = 0;
}

void ESP_ResetISR(void)
{
    __disable_irq();
    rx_mode = RX_MODE_LINE;
    line_idx = 0;
    memset(line_buf, 0, sizeof(line_buf));
    ipd_need = 0;
    ipd_idx = 0;
    ESP_Event = ESP_EVT_NONE;
    ESP_GotPrompt = 0;
    ESP_IpdReady = 0;
    ESP_IpdLen = 0;
    __enable_irq();
}


uint8_t ESP_WaitEvent(ESP_EVENT event, uint32_t timeout)
{
	while(timeout--)
	{
		if(ESP_Event == event)
		{
			ESP_Event = ESP_EVT_NONE;
			return 1;
		}
		if(ESP_Event == ESP_EVT_ERROR)
		{
			ESP_Event = ESP_EVT_NONE;
			return 2;
		}
		if(ESP_Event == ESP_EVT_BUSY)
		{
			ESP_Event = ESP_EVT_NONE;
		//	return 3;
		}
		Delay_ms(1);
	}
	return 0;
}
