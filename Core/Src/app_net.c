#include "app_net.h"

#include <string.h>

#include "app_config.h"
#include "app_control.h"
#include "app_data.h"
#include "app_storage.h"
#include "dev_esp8266.h"
#include "onenet.h"

typedef enum {
    APP_NET_STATE_CONFIG = 0,
    APP_NET_STATE_WIFI,
    APP_NET_STATE_TCP,
    APP_NET_STATE_MQTT,
    APP_NET_STATE_SUBSCRIBE,
    APP_NET_STATE_ONLINE,
    APP_NET_STATE_ERROR
} AppNetState;

static AppNetState s_state = APP_NET_STATE_CONFIG;
static uint32_t s_next_retry_ms;
static uint32_t s_last_upload_ms;
static uint32_t s_last_mqtt_rx_ms;
static uint32_t s_last_ping_ms;
static bool s_started;
static bool s_ping_pending;

static void app_net_schedule_retry(uint32_t now_ms)
{
    s_next_retry_ms = now_ms + APP_ONENET_RETRY_DELAY_MS;
}

static float app_net_default_alarm_high(float target_temp_c)
{
    float alarm_high_c = target_temp_c + APP_HIGH_ALARM_OFFSET_C;

    if (alarm_high_c > APP_TARGET_TEMP_MAX_C) {
        alarm_high_c = APP_TARGET_TEMP_MAX_C;
    }

    if (alarm_high_c < APP_TARGET_TEMP_MIN_C) {
        alarm_high_c = APP_TARGET_TEMP_MIN_C;
    }

    return alarm_high_c;
}

static bool app_net_config_present(void)
{
    return (APP_WIFI_SSID[0] != '\0') && (APP_WIFI_PASSWORD[0] != '\0') && OneNet_IsConfigured();
}

static void app_net_reset_session(uint32_t now_ms)
{
    s_last_mqtt_rx_ms = now_ms;
    s_last_ping_ms = 0U;
    s_ping_pending = false;
}

static void app_net_restart_connection(uint32_t now_ms)
{
    ESP8266_CloseTcp();
    ESP8266_Clear();
    s_state = APP_NET_STATE_TCP;
    app_net_schedule_retry(now_ms);
    app_net_reset_session(now_ms);
}

static void app_net_apply_update(const OneNetConfigUpdate *update, const char *reply_id)
{
    bool changed = false;
    bool success = true;

    if (update == NULL) {
        return;
    }

    if (update->has_relay_auto) {
        changed = true;
        success = AppControl_SetRelayOverride(!update->relay_auto, false) && success;
    }

    if (update->has_relay_status) {
        changed = true;
        success = AppControl_SetRelayOverride(true, update->relay_status) && success;
    }

    if (update->has_target_temp_c) {
        changed = true;
        success = AppStorage_SetTargetTemp(update->target_temp_c) && success;
        if (!update->has_alarm_high_c) {
            success = AppStorage_SetAlarmHigh(app_net_default_alarm_high(update->target_temp_c)) && success;
        }
    }

    if (update->has_hysteresis_c) {
        changed = true;
        success = AppStorage_SetHysteresis(update->hysteresis_c) && success;
    }

    if (update->has_alarm_high_c) {
        changed = true;
        success = AppStorage_SetAlarmHigh(update->alarm_high_c) && success;
    }

    if (update->has_temp_offset_c) {
        changed = true;
        success = AppStorage_SetTempOffset(update->temp_offset_c) && success;
    }

    if (changed && success) {
        success = AppStorage_Save();
    }

    if ((reply_id != NULL) && (reply_id[0] != '\0')) {
        (void)OneNet_SendPropertyReply(reply_id, success);
    }
}

static bool app_net_send_snapshot(void)
{
    AppRuntimeData snapshot;
    AppPersistentConfig config;
    OneNetTelemetry telemetry;

    AppData_GetSnapshot(&snapshot);
    (void)AppStorage_GetConfigCopy(&config);

    memset(&telemetry, 0, sizeof(telemetry));
    telemetry.temp_valid = snapshot.sensor_valid && snapshot.filtered_valid;
    telemetry.temp_c = snapshot.filtered_temp_c;
    telemetry.target_temp_c = config.target_temp_c;
    telemetry.hysteresis_c = config.hysteresis_c;
    telemetry.alarm_high_c = config.alarm_high_c;
    telemetry.temp_offset_c = config.temp_offset_c;
    telemetry.fan_on = snapshot.fan_on;
    telemetry.buzzer_on = snapshot.buzzer_on;
    telemetry.sensor_valid = snapshot.sensor_valid;
    telemetry.storage_ready = snapshot.storage_ready;
    telemetry.alarm_state = (uint8_t)snapshot.alarm_state;

    return OneNet_SendTelemetry(&telemetry);
}

