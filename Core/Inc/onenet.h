#ifndef ONENET_H
#define ONENET_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool temp_valid;
    float temp_c;
    float target_temp_c;
    float hysteresis_c;
    float alarm_high_c;
    float temp_offset_c;
    bool fan_on;
    bool buzzer_on;
    bool sensor_valid;
    bool storage_ready;
    uint8_t alarm_state;
} OneNetTelemetry;

typedef struct {
    bool has_relay_status;
    bool relay_status;
    bool has_relay_auto;
    bool relay_auto;
    bool has_target_temp_c;
    float target_temp_c;
    bool has_hysteresis_c;
    float hysteresis_c;
    bool has_alarm_high_c;
    float alarm_high_c;
    bool has_temp_offset_c;
    float temp_offset_c;
} OneNetConfigUpdate;

bool OneNet_IsConfigured(void);
bool OneNet_DevLink(void);
bool OneNet_Subscribe(void);
bool OneNet_SendPing(void);
bool OneNet_SendTelemetry(const OneNetTelemetry *telemetry);
bool OneNet_ProcessMessage(uint8_t *cmd, OneNetConfigUpdate *update, char *reply_id, uint16_t reply_id_size);
bool OneNet_SendPropertyReply(const char *reply_id, bool success);

#endif
