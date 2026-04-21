#include "app_storage.h"

#include <stddef.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "app_config.h"
#include "dev_at24c02.h"

#define APP_STORAGE_MAGIC   0x5443U
#define APP_STORAGE_VERSION 2U

static AppPersistentConfig s_config;
static bool s_storage_ready;

static void app_storage_enter_critical(void)
{
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        taskENTER_CRITICAL();
    }
}

static void app_storage_exit_critical(void)
{
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        taskEXIT_CRITICAL();
    }
}

static bool app_storage_target_valid(float value)
{
    return (value >= APP_TARGET_TEMP_MIN_C) && (value <= APP_TARGET_TEMP_MAX_C);
}

static bool app_storage_hysteresis_valid(float value)
{
    return (value >= APP_HYSTERESIS_MIN_C) && (value <= APP_HYSTERESIS_MAX_C);
}

static bool app_storage_offset_valid(float value)
{
    return (value >= APP_TEMP_OFFSET_MIN_C) && (value <= APP_TEMP_OFFSET_MAX_C);
}

static bool app_storage_alarm_high_valid(float value)
{
    return (value >= APP_TARGET_TEMP_MIN_C) && (value <= APP_TARGET_TEMP_MAX_C);
}

static float app_storage_default_alarm_high(float target_temp_c)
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

static uint16_t app_storage_crc16(const uint8_t *data, uint16_t length)
{
    uint16_t crc = 0xFFFFU;
    uint16_t idx;
    uint8_t bit;

    for (idx = 0U; idx < length; idx++) {
        crc ^= (uint16_t)(data[idx] << 8U);
        for (bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x8000U) != 0U) {
                crc = (uint16_t)((crc << 1U) ^ 0x1021U);
            } else {
                crc <<= 1U;
            }
        }
    }

    return crc;
}

static void app_storage_load_defaults(void)
{
    memset(&s_config, 0, sizeof(s_config));
    s_config.magic = APP_STORAGE_MAGIC;
    s_config.version = APP_STORAGE_VERSION;
    s_config.length = (uint8_t)sizeof(s_config);
    s_config.target_temp_c = APP_DEFAULT_TARGET_TEMP_C;
    s_config.hysteresis_c = APP_DEFAULT_HYSTERESIS_C;
    s_config.alarm_high_c = app_storage_default_alarm_high(s_config.target_temp_c);
    s_config.temp_offset_c = APP_DEFAULT_TEMP_OFFSET_C;
    s_config.crc16 = app_storage_crc16((const uint8_t *)&s_config, (uint16_t)(offsetof(AppPersistentConfig, crc16)));
}

bool AppStorage_Init(void)
{
    AppPersistentConfig stored;
    uint16_t crc;

    app_storage_load_defaults();

    if (!AT24C02_IsReady()) {
        s_storage_ready = false;
        return false;
    }

    s_storage_ready = true;

    if (AT24C02_Read(0U, (uint8_t *)&stored, sizeof(stored)) != HAL_OK) {
        return false;
    }

    crc = app_storage_crc16((const uint8_t *)&stored, (uint16_t)(offsetof(AppPersistentConfig, crc16)));
    if ((stored.magic == APP_STORAGE_MAGIC) && (stored.length == (uint8_t)sizeof(stored)) && (stored.crc16 == crc)) {
        if (stored.version == APP_STORAGE_VERSION) {
            s_config = stored;
            return true;
        }

        if (stored.version == 1U) {
            s_config = stored;
            s_config.version = APP_STORAGE_VERSION;
            if (!app_storage_alarm_high_valid(s_config.alarm_high_c) ||
                (s_config.alarm_high_c == 45.0f && s_config.target_temp_c != APP_DEFAULT_TARGET_TEMP_C)) {
                s_config.alarm_high_c = app_storage_default_alarm_high(s_config.target_temp_c);
            }
            return AppStorage_Save();
        }
    }

    return AppStorage_Save();
}

bool AppStorage_IsReady(void)
{
    return s_storage_ready;
}

bool AppStorage_Save(void)
{
    if (!s_storage_ready) {
        return false;
    }

    app_storage_enter_critical();
    s_config.magic = APP_STORAGE_MAGIC;
    s_config.version = APP_STORAGE_VERSION;
    s_config.length = (uint8_t)sizeof(s_config);
    s_config.crc16 = app_storage_crc16((const uint8_t *)&s_config, (uint16_t)(offsetof(AppPersistentConfig, crc16)));
    if (AT24C02_Write(0U, (const uint8_t *)&s_config, sizeof(s_config)) != HAL_OK) {
        app_storage_exit_critical();
        return false;
    }
    app_storage_exit_critical();
    return true;
}

bool AppStorage_GetConfigCopy(AppPersistentConfig *config)
{
    if (config == NULL) {
        return false;
    }

    app_storage_enter_critical();
    *config = s_config;
    app_storage_exit_critical();
    return true;
}

bool AppStorage_SetTargetTemp(float value)
{
    if (!app_storage_target_valid(value)) {
        return false;
    }

    app_storage_enter_critical();
    s_config.target_temp_c = value;
    app_storage_exit_critical();
    return true;
}

bool AppStorage_SetHysteresis(float value)
{
    if (!app_storage_hysteresis_valid(value)) {
        return false;
    }

    app_storage_enter_critical();
    s_config.hysteresis_c = value;
    app_storage_exit_critical();
    return true;
}

bool AppStorage_SetAlarmHigh(float value)
{
    if (!app_storage_alarm_high_valid(value)) {
        return false;
    }

    app_storage_enter_critical();
    s_config.alarm_high_c = value;
    app_storage_exit_critical();
    return true;
}

bool AppStorage_SetTempOffset(float value)
{
    if (!app_storage_offset_valid(value)) {
        return false;
    }

    app_storage_enter_critical();
    s_config.temp_offset_c = value;
    app_storage_exit_critical();
    return true;
}

const AppPersistentConfig *AppStorage_GetConfig(void)
{
    return &s_config;
}
