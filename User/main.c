#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "LED.h"
#include "dht11.h"
#include "ESP01s.h"
#include "Serial.h"
#include "onenet.h"
#include "paper.h"
#include <string.h>
#include <stdio.h>

uint8_t H_i, H_f, T_i, T_f;


int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    
    dht11_Init();
    Delay_ms(1000);
    OLED_Init();
    Serial_Init();
    ESP_Init();
    LED_Init();

    OLED_ShowString(0, 0, "Weather Station", OLED_8X16);
    OLED_ShowString(0, 16, "Temp:", OLED_8X16);
    OLED_ShowString(0, 32, "Humi:", OLED_8X16);
    OLED_Update();

    // 1. 初始化
    Serial_Printf("=== Step 1: Init ===\r\n");
    uint8_t retry;
    for(retry = 0; retry < 3; retry++)
    {
        if(onenet_Init() == 1)
        {
            Serial_Printf("Init OK\r\n");
            break;
        }
        Serial_Printf("Init retry %d\r\n", retry + 1);
        Delay_ms(2000);
    }
    if(retry >= 3)
    {
        Serial_Printf("Init FAIL\r\n");
        NVIC_SystemReset();
    }

    // 2. WiFi
    Serial_Printf("=== Step 2: WiFi ===\r\n");
    if(onenet_wifi() != 1)
    {
        Serial_Printf("WiFi FAIL\r\n");
        NVIC_SystemReset();
    }
    Serial_Printf("WiFi OK\r\n");

    // 3. MQTT
    Serial_Printf("=== Step 3: MQTT ===\r\n");
    if(ESP_MQTT_Connect() != 1)
    {
        Serial_Printf("MQTT FAIL\r\n");
        NVIC_SystemReset();
    }
    Serial_Printf("MQTT OK\r\n");

    // 4. 订阅
    Serial_Printf("=== Step 4: Subscribe ===\r\n");
    MQTT_Subscribe();
	
	// 【关键】等所有 +IPD 响应过去，彻底清理
    Delay_ms(3000);
    ESP_GotPrompt = 0;
    ESP_IpdReady = 0;
    ESP_Event = ESP_EVT_NONE;
    // 清空 USART2 硬件缓冲
    while(USART_GetFlagStatus(USART2, USART_FLAG_RXNE) == SET)
        USART_ReceiveData(USART2);
    ESP_ResetISR();

    // 5. 主循环
    Serial_Printf("=== Running ===\r\n");
    uint32_t loop_cnt = 0;

    while(1)
    {
        dht11_ReadData(&H_i, &H_f, &T_i, &T_f);

        OLED_ShowNum(48, 16, T_i, 2, OLED_8X16);
        OLED_ShowChar(64, 16, '.', OLED_8X16);
        OLED_ShowNum(72, 16, T_f, 1, OLED_8X16);
        OLED_ShowString(88, 16, "C", OLED_8X16);

        OLED_ShowNum(48, 32, H_i, 2, OLED_8X16);
        OLED_ShowChar(64, 32, '.', OLED_8X16);
        OLED_ShowNum(72, 32, H_f, 1, OLED_8X16);
        OLED_ShowString(88, 32, "%", OLED_8X16);

        if(LED_State)
            OLED_ShowString(0, 48, "LED: ON ", OLED_8X16);
        else
            OLED_ShowString(0, 48, "LED: OFF", OLED_8X16);
        OLED_Update();

        // 检查远程控制
        Check_Command();

        // 安全时机发送回复
        if(need_reply)
        {
            need_reply = 0;
            Delay_ms(500);  // 等粘包数据过去
            ESP_IpdReady = 0;  // 清掉可能的残留
            onenet_Reply(pending_reply_id);
            Serial_Printf("Reply sent\r\n");
        }

        loop_cnt++;
        
        if(loop_cnt % 2 == 0)
        {
            onenet_Post(H_i, H_f, T_i, T_f);
        }

        Check_Command();
        
        if(need_reply)
        {
            need_reply = 0;
            Delay_ms(500);
            ESP_IpdReady = 0;
            onenet_Reply(pending_reply_id);
            Serial_Printf("Reply sent\r\n");
        }

        if(loop_cnt >= 6)
        {
            loop_cnt = 0;
            Check_Connection();
        }

		Delay_ms(2000);
	}
}

