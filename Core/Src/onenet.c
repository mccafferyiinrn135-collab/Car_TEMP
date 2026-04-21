#include "onenet.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app_config.h"
#include "base64.h"
#include "cJSON.h"
#include "dev_esp8266.h"
#include "hmac_sha1.h"
#include "mqttkit.h"

static bool onenet_add_number_property(cJSON *params, const char *name, double value)
{
    cJSON *property_obj;

    if ((params == NULL) || (name == NULL)) {
        return false;
    }

    property_obj = cJSON_CreateObject();
    if (property_obj == NULL) {
        return false;
    }

    cJSON_AddItemToObject(property_obj, "value", cJSON_CreateNumber(value));
    cJSON_AddItemToObject(params, name, property_obj);
    return true;
}

static bool onenet_add_bool_property(cJSON *params, const char *name, bool value)
{
    cJSON *property_obj;

    if ((params == NULL) || (name == NULL)) {
        return false;
    }

    property_obj = cJSON_CreateObject();
    if (property_obj == NULL) {
        return false;
    }

    cJSON_AddItemToObject(property_obj, "value", cJSON_CreateBool(value ? 1 : 0));
    cJSON_AddItemToObject(params, name, property_obj);
    return true;
}

static cJSON *onenet_get_value_item(cJSON *item)
{
    cJSON *value_item;

    if (item == NULL) {
        return NULL;
    }

    if ((item->type & 0xFF) == cJSON_Object) {
        value_item = cJSON_GetObjectItem(item, "value");
        if (value_item != NULL) {
            return value_item;
        }
    }

    return item;
}

static bool onenet_get_float(cJSON *params, const char *name, float *value)
{
    cJSON *item = onenet_get_value_item(cJSON_GetObjectItem(params, name));

    if ((item == NULL) || (value == NULL)) {
        return false;
    }

    if ((item->type & 0xFF) == cJSON_Number) {
        *value = (float)item->valuedouble;
        return true;
    }

    return false;
}

static bool onenet_get_float_alias(cJSON *params, const char *primary_name, const char *alias_name, float *value)
{
    if (onenet_get_float(params, primary_name, value)) {
        return true;
    }

    if ((alias_name != NULL) && (alias_name[0] != '\0')) {
        return onenet_get_float(params, alias_name, value);
    }

    return false;
}

static bool onenet_get_float_alias3(cJSON *params,
                                    const char *name_a,
                                    const char *name_b,
                                    const char *name_c,
                                    float *value)
{
    if (onenet_get_float(params, name_a, value)) {
        return true;
    }

    if ((name_b != NULL) && (name_b[0] != '\0') && onenet_get_float(params, name_b, value)) {
        return true;
    }

    if ((name_c != NULL) && (name_c[0] != '\0') && onenet_get_float(params, name_c, value)) {
        return true;
    }

    return false;
}

static bool onenet_get_bool(cJSON *params, const char *name, bool *value)
{
    cJSON *item = onenet_get_value_item(cJSON_GetObjectItem(params, name));

    if ((item == NULL) || (value == NULL)) {
        return false;
    }

    switch (item->type & 0xFF) {
    case cJSON_True:
        *value = true;
        return true;
    case cJSON_False:
        *value = false;
        return true;
    case cJSON_Number:
        *value = (item->valueint != 0);
        return true;
    case cJSON_String:
        if (item->valuestring == NULL) {
            return false;
        }
        if ((strcmp(item->valuestring, "true") == 0) || (strcmp(item->valuestring, "1") == 0)) {
            *value = true;
            return true;
        }
        if ((strcmp(item->valuestring, "false") == 0) || (strcmp(item->valuestring, "0") == 0)) {
            *value = false;
            return true;
        }
        break;
    default:
        break;
    }

    return false;
}

static bool onenet_get_bool_alias3(cJSON *params,
                                   const char *name_a,
                                   const char *name_b,
                                   const char *name_c,
                                   bool *value)
{
    if (onenet_get_bool(params, name_a, value)) {
        return true;
    }

    if ((name_b != NULL) && (name_b[0] != '\0') && onenet_get_bool(params, name_b, value)) {
        return true;
    }

    if ((name_c != NULL) && (name_c[0] != '\0') && onenet_get_bool(params, name_c, value)) {
        return true;
    }

    return false;
}

