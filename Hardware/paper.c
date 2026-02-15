#include "stm32f10x.h"                  // Device header
#include <string.h>
#include "Serial.h"
#include "paper.h"

char replyJsonBuffer[256];
volatile uint8_t ESP_PropertyPostReply = 0;

volatile ESP_EVENT ESP_Event = ESP_EVT_NONE;

#include <string.h>
#include <stdio.h> // for sscanf if needed

// 确保这些在头文件中定义了

void ESP_ParseLine(char *line)
{
    // 【关键修复】如果已经收到了 '>'，不要让 OK 覆盖它
    if (ESP_Event == ESP_EVT_RAW_PROMPT)
        return;
    
    // 以下是你原来的判断逻辑，顺序不变
    if (strstr(line, "+MQTTPUB:0") || strstr(line, "+MQTTPUBRAW:0") || strstr(line, "+MQTTPUB:OK"))
        ESP_Event = ESP_EVT_MQTTPUB;

    else if (strstr(line, "SEND OK"))
        ESP_Event = ESP_EVT_SEND_OK;

    else if (strstr(line, "SEND FAIL"))
        ESP_Event = ESP_EVT_SEND_ERROR;

    else if (strstr(line, "WIFI GOT IP") || strstr(line, "WIFI CONNECTED"))
        ESP_Event = ESP_EVT_WIFI_GOT_IP;

    else if (strstr(line, "busy p"))
        ESP_Event = ESP_EVT_BUSY;

    else if (strstr(line, "+MQTTCONNECTED:0"))
        ESP_Event = ESP_EVT_MQTT_CONNECTED;

    else if (strstr(line, "CLOSED"))
        ESP_Event = ESP_EVT_MQTT_CLOSED;

    else if (strstr(line, "+MQTTSUBRECV"))
    {
        if (strstr(line, "thing/property/post/reply"))
        {
            ESP_Event = ESP_EVT_PUB_REPLY;
            char *p = strchr(line, '{');
            if (p)
            {
                strcpy(replyJsonBuffer, p);
                ESP_PropertyPostReply = 1;
            }
        }
        else
        {
            ESP_Event = ESP_EVT_MQTTSUB_MQTTSUBRECV;
        }
    }

    else if (strstr(line, "CONNECT"))
        ESP_Event = ESP_EVT_OK;

    else if (strstr(line, "ALREADY CONNECTED"))
        ESP_Event = ESP_EVT_OK;

    else if (strstr(line, "OK"))
        ESP_Event = ESP_EVT_OK;

    else if (strstr(line, "ERROR") || strstr(line, "FAIL"))
        ESP_Event = ESP_EVT_ERROR;
}

