#ifndef DEV_ESP8266_H
#define DEV_ESP8266_H

#include <stdbool.h>
#include <stdint.h>

bool ESP8266_Start(void);
void ESP8266_Clear(void);
bool ESP8266_ConnectWifi(void);
bool ESP8266_OpenTcp(const char *host, uint16_t port);
void ESP8266_CloseTcp(void);
bool ESP8266_SendCmd(const char *cmd, const char *expect, uint32_t timeout_ms);
bool ESP8266_SendData(const uint8_t *data, uint16_t len, uint32_t timeout_ms);
uint8_t *ESP8266_GetIPD(uint32_t timeout_ms);
bool ESP8266_HasConnectionClosed(void);
bool ESP8266_IsReady(void);

#endif