static unsigned char onenet_url_encode(char *sign)
{
    char sign_copy[64];
    unsigned char i = 0U;
    unsigned char j = 0U;
    unsigned char sign_len;

    if (sign == NULL) {
        return 1U;
    }

    sign_len = (unsigned char)strlen(sign);
    if (sign_len >= sizeof(sign_copy)) {
        return 1U;
    }

    memset(sign_copy, 0, sizeof(sign_copy));
    memcpy(sign_copy, sign, sign_len);
    memset(sign, 0, sign_len + 1U);

    for (i = 0U, j = 0U; i < sign_len; i++) {
        switch (sign_copy[i]) {
        case '+':
            strcat(sign + j, "%2B");
            j += 3U;
            break;
        case ' ':
            strcat(sign + j, "%20");
            j += 3U;
            break;
        case '/':
            strcat(sign + j, "%2F");
            j += 3U;
            break;
        case '?':
            strcat(sign + j, "%3F");
            j += 3U;
            break;
        case '%':
            strcat(sign + j, "%25");
            j += 3U;
            break;
        case '#':
            strcat(sign + j, "%23");
            j += 3U;
            break;
        case '&':
            strcat(sign + j, "%26");
            j += 3U;
            break;
        case '=':
            strcat(sign + j, "%3D");
            j += 3U;
            break;
        default:
            sign[j++] = sign_copy[i];
            break;
        }
    }

    sign[j] = '\0';
    return 0U;
}

static bool onenet_make_authorization(char *authorization_buf, uint16_t authorization_buf_len)
{
    if ((APP_ONENET_AUTH_TOKEN_OVERRIDE[0] != '\0')) {
        if ((authorization_buf == NULL) || (authorization_buf_len <= strlen(APP_ONENET_AUTH_TOKEN_OVERRIDE))) {
            return false;
        }

        (void)snprintf(authorization_buf, authorization_buf_len, "%s", APP_ONENET_AUTH_TOKEN_OVERRIDE);
        return true;
    }

    if (authorization_buf == NULL) {
        return false;
    }
    char sign_buf[64];
    unsigned char hmac_sha1_buf[20];
    unsigned char hmac_key[64];
    size_t hmac_key_len = 0U;
    size_t sign_len = 0U;
    char string_for_signature[96];

    if ((authorization_buf == NULL) || (authorization_buf_len < 120U) || !OneNet_IsConfigured()) {
        return false;
    }

    memset(hmac_key, 0, sizeof(hmac_key));
#if APP_ONENET_ACCESS_KEY_IS_BASE64 != 0U
    if (BASE64_Decode(hmac_key,
                      sizeof(hmac_key),
                      &hmac_key_len,
                      (const unsigned char *)APP_ONENET_ACCESS_KEY,
                      strlen(APP_ONENET_ACCESS_KEY)) != 0) {
        return false;
    }
#else
    hmac_key_len = strlen(APP_ONENET_ACCESS_KEY);
    if ((hmac_key_len == 0U) || (hmac_key_len >= sizeof(hmac_key))) {
        return false;
    }
    memcpy(hmac_key, APP_ONENET_ACCESS_KEY, hmac_key_len);
#endif

    memset(string_for_signature, 0, sizeof(string_for_signature));
    (void)snprintf(string_for_signature,
                   sizeof(string_for_signature),
                   "%u\nsha1\nproducts/%s/devices/%s\n%s",
                   APP_ONENET_AUTH_EXPIRES,
                   APP_ONENET_PRODUCT_ID,
                   APP_ONENET_DEVICE_NAME,
                   APP_ONENET_AUTH_VERSION);

    hmac_sha1(hmac_key,
              (int)hmac_key_len,
              (unsigned char *)string_for_signature,
              (int)strlen(string_for_signature),
              hmac_sha1_buf);

    memset(sign_buf, 0, sizeof(sign_buf));
    if (BASE64_Encode((unsigned char *)sign_buf,
                      sizeof(sign_buf),
                      &sign_len,
                      hmac_sha1_buf,
                      sizeof(hmac_sha1_buf)) != 0) {
        return false;
    }

    if (onenet_url_encode(sign_buf) != 0U) {
        return false;
    }

    (void)snprintf(authorization_buf,
                   authorization_buf_len,
                   "version=%s&res=products%%2F%s%%2Fdevices%%2F%s&et=%u&method=sha1&sign=%s",
                   APP_ONENET_AUTH_VERSION,
                   APP_ONENET_PRODUCT_ID,
                   APP_ONENET_DEVICE_NAME,
                   APP_ONENET_AUTH_EXPIRES,
                   sign_buf);

    return true;
}

