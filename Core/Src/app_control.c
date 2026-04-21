#include "app_control.h"

#include <string.h>

#include "algo_temp_filter.h"
#include "app_config.h"
#include "app_data.h"
#include "app_storage.h"
#include "bsp_gpio.h"
#include "bsp_i2c.h"
#include "bsp_spi.h"
#include "dev_ds3231.h"
#include "dev_max31865.h"

static AppRuntimeData s_runtime;
static bool s_initialized;
static bool s_fan_on;
static bool s_relay_override_enabled;
static bool s_relay_override_on;
static uint32_t s_last_rtc_update_ms;
static AlgoTempFilter s_temp_filter;
static AppAlarmState s_temp_alarm_state;

static bool app_blink(uint32_t now_ms, uint32_t period_ms)
{
    return ((now_ms / period_ms) & 0x01U) != 0U;
}

static AppAlarmState app_get_temp_alarm_state(float temp_c, float alarm_high_threshold)
{
    const float level2_threshold = alarm_high_threshold + APP_ALARM_LEVEL2_OFFSET_C;
    const float level3_threshold = alarm_high_threshold + APP_ALARM_LEVEL3_OFFSET_C;

    if (temp_c >= level3_threshold) {
        return APP_ALARM_HIGH_TEMP_L3;
    }

    if (temp_c >= level2_threshold) {
        return APP_ALARM_HIGH_TEMP_L2;
    }

    if (temp_c >= alarm_high_threshold) {
        return APP_ALARM_HIGH_TEMP_L1;
    }

    if ((s_temp_alarm_state != APP_ALARM_NONE) && (temp_c >= (alarm_high_threshold - APP_ALARM_RECOVERY_MARGIN_C))) {
        return APP_ALARM_HIGH_TEMP_L1;
    }

    return APP_ALARM_NONE;
}

static uint32_t app_get_alarm_buzzer_period_ms(AppAlarmState state)
{
    switch (state) {
    case APP_ALARM_HIGH_TEMP_L1:
        return APP_ALARM_L1_BUZZER_PERIOD_MS;
    case APP_ALARM_HIGH_TEMP_L2:
        return APP_ALARM_L2_BUZZER_PERIOD_MS;
    case APP_ALARM_HIGH_TEMP_L3:
        return APP_ALARM_L3_BUZZER_PERIOD_MS;
    default:
        return 0U;
    }
}

static uint32_t app_get_alarm_led_period_ms(AppAlarmState state)
{
    switch (state) {
    case APP_ALARM_HIGH_TEMP_L1:
        return APP_ALARM_L1_LED_PERIOD_MS;
    case APP_ALARM_HIGH_TEMP_L2:
        return APP_ALARM_L2_LED_PERIOD_MS;
    case APP_ALARM_HIGH_TEMP_L3:
        return APP_ALARM_L3_LED_PERIOD_MS;
    default:
        return 0U;
    }
}

bool AppControl_Init(void)
{
    memset(&s_runtime, 0, sizeof(s_runtime));
    AlgoTempFilter_Init(&s_temp_filter, APP_SENSOR_FILTER_ALPHA);

    AppData_Init();
    BSP_GPIO_ApplySafeState();

    (void)BSP_I2C_OS_Init();
    (void)BSP_SPI_OS_Init();

    s_runtime.storage_ready = AppStorage_Init();
    s_runtime.rtc_valid = DS3231_ReadDateTime(&s_runtime.date_time) == HAL_OK;
    s_runtime.sensor_valid = false;
    s_runtime.filtered_valid = false;
    s_runtime.sensor_fault_code = 0U;

    if (!MAX31865_Init()) {
        s_runtime.sensor_fault_code = 0xFFU;
    }

    AppData_SetSnapshot(&s_runtime);
    s_initialized = true;
    s_fan_on = false;
    s_relay_override_enabled = false;
    s_relay_override_on = false;
    s_temp_alarm_state = APP_ALARM_NONE;
    s_last_rtc_update_ms = HAL_GetTick();

    return true;
}

