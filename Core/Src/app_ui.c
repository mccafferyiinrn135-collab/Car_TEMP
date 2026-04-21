#include "app_ui.h"

#include <stdio.h>

#include "app_config.h"
#include "app_data.h"
#include "app_net.h"
#include "app_storage.h"
#include "dev_oled.h"

static bool s_ui_ready;

static const char *app_ui_alarm_to_string(AppAlarmState state)
{
    switch (state) {
    case APP_ALARM_HIGH_TEMP_L1:
        return "H1";
    case APP_ALARM_HIGH_TEMP_L2:
        return "H2";
    case APP_ALARM_HIGH_TEMP_L3:
        return "H3";
    case APP_ALARM_SENSOR_FAULT:
        return "FAULT";
    case APP_ALARM_NONE:
    default:
        return "NONE";
    }
}

bool AppUI_Init(void)
{
    s_ui_ready = OLED_Init();
    return s_ui_ready;
}

void AppUI_Process(void)
{
    AppRuntimeData snapshot;
    AppPersistentConfig config;
    char line[24];

    if (!s_ui_ready || !OLED_IsReady()) {
        s_ui_ready = OLED_Init();
        if (!s_ui_ready) {
            return;
        }
    }

    AppData_GetSnapshot(&snapshot);
    (void)AppStorage_GetConfigCopy(&config);
    OLED_Clear();

    OLED_DrawString(0U, 0U, "PAGE1 RUN");

    if (snapshot.rtc_valid) {
        (void)snprintf(line,
                       sizeof(line),
                       "%04u-%02u-%02u",
                       snapshot.date_time.year,
                       snapshot.date_time.month,
                       snapshot.date_time.date);
        OLED_DrawString(0U, 1U, line);

        (void)snprintf(line,
                       sizeof(line),
                       "%02u:%02u:%02u",
                       snapshot.date_time.hours,
                       snapshot.date_time.minutes,
                       snapshot.date_time.seconds);
        OLED_DrawString(0U, 2U, line);
    } else {
        OLED_DrawString(0U, 1U, "DATE: ---- -- --");
        OLED_DrawString(0U, 2U, "TIME: --:--:--");
    }

    if (snapshot.sensor_valid && snapshot.filtered_valid) {
        (void)snprintf(line, sizeof(line), "TEMP:%5.1f C", snapshot.filtered_temp_c);
    } else {
        (void)snprintf(line, sizeof(line), "TEMP:---.- C");
    }
    OLED_DrawString(0U, 3U, line);

    (void)snprintf(line, sizeof(line), "SET :%5.1f C", config.target_temp_c);
    OLED_DrawString(0U, 4U, line);

    (void)snprintf(line, sizeof(line), "FAN : %s", snapshot.fan_on ? "ON" : "OFF");
    OLED_DrawString(0U, 5U, line);

    (void)snprintf(line, sizeof(line), "ALRM: %s", app_ui_alarm_to_string(snapshot.alarm_state));
    OLED_DrawString(0U, 6U, line);

    (void)snprintf(line, sizeof(line), "NET : %s", AppNet_GetStateText());
    OLED_DrawString(0U, 7U, line);

    OLED_Update();
}