static bool onenet_send_publish(const char *topic, const char *payload)
{
    MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0U, 0U, 0U};
    bool result = false;

    if ((topic == NULL) || (payload == NULL)) {
        return false;
    }

    if (MQTT_PacketPublish(MQTT_PUBLISH_ID,
                           (const int8 *)topic,
                           (const int8 *)payload,
                           (uint32)strlen(payload),
                           MQTT_QOS_LEVEL0,
                           0,
                           1,
                           &mqtt_packet) == 0U) {
        result = ESP8266_SendData(mqtt_packet._data, (uint16_t)mqtt_packet._len, APP_WIFI_CMD_TIMEOUT_MS);
        MQTT_DeleteBuffer(&mqtt_packet);
    }

    return result;
}

static void onenet_init_static_packet(MQTT_PACKET_STRUCTURE *mqtt_packet, uint8_t *buffer, uint32_t size)
{
    if ((mqtt_packet == NULL) || (buffer == NULL) || (size == 0U)) {
        return;
    }

    mqtt_packet->_data = buffer;
    mqtt_packet->_len = 0U;
    mqtt_packet->_size = size;
    mqtt_packet->_memFlag = 0U;
}

bool OneNet_IsConfigured(void)
{
    return (APP_ONENET_PRODUCT_ID[0] != '\0') && (APP_ONENET_DEVICE_NAME[0] != '\0') &&
           (APP_ONENET_ACCESS_KEY[0] != '\0');
}

bool OneNet_DevLink(void)
{
    MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0U, 0U, 0U};
    uint8_t *data_ptr;
    char authorization_buf[176];
    bool status = false;
    uint8_t connack_code = 0xFFU;

    if (!onenet_make_authorization(authorization_buf, sizeof(authorization_buf))) {
        return false;
    }

    if (MQTT_PacketConnect((const int8 *)APP_ONENET_PRODUCT_ID,
                           (const int8 *)authorization_buf,
                           (const int8 *)APP_ONENET_DEVICE_NAME,
                           APP_ONENET_KEEP_ALIVE_S,
                           1,
                           MQTT_QOS_LEVEL0,
                           NULL,
                           NULL,
                           0,
                           &mqtt_packet) != 0U) {
        return false;
    }

    if (ESP8266_SendData(mqtt_packet._data, (uint16_t)mqtt_packet._len, APP_WIFI_CMD_TIMEOUT_MS)) {
        data_ptr = ESP8266_GetIPD(APP_WIFI_CMD_TIMEOUT_MS);
        if ((data_ptr != NULL) && (MQTT_UnPacketRecv(data_ptr) == MQTT_PKT_CONNACK)) {
            connack_code = MQTT_UnPacketConnectAck(data_ptr);
            if (connack_code == 0U) {
                status = true;
            }
        }
    }

    MQTT_DeleteBuffer(&mqtt_packet);
    return status;
}

