#include "stm32f10x.h"                  // Device header
#include "ESP01s.h"
#include "delay.h"
#include "Serial.h"
#include "paper.h"
#include "LED.h"
#include <stdio.h>
#include <string.h>

#define wifi_name			"CMCC-YFCF"
#define wifi_password		"cb13960176782"

#define DeviceName		"dev001"
#define ProductID		"U8p34gbgmG"
#define Token			"version=2018-10-31&res=products%2FU8p34gbgmG%2Fdevices%2Fdev001&et=2528259784&method=md5&sign=lAn88M014VFqz%2B1SN4P5cg%3D%3D"
#define APIKey			"SlU4TkRiY3JWN0VIb3dQMGJOTVBYcnUyM0l6UWdEUVE="

uint8_t LED_State;

char pending_reply_id[16] = {0};
uint8_t need_reply = 0;

static int mqtt_encode_rl(uint32_t len, uint8_t *out)
{
    int i = 0;
    do {
        uint8_t d = (uint8_t)(len % 128);
        len /= 128;
        if (len) d |= 0x80;
        out[i++] = d;
    } while (len && i < 4);
    return i; // 1~4
}


uint8_t MQTT_TxBuf[512]; 

int MQTT_Connect_Packet(uint8_t *out,
                        const char *clientId,
                        const char *username,
                        const char *password,
                        uint16_t keepAliveSec)
{
    uint16_t cid_len = (uint16_t)strlen(clientId);
    uint16_t usr_len = (uint16_t)strlen(username);
    uint16_t pwd_len = (uint16_t)strlen(password);

    // Variable Header(10) + Payload
    uint32_t payload_len = (2 + cid_len) + (2 + usr_len) + (2 + pwd_len);
    uint32_t remain_len  = 10 + payload_len;

    int i = 0;
    out[i++] = 0x10; // CONNECT

    // Remaining Length (variable)
    i += mqtt_encode_rl(remain_len, &out[i]);

    // Protocol Name "MQTT"
    out[i++] = 0x00; out[i++] = 0x04;
    out[i++] = 'M';  out[i++] = 'Q'; out[i++] = 'T'; out[i++] = 'T';

    out[i++] = 0x04; // v3.1.1

    // Connect Flags: User+Pass + CleanSession (0xC2)
    out[i++] = 0xC2;

    // KeepAlive
    out[i++] = (uint8_t)(keepAliveSec >> 8);
    out[i++] = (uint8_t)(keepAliveSec & 0xFF);

    // ClientID
    out[i++] = (uint8_t)(cid_len >> 8);
    out[i++] = (uint8_t)(cid_len & 0xFF);
    memcpy(&out[i], clientId, cid_len); i += cid_len;

    // Username
    out[i++] = (uint8_t)(usr_len >> 8);
    out[i++] = (uint8_t)(usr_len & 0xFF);
    memcpy(&out[i], username, usr_len); i += usr_len;

    // Password (Token)
    out[i++] = (uint8_t)(pwd_len >> 8);
    out[i++] = (uint8_t)(pwd_len & 0xFF);
    memcpy(&out[i], password, pwd_len); i += pwd_len;

    return i; // 这个 i 就是 AT+CIPSEND= 的长度
}

 uint8_t mqtt_is_connack_ok(const volatile  uint8_t *p, uint16_t n)
{
    return (n >= 4 && p[0]==0x20 && p[1]==0x02 && p[2]==0x00 && p[3]==0x00);
}

 uint8_t mqtt_connack_rc(const volatile  uint8_t *p, uint16_t n)
{
    if (n >= 4 && p[0]==0x20 && p[1]==0x02) return p[3]; // return code
    return 0xFF;
}



