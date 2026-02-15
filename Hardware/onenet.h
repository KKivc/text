#ifndef _ONENET_H
#define _ONENET_H

uint8_t onenet_Init(void);
uint8_t onenet_wifi(void);
uint8_t ESP_MQTT_Connect(void);
uint8_t MQTT_Subscribe(void);
void Check_Connection(void);
void Check_Command(void);
void onenet_Post(uint8_t H_i, uint8_t H_f, uint8_t T_i, uint8_t T_f);

int MQTT_Connect_Packet(uint8_t *out,
                        const char *clientId,
                        const char *username,
                        const char *password,
                        uint16_t keepAliveSec);

static uint8_t mqtt_is_connack_ok(const uint8_t *p, uint16_t n);
static uint8_t mqtt_connack_rc(const uint8_t *p, uint16_t n);
static int mqtt_encode_rl(uint32_t len, uint8_t *out);
						
uint8_t onenet_mqtt_ping(void);
int MQTT_Publish_Packet(uint8_t *out, const char *topic, const char *payload);
void onenet_Reply(const char *msg_id);
extern uint8_t LED_State;

extern char pending_reply_id[16];
extern uint8_t need_reply;

						
#endif
