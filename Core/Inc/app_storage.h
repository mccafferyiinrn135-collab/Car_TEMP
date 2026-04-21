#ifndef APP_STORAGE_H
#define APP_STORAGE_H

#include <stdbool.h>
#include <stdint.h>

typedef __packed struct {
    uint16_t magic;
    uint8_t version;
    uint8_t length;
    float target_temp_c;
    float hysteresis_c;
    float alarm_high_c;
    float temp_offset_c;
    uint16_t crc16;
} AppPersistentConfig;

bool AppStorage_Init(void);
bool AppStorage_IsReady(void);
bool AppStorage_Save(void);
bool AppStorage_GetConfigCopy(AppPersistentConfig *config);
bool AppStorage_SetTargetTemp(float value);
bool AppStorage_SetHysteresis(float value);
bool AppStorage_SetAlarmHigh(float value);
bool AppStorage_SetTempOffset(float value);
const AppPersistentConfig *AppStorage_GetConfig(void);

#endif
