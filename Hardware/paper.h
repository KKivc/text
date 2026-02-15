#ifndef _PAPER_H
#define _PAPER_H

extern volatile uint8_t ESP_CmdResult;
extern volatile uint8_t ESP_MQTT_Connected;
extern volatile uint8_t ESP_Wifi_GotIP;

void ESP_ParseLine(char *line);

typedef enum
{
    ESP_EVT_NONE = 0,
    ESP_EVT_OK,
    ESP_EVT_ERROR,
	ESP_EVT_SEND_OK,
	ESP_EVT_SEND_ERROR,
    ESP_EVT_BUSY,
    ESP_EVT_WIFI_GOT_IP,
	ESP_EVT_WIFI_CONNECTED,
    ESP_EVT_MQTT_CONNECTED,
	ESP_EVT_MQTTSUB_MQTTSUBRECV,
    ESP_EVT_MQTT_CLOSED,
	ESP_EVT_PUB_REPLY,
	ESP_EVT_RAW_PROMPT,
	ESP_EVT_MQTT_CONNACK,
	ESP_EVT_IPD_READY,
	ESP_EVT_MQTTPUB
	
}ESP_EVENT;

extern volatile ESP_EVENT ESP_Event;
extern char replyJsonBuffer[256];
extern volatile uint8_t ESP_PropertyPostReply;

#endif
