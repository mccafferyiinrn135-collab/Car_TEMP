#include "dev_esp8266.h"

#include <stdio.h>
#include <string.h>

#include "app_config.h"
#include "cmsis_os2.h"
#include "usart.h"

static volatile bool s_rx_ready;
static bool s_started;
static uint16_t s_rx_length;
static uint8_t s_rx_buffer[APP_WIFI_RX_BUFFER_SIZE];
static uint8_t s_rx_dma_buffer[APP_WIFI_RX_BUFFER_SIZE];
static char s_last_status[12] = "IDLE";

static void esp8266_set_last_status(const char *status)
{
    if (status == NULL) {
        return;
    }

    strncpy(s_last_status, status, sizeof(s_last_status) - 1U);
    s_last_status[sizeof(s_last_status) - 1U] = '\0';
}

static void esp8266_delay_ms(uint32_t delay_ms)
{
    if (delay_ms == 0U) {
        return;
    }

    if (osKernelGetState() == osKernelRunning) {
        osDelay(delay_ms);
    } else {
        HAL_Delay(delay_ms);
    }
}

static uint32_t esp8266_get_tick(void)
{
    return HAL_GetTick();
}

static void esp8266_lock_buffer(void)
{
    __disable_irq();
}

static void esp8266_unlock_buffer(void)
{
    __enable_irq();
}

static bool esp8266_start_receive(void)
{
    return HAL_UARTEx_ReceiveToIdle_IT(&huart2, s_rx_dma_buffer, sizeof(s_rx_dma_buffer) - 1U) == HAL_OK;
}

static bool esp8266_wait_match(const char *expect, uint32_t timeout_ms)
{
    uint32_t start_tick = esp8266_get_tick();

    if (expect == NULL) {
        return false;
    }

    do {
        if (s_rx_ready) {
            const char *buffer = (const char *)s_rx_buffer;

            if (strstr(buffer, expect) != NULL) {
                if (strcmp(expect, ">") == 0) {
                    esp8266_set_last_status("PROMPT");
                } else if (strcmp(expect, "SEND OK") == 0) {
                    esp8266_set_last_status("SENDOK");
                } else {
                    esp8266_set_last_status("MATCH");
                }
                return true;
            }

            if (strstr(buffer, "ERROR") != NULL) {
                esp8266_set_last_status("ERROR");
                return false;
            }

            if (strstr(buffer, "FAIL") != NULL) {
                esp8266_set_last_status("FAIL");
                return false;
            }

            if (strstr(buffer, "busy") != NULL) {
                esp8266_set_last_status("BUSY");
                return false;
            }

            if (strstr(buffer, "CLOSED") != NULL) {
                esp8266_set_last_status("CLOSED");
                return false;
            }
        }

        esp8266_delay_ms(5U);
    } while ((esp8266_get_tick() - start_tick) < timeout_ms);

    esp8266_set_last_status("TIMEOUT");
    return false;
}

bool ESP8266_Start(void)
{
    ESP8266_Clear();
    s_started = esp8266_start_receive();
    return s_started;
}

bool ESP8266_IsReady(void)
{
    return s_started;
}

void ESP8266_Clear(void)
{
    esp8266_lock_buffer();
    s_rx_length = 0U;
    memset(s_rx_buffer, 0, sizeof(s_rx_buffer));
    memset(s_rx_dma_buffer, 0, sizeof(s_rx_dma_buffer));
    s_rx_ready = false;
    esp8266_unlock_buffer();
}

bool ESP8266_SendCmd(const char *cmd, const char *expect, uint32_t timeout_ms)
{
    if ((!s_started) || (cmd == NULL) || (expect == NULL)) {
        esp8266_set_last_status("BADARG");
        return false;
    }

    ESP8266_Clear();

    if (HAL_UART_Transmit(&huart2, (uint8_t *)cmd, (uint16_t)strlen(cmd), APP_UART_TIMEOUT_MS) != HAL_OK) {
        esp8266_set_last_status("UARTTX");
        return false;
    }

    return esp8266_wait_match(expect, timeout_ms);
}