static void app_net_process_online(uint32_t now_ms)
{
    uint8_t *data_ptr;
    OneNetConfigUpdate update;
    char reply_id[24];

    if (ESP8266_HasConnectionClosed()) {
        app_net_restart_connection(now_ms);
        return;
    }

    data_ptr = ESP8266_GetIPD(0U);
    if (data_ptr != NULL) {
        s_last_mqtt_rx_ms = now_ms;
        s_ping_pending = false;
        if (OneNet_ProcessMessage(data_ptr, &update, reply_id, sizeof(reply_id))) {
            app_net_apply_update(&update, reply_id);
        }
    }

    if ((now_ms - s_last_mqtt_rx_ms) >= APP_ONENET_RX_TIMEOUT_MS) {
        if (!s_ping_pending) {
            if (OneNet_SendPing()) {
                s_last_ping_ms = now_ms;
                s_ping_pending = true;
            } else {
                app_net_restart_connection(now_ms);
            }
        } else if ((now_ms - s_last_ping_ms) >= APP_ONENET_PING_TIMEOUT_MS) {
            app_net_restart_connection(now_ms);
        }
        return;
    }

    if ((now_ms - s_last_upload_ms) >= APP_ONENET_UPLOAD_PERIOD_MS) {
        if (app_net_send_snapshot()) {
            s_last_upload_ms = now_ms;
        } else {
            app_net_restart_connection(now_ms);
        }
    }
}

bool AppNet_Init(void)
{
    uint32_t now_ms = HAL_GetTick();

    s_state = APP_NET_STATE_CONFIG;
    s_next_retry_ms = 0U;
    s_last_upload_ms = 0U;
    app_net_reset_session(now_ms);
    s_started = ESP8266_Start();

    if (!s_started) {
        s_state = APP_NET_STATE_ERROR;
        return false;
    }

    if (!app_net_config_present()) {
        s_state = APP_NET_STATE_CONFIG;
        return false;
    }

    s_state = APP_NET_STATE_WIFI;
    return true;
}

void AppNet_Process(void)
{
    uint32_t now_ms = HAL_GetTick();

    if (!s_started) {
        return;
    }

    if (!app_net_config_present()) {
        s_state = APP_NET_STATE_CONFIG;
        return;
    }

    if ((s_state != APP_NET_STATE_ONLINE) && (now_ms < s_next_retry_ms)) {
        return;
    }

    switch (s_state) {
    case APP_NET_STATE_CONFIG:
        s_state = APP_NET_STATE_WIFI;
        break;

    case APP_NET_STATE_WIFI:
        if (ESP8266_ConnectWifi()) {
            ESP8266_Clear();
            s_state = APP_NET_STATE_TCP;
        } else {
            app_net_schedule_retry(now_ms);
        }
        break;

    case APP_NET_STATE_TCP:
        if (ESP8266_OpenTcp(APP_ONENET_HOST, APP_ONENET_PORT)) {
            ESP8266_Clear();
            s_state = APP_NET_STATE_MQTT;
        } else {
            app_net_schedule_retry(now_ms);
        }
        break;

    case APP_NET_STATE_MQTT:
        if (OneNet_DevLink()) {
            ESP8266_Clear();
            app_net_reset_session(now_ms);
            s_state = APP_NET_STATE_SUBSCRIBE;
        } else {
            app_net_restart_connection(now_ms);
        }
        break;

    case APP_NET_STATE_SUBSCRIBE:
        if (OneNet_Subscribe()) {
            ESP8266_Clear();
            s_last_upload_ms = 0U;
            app_net_reset_session(now_ms);
            s_state = APP_NET_STATE_ONLINE;
        } else {
            app_net_restart_connection(now_ms);
        }
        break;

    case APP_NET_STATE_ONLINE:
        app_net_process_online(now_ms);
        break;

    case APP_NET_STATE_ERROR:
    default:
        break;
    }
}

const char *AppNet_GetStateText(void)
{
    switch (s_state) {
    case APP_NET_STATE_WIFI:
        return "WIFI";
    case APP_NET_STATE_TCP:
        return "TCP";
    case APP_NET_STATE_MQTT:
        return "MQTT";
    case APP_NET_STATE_SUBSCRIBE:
        return "SUB";
    case APP_NET_STATE_ONLINE:
        return "ON";
    case APP_NET_STATE_ERROR:
        return "ERR";
    case APP_NET_STATE_CONFIG:
    default:
        return "CFG?";
    }
}