bool OneNet_Subscribe(void)
{
    MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0U, 0U, 0U};
    char topic_buf[80];
    const int8 *topics[1];

    (void)snprintf(topic_buf,
                   sizeof(topic_buf),
                   "$sys/%s/%s/thing/property/set",
                   APP_ONENET_PRODUCT_ID,
                   APP_ONENET_DEVICE_NAME);
    topics[0] = (const int8 *)topic_buf;

    if (MQTT_PacketSubscribe(MQTT_SUBSCRIBE_ID, MQTT_QOS_LEVEL0, topics, 1U, &mqtt_packet) != 0U) {
        return false;
    }

    if (!ESP8266_SendData(mqtt_packet._data, (uint16_t)mqtt_packet._len, APP_WIFI_CMD_TIMEOUT_MS)) {
        MQTT_DeleteBuffer(&mqtt_packet);
        return false;
    }

    MQTT_DeleteBuffer(&mqtt_packet);
    return true;
}

bool OneNet_SendPing(void)
{
    MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0U, 0U, 0U};
    bool status = false;

    if (MQTT_PacketPing(&mqtt_packet) != 0U) {
        return false;
    }

    status = ESP8266_SendData(mqtt_packet._data, (uint16_t)mqtt_packet._len, APP_WIFI_CMD_TIMEOUT_MS);
    MQTT_DeleteBuffer(&mqtt_packet);
    return status;
}

bool OneNet_SendTelemetry(const OneNetTelemetry *telemetry)
{
    uint8_t packet_buf[256];
    MQTT_PACKET_STRUCTURE mqtt_packet;
    char topic_buf[80];
    char body[160];
    size_t body_len = 0U;
    int body_written;
    bool status = false;

    if (telemetry == NULL) {
        return false;
    }

    (void)snprintf(topic_buf,
                   sizeof(topic_buf),
                   "$sys/%s/%s/thing/property/post",
                   APP_ONENET_PRODUCT_ID,
                   APP_ONENET_DEVICE_NAME);

    body_written = snprintf(body,
                            sizeof(body),
                            "{\"id\":\"123\",\"version\":\"1.0\",\"params\":{\"Status\":{\"value\":%s},\"Status1\":{\"value\":%s},\"temp\":{\"value\":%.1f},\"Threshold\":{\"value\":%.1f}}}",
                            telemetry->fan_on ? "true" : "false",
                            telemetry->buzzer_on ? "true" : "false",
                            telemetry->temp_valid ? telemetry->temp_c : 0.0f,
                            telemetry->target_temp_c);
    if ((body_written <= 0) || ((size_t)body_written >= sizeof(body))) {
        return false;
    }
    body_len = (size_t)body_written;

    onenet_init_static_packet(&mqtt_packet, packet_buf, sizeof(packet_buf));
    if (MQTT_PacketPublish(MQTT_PUBLISH_ID,
                           (const int8 *)topic_buf,
                           (const int8 *)body,
                           (uint32)body_len,
                           MQTT_QOS_LEVEL1,
                           0,
                           1,
                           &mqtt_packet) != 0U) {
        return false;
    }

    status = ESP8266_SendData(mqtt_packet._data, (uint16_t)mqtt_packet._len, APP_WIFI_CMD_TIMEOUT_MS);
    MQTT_DeleteBuffer(&mqtt_packet);
    return status;
}

