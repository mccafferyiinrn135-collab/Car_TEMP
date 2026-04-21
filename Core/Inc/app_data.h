#ifndef APP_DATA_H
#define APP_DATA_H

#include <stdbool.h>
#include <stdint.h>

#include "dev_ds3231.h"

typedef enum {
    APP_ALARM_NONE = 0,
    APP_ALARM_HIGH_TEMP_L1,
    APP_ALARM_HIGH_TEMP_L2,
    APP_ALARM_HIGH_TEMP_L3,
    APP_ALARM_SENSOR_FAULT
} AppAlarmState;

typedef struct {
    float raw_temp_c;
    float filtered_temp_c;
    bool filtered_valid;
    bool fan_on;
    bool buzzer_on;
    bool green_led_on;
    bool red_led_on;
    bool rtc_valid;
    bool sensor_valid;
    bool storage_ready;
    uint8_t sensor_fault_code;
    AppAlarmState alarm_state;
    DS3231_DateTime date_time;
} AppRuntimeData;

void AppData_Init(void);
void AppData_SetSnapshot(const AppRuntimeData *snapshot);
void AppData_GetSnapshot(AppRuntimeData *snapshot);

#endif