bool ESP8266_SendData(const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    char cmd_buf[32];

    if ((!s_started) || (data == NULL) || (len == 0U)) {
        esp8266_set_last_status("BADARG");
        return false;
    }

    (void)snprintf(cmd_buf, sizeof(cmd_buf), "AT+CIPSEND=%u\r\n", len);
    if (!ESP8266_SendCmd(cmd_buf, ">", timeout_ms)) {
        return false;
    }

    if (HAL_UART_Transmit(&huart2, (uint8_t *)data, len, APP_UART_TIMEOUT_MS) != HAL_OK) {
        esp8266_set_last_status("DATA_TX");
        return false;
    }

    return esp8266_wait_match("SEND OK", timeout_ms);
}

bool ESP8266_ConnectWifi(void)
{
    char join_cmd[160];

    if ((APP_WIFI_SSID[0] == '\0') || (APP_WIFI_PASSWORD[0] == '\0')) {
        return false;
    }

    if (!ESP8266_SendCmd("AT\r\n", "OK", APP_WIFI_CMD_TIMEOUT_MS)) {
        return false;
    }

    (void)ESP8266_SendCmd("ATE0\r\n", "OK", APP_WIFI_CMD_TIMEOUT_MS);

    if (!ESP8266_SendCmd("AT+CWMODE=1\r\n", "OK", APP_WIFI_CMD_TIMEOUT_MS)) {
        return false;
    }

    if (!ESP8266_SendCmd("AT+CWDHCP=1,1\r\n", "OK", APP_WIFI_CMD_TIMEOUT_MS)) {
        return false;
    }

    if (!ESP8266_SendCmd("AT+CIPMUX=0\r\n", "OK", APP_WIFI_CMD_TIMEOUT_MS)) {
        return false;
    }

    (void)snprintf(join_cmd, sizeof(join_cmd), "AT+CWJAP=\"%s\",\"%s\"\r\n", APP_WIFI_SSID, APP_WIFI_PASSWORD);
    return ESP8266_SendCmd(join_cmd, "GOT IP", APP_WIFI_JOIN_TIMEOUT_MS);
}

bool ESP8266_OpenTcp(const char *host, uint16_t port)
{
    char cmd_buf[96];

    if ((host == NULL) || (host[0] == '\0')) {
        return false;
    }

    ESP8266_CloseTcp();
    (void)snprintf(cmd_buf, sizeof(cmd_buf), "AT+CIPSTART=\"TCP\",\"%s\",%u\r\n", host, port);
    return ESP8266_SendCmd(cmd_buf, "CONNECT", APP_WIFI_CMD_TIMEOUT_MS);
}

void ESP8266_CloseTcp(void)
{
    if (!s_started) {
        return;
    }

    (void)ESP8266_SendCmd("AT+CIPCLOSE\r\n", "OK", 500U);
}

uint8_t *ESP8266_GetIPD(uint32_t timeout_ms)
{
    uint32_t start_tick = esp8266_get_tick();

    do {
        if (s_rx_ready) {
            char *ipd_ptr = strstr((char *)s_rx_buffer, "+IPD,");
            if (ipd_ptr == NULL) {
                ipd_ptr = strstr((char *)s_rx_buffer, "IPD,");
            }

            if (ipd_ptr != NULL) {
                ipd_ptr = strchr(ipd_ptr, ':');
                if (ipd_ptr != NULL) {
                    return (uint8_t *)(ipd_ptr + 1);
                }
            }
        }

        if (timeout_ms == 0U) {
            break;
        }

        esp8266_delay_ms(5U);
    } while ((esp8266_get_tick() - start_tick) < timeout_ms);

    return NULL;
}

bool ESP8266_HasConnectionClosed(void)
{
    const char *buffer;

    if (!s_rx_ready) {
        return false;
    }

    buffer = (const char *)s_rx_buffer;
    return (strstr(buffer, "CLOSED") != NULL) || (strstr(buffer, "WIFI DISCONNECT") != NULL);
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    uint16_t copy_len;
    uint16_t free_len;

    if ((huart != &huart2) || (!s_started)) {
        return;
    }

    esp8266_lock_buffer();
    copy_len = Size;
    free_len = (uint16_t)(sizeof(s_rx_buffer) - 1U - s_rx_length);
    if (copy_len > free_len) {
        copy_len = free_len;
    }
    if (copy_len > 0U) {
        memcpy(&s_rx_buffer[s_rx_length], s_rx_dma_buffer, copy_len);
        s_rx_length += copy_len;
    }
    s_rx_buffer[s_rx_length] = '\0';
    s_rx_ready = (s_rx_length > 0U);
    esp8266_unlock_buffer();

    (void)esp8266_start_receive();
}