uint8_t onenet_Init(void)
{
    // 1. 退出透传
    ESP_SendString("+++");
    Delay_ms(1500);
    
    // 2. 关闭连接
    ESP_SendString("AT+CIPCLOSE\r\n");
    Delay_ms(1000);
    
    // 3. 关闭 USART2 中断，防止乱码污染
    USART_ITConfig(USART2, USART_IT_RXNE, DISABLE);
    
    // 4. 复位
    ESP_SendString("AT+RST\r\n");
    Delay_ms(8000);  // 等 8 秒，让所有启动日志过去
    
    // 5. 清空残留数据
    while(USART_GetFlagStatus(USART2, USART_FLAG_RXNE) == SET)
        USART_ReceiveData(USART2);
    
    // 6. 重新开中断
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
    ESP_ResetISR();
    
    // 7. 关回显
    Serial_Printf("Testing AT...\r\n");
    ESP_SendString("ATE0\r\n");
    Delay_ms(1000);
    ESP_ResetISR();
    
    // 8. 测试 AT
    ESP_SendString("AT\r\n");
    if(ESP_WaitEvent(ESP_EVT_OK, 2000) != 1)
    {
        ESP_ResetISR();
        Delay_ms(1000);
        ESP_SendString("AT\r\n");
        if(ESP_WaitEvent(ESP_EVT_OK, 2000) != 1)
        {
            Serial_Printf("AT No Response!\r\n");
            return 0;
        }
    }
    
    ESP_ResetISR();
    ESP_SendString("AT+CWMODE=1\r\n");
    ESP_WaitEvent(ESP_EVT_OK, 1000);
    
    ESP_ResetISR();
    ESP_SendString("AT+CIPMUX=0\r\n");
    ESP_WaitEvent(ESP_EVT_OK, 1000);
    
    Serial_Printf("Init Done!\r\n");
    return 1;
}





uint8_t onenet_wifi(void)
{
    ESP_Clear();
    ESP_SendString("AT+CWMODE=1\r\n");
    if(ESP_WaitEvent(ESP_EVT_OK, 2000) != 1) return 0;

    ESP_Clear();
    sprintf(ESP_TxBuf, "AT+CWJAP=\"%s\",\"%s\"\r\n", wifi_name, wifi_password);
    ESP_SendString(ESP_TxBuf);

    // 等 WIFI GOT IP
    if(ESP_WaitEvent(ESP_EVT_WIFI_GOT_IP, 20000) != 1) return 0;
    
    // 【关键】等后面那个残留的 OK 出来，把它吃掉
    ESP_WaitEvent(ESP_EVT_OK, 3000);
    
    // 再多等一会，让 DHCP 彻底完成
    Delay_ms(2000);
    
    // 彻底清空
    ESP_Clear();
    
    return 1;
}

 uint8_t TCP_SendPacket(const uint8_t *data, uint16_t len)
{
    ESP_Clear();
    ESP_Event = ESP_EVT_NONE;

    sprintf(ESP_TxBuf, "AT+CIPSEND=%u\r\n", len);
    ESP_SendString(ESP_TxBuf);

    if (ESP_WaitEvent(ESP_EVT_RAW_PROMPT, 3000) != 1) return 0;

    ESP_sendArray((uint8_t*)data, len);

    if (ESP_WaitEvent(ESP_EVT_SEND_OK, 5000) != 1) return 0;
    return 1;
}