bool OneNet_ProcessMessage(uint8_t *cmd, OneNetConfigUpdate *update, char *reply_id, uint16_t reply_id_size)
{
    MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0U, 0U, 0U};
    char *payload = NULL;
    char *topic = NULL;
    uint16_t topic_len = 0U;
    uint16_t payload_len = 0U;
    uint8_t qos = 0U;
    uint16_t pkt_id = 0U;
    uint8_t packet_type;
    cJSON *root = NULL;
    cJSON *params = NULL;
    cJSON *id_item = NULL;
    bool should_reply = false;

    if (update != NULL) {
        memset(update, 0, sizeof(*update));
    }
    if ((reply_id != NULL) && (reply_id_size > 0U)) {
        reply_id[0] = '\0';
    }
    if (cmd == NULL) {
        return false;
    }

    packet_type = MQTT_UnPacketRecv(cmd);
    if (packet_type != MQTT_PKT_PUBLISH) {
        if (packet_type == MQTT_PKT_SUBACK) {
            (void)MQTT_UnPacketSubscribe(cmd);
        } else if (packet_type == MQTT_PKT_PUBACK) {
            (void)MQTT_UnPacketPublishAck(cmd);
        }
        ESP8266_Clear();
        return false;
    }

    if (MQTT_UnPacketPublish(cmd, (int8 **)&topic, &topic_len, (int8 **)&payload, &payload_len, &qos, &pkt_id) != 0U) {
        ESP8266_Clear();
        return false;
    }

    if ((topic != NULL) && (strstr(topic, "thing/property/set") != NULL)) {
        root = cJSON_Parse(payload);
        if (root != NULL) {
            params = cJSON_GetObjectItem(root, "params");
            if ((params != NULL) && ((params->type & 0xFF) == cJSON_Object)) {
                should_reply = true;
                if (update != NULL) {
                    update->has_relay_status =
                        onenet_get_bool_alias3(params, "Status", "status", "relay_status", &update->relay_status);
                    update->has_relay_auto =
                        onenet_get_bool_alias3(params, "RelayAuto", "relay_auto", "auto", &update->relay_auto);
                    update->has_target_temp_c = onenet_get_float_alias3(params,
                                                                        "Threshold",
                                                                        "threshold",
                                                                        "target_temp_c",
                                                                        &update->target_temp_c);
                    update->has_hysteresis_c =
                        onenet_get_float_alias(params, "hysteresis_c", "hysteresis", &update->hysteresis_c);
                    update->has_alarm_high_c =
                        onenet_get_float_alias(params, "alarm_high_c", "alarm_high", &update->alarm_high_c);
                    update->has_temp_offset_c =
                        onenet_get_float_alias(params, "temp_offset_c", "temp_offset", &update->temp_offset_c);
                }
            }

            id_item = cJSON_GetObjectItem(root, "id");
            if ((id_item != NULL) && (reply_id != NULL) && (reply_id_size > 0U)) {
                if (((id_item->type & 0xFF) == cJSON_String) && (id_item->valuestring != NULL)) {
                    (void)snprintf(reply_id, reply_id_size, "%s", id_item->valuestring);
                } else if ((id_item->type & 0xFF) == cJSON_Number) {
                    (void)snprintf(reply_id, reply_id_size, "%d", id_item->valueint);
                }
            }
        }
    }

    switch (qos) {
    case 1U:
        if (MQTT_PacketPublishAck(pkt_id, &mqtt_packet) == 0U) {
            (void)ESP8266_SendData(mqtt_packet._data, (uint16_t)mqtt_packet._len, APP_WIFI_CMD_TIMEOUT_MS);
            MQTT_DeleteBuffer(&mqtt_packet);
        }
        break;
    case 2U:
        if (MQTT_PacketPublishRec(pkt_id, &mqtt_packet) == 0U) {
            (void)ESP8266_SendData(mqtt_packet._data, (uint16_t)mqtt_packet._len, APP_WIFI_CMD_TIMEOUT_MS);
            MQTT_DeleteBuffer(&mqtt_packet);
        }
        break;
    default:
        break;
    }

    if (root != NULL) {
        cJSON_Delete(root);
    }
    if (topic != NULL) {
        MQTT_FreeBuffer(topic);
    }
    if (payload != NULL) {
        MQTT_FreeBuffer(payload);
    }

    ESP8266_Clear();
    return should_reply;
}

bool OneNet_SendPropertyReply(const char *reply_id, bool success)
{
    char topic_buf[88];
    char payload_buf[96];

    if ((reply_id == NULL) || (reply_id[0] == '\0')) {
        return false;
    }

    (void)snprintf(topic_buf,
                   sizeof(topic_buf),
                   "$sys/%s/%s/thing/property/set_reply",
                   APP_ONENET_PRODUCT_ID,
                   APP_ONENET_DEVICE_NAME);
    (void)snprintf(payload_buf,
                   sizeof(payload_buf),
                   "{\"id\":\"%s\",\"code\":%u,\"msg\":\"%s\"}",
                   reply_id,
                   success ? 200U : 400U,
                   success ? "success" : "failed");

    return onenet_send_publish(topic_buf, payload_buf);
}