bool AppControl_SetRelayOverride(bool enabled, bool on)
{
    s_relay_override_enabled = enabled;
    s_relay_override_on = on;
    return true;
}

void AppControl_Process(void)
{
    AppPersistentConfig config;
    MAX31865_Sample sample;
    float relay_on_threshold;
    float relay_off_threshold;
    float alarm_high_threshold;
    float measured_temp_c;
    uint32_t now_ms;

    if (!s_initialized) {
        return;
    }

    (void)AppStorage_GetConfigCopy(&config);
    now_ms = HAL_GetTick();
    s_runtime.storage_ready = AppStorage_IsReady();

    if (MAX31865_ReadSample(&sample) == HAL_OK) {
        if (sample.valid) {
            measured_temp_c = sample.temperature_c + config.temp_offset_c;
            s_runtime.raw_temp_c = measured_temp_c;
            s_runtime.filtered_valid = AlgoTempFilter_Update(&s_temp_filter,
                                                             measured_temp_c,
                                                             &s_runtime.filtered_temp_c);
            s_runtime.sensor_valid = true;
            s_runtime.sensor_fault_code = 0U;
        } else {
            AlgoTempFilter_Reset(&s_temp_filter);
            s_runtime.sensor_valid = false;
            s_runtime.filtered_valid = false;
            s_runtime.sensor_fault_code = sample.fault;
            s_temp_alarm_state = APP_ALARM_NONE;
        }
    } else {
        AlgoTempFilter_Reset(&s_temp_filter);
        s_runtime.sensor_valid = false;
        s_runtime.filtered_valid = false;
        s_runtime.sensor_fault_code = 0xFFU;
        s_temp_alarm_state = APP_ALARM_NONE;
    }

    if ((now_ms - s_last_rtc_update_ms >= 1000U) || !s_runtime.rtc_valid) {
        s_runtime.rtc_valid = DS3231_ReadDateTime(&s_runtime.date_time) == HAL_OK;
        s_last_rtc_update_ms = now_ms;
    }

    if (!s_runtime.sensor_valid || !s_runtime.filtered_valid) {
        s_fan_on = false;
        s_runtime.alarm_state = APP_ALARM_SENSOR_FAULT;
        s_runtime.green_led_on = false;
        s_runtime.red_led_on = app_blink(now_ms, 250U);
        s_runtime.buzzer_on = app_blink(now_ms, 500U);
    } else {
        relay_on_threshold = config.target_temp_c + config.hysteresis_c;
        relay_off_threshold = config.target_temp_c;
        alarm_high_threshold = config.alarm_high_c;

        if (s_relay_override_enabled) {
            s_fan_on = s_relay_override_on;
        } else {
            if (s_runtime.filtered_temp_c >= relay_on_threshold) {
                s_fan_on = true;
            } else if (s_runtime.filtered_temp_c <= relay_off_threshold) {
                s_fan_on = false;
            }
        }

        s_temp_alarm_state = app_get_temp_alarm_state(s_runtime.filtered_temp_c, alarm_high_threshold);
        s_runtime.green_led_on = true;
        s_runtime.red_led_on = false;
        s_runtime.buzzer_on = false;
        s_runtime.alarm_state = APP_ALARM_NONE;

        if (s_temp_alarm_state != APP_ALARM_NONE) {
            s_fan_on = true;
            s_runtime.alarm_state = s_temp_alarm_state;
            s_runtime.red_led_on = app_blink(now_ms, app_get_alarm_led_period_ms(s_temp_alarm_state));
            s_runtime.buzzer_on = app_blink(now_ms, app_get_alarm_buzzer_period_ms(s_temp_alarm_state));
        }
    }

    s_runtime.fan_on = s_fan_on;
    BSP_GPIO_SetRelay(s_runtime.fan_on);
    BSP_GPIO_SetBuzzer(s_runtime.buzzer_on);
    BSP_GPIO_SetGreenLed(s_runtime.green_led_on);
    BSP_GPIO_SetRedLed(s_runtime.red_led_on);

    AppData_SetSnapshot(&s_runtime);
}