uint8_t ESP_MQTT_Connect(void)
{
    ESP_Clear();
    Delay_ms(500);
    ESP_Clear();

    // 1. TCP
    Serial_Printf("TCP...\r\n");
    ESP_SendString("AT+CIPSTART=\"TCP\",\"www.onenet.hk.chinamobile.com\",1883\r\n");
    
    uint8_t tcp_ok = 0;
    uint32_t timeout = 15000;
    while(timeout--)
    {
        if(ESP_Event == ESP_EVT_OK)
        {
            tcp_ok = 1;
            ESP_Event = ESP_EVT_NONE;
            break;
        }
        if(ESP_Event == ESP_EVT_ERROR || ESP_Event == ESP_EVT_BUSY)
            ESP_Event = ESP_EVT_NONE;
        Delay_ms(1);
    }
    if (!tcp_ok) { Serial_Printf("TCP Fail\r\n"); return 0; }
    
    Serial_Printf("TCP OK\r\n");
    Delay_ms(2000);
    ESP_Clear();
	
	Serial_Printf("Token len=%d\r\n", strlen(Token));


       // 2. 拼包
    int packet_len = MQTT_Connect_Packet(MQTT_TxBuf, DeviceName, ProductID, Token, 60);
    if (packet_len <= 0) return 0;

    // 【调试】打印报文前40字节
    Serial_Printf("LEN=%d\r\n", packet_len);
    int j;
    for(j = 0; j < 40 && j < packet_len; j++)
    {
        Serial_Printf("%02X ", MQTT_TxBuf[j]);
        if((j+1) % 16 == 0) Serial_Printf("\r\n");
    }
    Serial_Printf("\r\n");
    
    // 再打印最后20字节（Token尾部）
    Serial_Printf("TAIL:\r\n");
    for(j = packet_len - 20; j < packet_len; j++)
    {
        Serial_Printf("%02X ", MQTT_TxBuf[j]);
    }
    Serial_Printf("\r\n");


    // 3. CIPSEND
    Serial_Printf("SEND %d\r\n", packet_len);
    ESP_GotPrompt = 0;
    sprintf(ESP_TxBuf, "AT+CIPSEND=%d\r\n", packet_len);
    ESP_SendString(ESP_TxBuf);

    // 等 '>' （用独立标志）
    uint8_t got_prompt = 0;
    timeout = 5000;
    while(timeout--)
    {
        if(ESP_GotPrompt == 1)
        {
            got_prompt = 1;
            ESP_GotPrompt = 0;
            break;
        }
        Delay_ms(1);
    }
    if (!got_prompt) { Serial_Printf("No >\r\n"); return 0; }
    Serial_Printf("> OK\r\n");

    // 4. 发送二进制
    ESP_Clear();
    ESP_sendArray(MQTT_TxBuf, (uint16_t)packet_len);

    uint8_t ret = ESP_WaitEvent(ESP_EVT_SEND_OK, 5000);
    if (ret != 1) { Serial_Printf("Send Fail\r\n"); return 0; }
    Serial_Printf("Sent\r\n");

    // 5. 等 CONNACK
    ESP_Clear();
    ret = ESP_WaitEvent(ESP_EVT_IPD_READY, 10000);
    if (ret == 1) 
    {
        Serial_Printf("RC=%d\r\n", ipd_buf[3]);
        if (ESP_IpdLen >= 4 && ipd_buf[0] == 0x20 && ipd_buf[1] == 0x02 && ipd_buf[3] == 0x00)
        {
            Serial_Printf("MQTT OK!\r\n");
            return 1;
        }
    }
    
    Serial_Printf("MQTT Fail\r\n");
    return 0;
}


uint8_t onenet_mqtt_ping(void)
{
    uint8_t ping[2] = {0xC0, 0x00};
    
    ESP_GotPrompt = 0;
	ESP_IpdReady = 0;
	ESP_Event = ESP_EVT_NONE;

    
    ESP_SendString("AT+CIPSEND=2\r\n");
    
    uint32_t timeout = 3000;
    while(timeout--)
    {
        if(ESP_GotPrompt == 1) { ESP_GotPrompt = 0; break; }
        Delay_ms(1);
    }
    if(timeout == 0) return 0;
    
    ESP_GotPrompt = 0;
	ESP_IpdReady = 0;
	ESP_Event = ESP_EVT_NONE;

    ESP_sendArray(ping, 2);
    
    if(ESP_WaitEvent(ESP_EVT_SEND_OK, 3000) == 1)
        return 1;
    
    return 0;
}


int MQTT_Publish_Packet(uint8_t *out, const char *topic, const char *payload)
{
	uint16_t topic_len = (uint16_t)strlen(topic);
    uint16_t payload_len = (uint16_t)strlen(payload);
    
    // Remaining Length = 2(topic长度字段) + topic_len + payload_len
    uint32_t remain_len = 2 + topic_len + payload_len;
    
    int i = 0;
    out[i++] = 0x30; // PUBLISH, QoS0, 不保留
    
    // Remaining Length (变长编码)
    i += mqtt_encode_rl(remain_len, &out[i]);
    
    // Topic
    out[i++] = (uint8_t)(topic_len >> 8);
    out[i++] = (uint8_t)(topic_len & 0xFF);
    memcpy(&out[i], topic, topic_len); 
    i += topic_len;
    
    // Payload
    memcpy(&out[i], payload, payload_len); 
    i += payload_len;
    
    return i; // 总字节数
}



void onenet_Post(uint8_t H_i, uint8_t H_f, uint8_t T_i, uint8_t T_f)
{
    static uint32_t msg_id = 1;
    
    char json[160];
    int json_len = snprintf(json, sizeof(json),
        "{\"id\":\"%d\",\"version\":\"1.0\",\"params\":{"
        "\"Temp\":{\"value\":%d.%d},"
        "\"Humi\":{\"value\":%d.%d},"
        "\"LED\":{\"value\":%s}"
        "}}",
        (int)msg_id++, T_i, T_f, H_i, H_f, LED_State ? "true" : "false");
    
    if(json_len <= 0 || json_len >= (int)sizeof(json)) return;
    
    char topic[80];
    snprintf(topic, sizeof(topic), 
        "$sys/%s/%s/thing/property/post", 
        ProductID, DeviceName);
    
    int packet_len = MQTT_Publish_Packet(MQTT_TxBuf, topic, json);
    if(packet_len <= 0) return;
    
    Serial_Printf("Sending %d bytes\r\n", packet_len);
    
    ESP_GotPrompt = 0;
    ESP_IpdReady = 0;
    ESP_Event = ESP_EVT_NONE;
    
    sprintf(ESP_TxBuf, "AT+CIPSEND=%d\r\n", packet_len);
    ESP_SendString(ESP_TxBuf);
    
    uint32_t timeout = 3000;
    while(timeout--)
    {
        if(ESP_GotPrompt == 1) { ESP_GotPrompt = 0; break; }
        Delay_ms(1);
    }
    if(timeout == 0)
    {
        Serial_Printf("Post: No >\r\n");
        return;
    }
    
    ESP_Event = ESP_EVT_NONE;
    ESP_sendArray(MQTT_TxBuf, (uint16_t)packet_len);
    
    if(ESP_WaitEvent(ESP_EVT_SEND_OK, 3000) == 1)
    {
        Serial_Printf("Post OK\r\n");
    }
    else
    {
        Serial_Printf("Post Fail\r\n");
    }
}


int MQTT_Subscribe_Packet(uint8_t *out, const char *topic, uint16_t pkt_id)
{
	uint16_t topic_len = (uint16_t)strlen(topic);
    uint32_t remain_len = 2 + 2 + topic_len + 1;
    
    int i = 0;
    out[i++] = 0x82; // SUBSCRIBE
    i += mqtt_encode_rl(remain_len, &out[i]);
    
    // Packet ID
    out[i++] = (uint8_t)(pkt_id >> 8);
    out[i++] = (uint8_t)(pkt_id & 0xFF);
    
    // Topic
    out[i++] = (uint8_t)(topic_len >> 8);
    out[i++] = (uint8_t)(topic_len & 0xFF);
    memcpy(&out[i], topic, topic_len);
    i += topic_len;
    
    // QoS 0
    out[i++] = 0x00;
    
    return i;
}

uint8_t MQTT_Subscribe(void)
{
    char topic[80];
    int packet_len;
    
    // 订阅1：属性设置（控制命令）
    snprintf(topic, sizeof(topic),
        "$sys/%s/%s/thing/property/set",
        ProductID, DeviceName);
    
    packet_len = MQTT_Subscribe_Packet(MQTT_TxBuf, topic, 1);
    if(packet_len <= 0) return 0;
    
    ESP_GotPrompt = 0;
    ESP_Clear();
    sprintf(ESP_TxBuf, "AT+CIPSEND=%d\r\n", packet_len);
    ESP_SendString(ESP_TxBuf);
    
    uint32_t timeout = 3000;
    while(timeout--)
    {
        if(ESP_GotPrompt == 1) { ESP_GotPrompt = 0; break; }
        Delay_ms(1);
    }
    if(timeout == 0) return 0;
    
    ESP_Clear();
    ESP_sendArray(MQTT_TxBuf, (uint16_t)packet_len);
    if(ESP_WaitEvent(ESP_EVT_SEND_OK, 3000) == 1)
        Serial_Printf("Sub1 OK\r\n");
    
    Delay_ms(1000);
    ESP_ResetISR();
    
    // 订阅2：上报响应
    snprintf(topic, sizeof(topic),
        "$sys/%s/%s/thing/property/post/reply",
        ProductID, DeviceName);
    
    packet_len = MQTT_Subscribe_Packet(MQTT_TxBuf, topic, 2);
    if(packet_len <= 0) return 0;
    
    ESP_GotPrompt = 0;
    ESP_Clear();
    sprintf(ESP_TxBuf, "AT+CIPSEND=%d\r\n", packet_len);
    ESP_SendString(ESP_TxBuf);
    
    timeout = 3000;
    while(timeout--)
    {
        if(ESP_GotPrompt == 1) { ESP_GotPrompt = 0; break; }
        Delay_ms(1);
    }
    if(timeout == 0) return 0;
    
    ESP_Clear();
    ESP_sendArray(MQTT_TxBuf, (uint16_t)packet_len);
    if(ESP_WaitEvent(ESP_EVT_SEND_OK, 3000) == 1)
        Serial_Printf("Sub2 OK\r\n");
    
    Delay_ms(1000);
    ESP_ResetISR();
    
    return 1;
}


/*断线重连*/
void Check_Connection(void)
{
	if(onenet_mqtt_ping() == 1)
	{
		Serial_Printf("Ping OK\r\n");
        return;
	}
	 Serial_Printf("Offline! Reconnecting...\r\n");
	
	   // 第一次尝试：只重连 MQTT
	if(ESP_MQTT_Connect() == 1)
	{
		Serial_Printf("MQTT Reconnected\r\n");
        MQTT_Subscribe();
        return;
	}
	
	 // 第二次尝试：重连 WiFi + MQTT
    Serial_Printf("WiFi Reconnecting...\r\n");
    onenet_wifi();
    if(ESP_MQTT_Connect() == 1)
    {
        Serial_Printf("Full Reconnected\r\n");
        MQTT_Subscribe();
        return;
    }
	
	// 第三次尝试：完全重新初始化
    Serial_Printf("Full Reset...\r\n");
    onenet_Init();
    onenet_wifi();
    ESP_MQTT_Connect();
    MQTT_Subscribe();

}

void onenet_Reply(const char *msg_id)
{
    char json[128];
    int json_len = snprintf(json, sizeof(json),
        "{\"id\":\"%s\",\"code\":200,\"msg\":\"success\"}",
        msg_id);
    
    if(json_len <= 0 || json_len >= (int)sizeof(json)) return;
    
    char topic[80];
    snprintf(topic, sizeof(topic),
        "$sys/%s/%s/thing/property/set_reply",
        ProductID, DeviceName);
    
    int packet_len = MQTT_Publish_Packet(MQTT_TxBuf, topic, json);
    if(packet_len <= 0) return;
    
    ESP_GotPrompt = 0;
	ESP_IpdReady = 0;
	ESP_Event = ESP_EVT_NONE;

    
    sprintf(ESP_TxBuf, "AT+CIPSEND=%d\r\n", packet_len);
    ESP_SendString(ESP_TxBuf);
    
    uint32_t timeout = 3000;
    while(timeout--)
    {
        if(ESP_GotPrompt == 1) { ESP_GotPrompt = 0; break; }
        Delay_ms(1);
    }
    if(timeout == 0) return;
    
    ESP_GotPrompt = 0;
	ESP_IpdReady = 0;
	ESP_Event = ESP_EVT_NONE;

    ESP_sendArray(MQTT_TxBuf, (uint16_t)packet_len);
    ESP_WaitEvent(ESP_EVT_SEND_OK, 3000);
}



	/* 检查远程控制命令*/
void Check_Command(void)
{
    if(ESP_IpdReady == 0) return;
    ESP_IpdReady = 0;
    
    char *json_start = NULL;
    uint16_t i;
    for(i = 0; i < ESP_IpdLen; i++)
    {
        if(ipd_buf[i] == '{')
        {
            json_start = (char*)&ipd_buf[i];
            break;
        }
    }
    if(json_start == NULL) return;
    
    // 跳过 post/reply
    if(strstr(json_start, "\"params\"") == NULL)
    {
        return;
    }
    
    Serial_Printf("CMD:%s\r\n", json_start);
    
    // 提取 id
    char *id_pos = strstr(json_start, "\"id\":\"");
    if(id_pos != NULL)
    {
        id_pos += 6;
        int j = 0;
        while(*id_pos != '"' && j < 15)
        {
            pending_reply_id[j++] = *id_pos++;
        }
        pending_reply_id[j] = '\0';
    }
    
    // 查找 LED
    char *led_pos = strstr(json_start, "\"LED\"");
    if(led_pos != NULL)
    {
        char *colon = strchr(led_pos, ':');
        if(colon != NULL)
        {
            colon++;
            while(*colon == ' ') colon++;
            
            if(*colon == 't' || *colon == 'T' || *colon == '1')
            {
                LED_State = 1;
                LED1_ON();
                Serial_Printf("LED ON\r\n");
            }
            else
            {
                LED_State = 0;
                LED1_OFF();
                Serial_Printf("LED OFF\r\n");
            }
        }
    }
    
    // 标记需要回复，不在这里直接发
    need_reply = 1;
}
