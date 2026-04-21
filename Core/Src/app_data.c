#include "app_data.h"

#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

static AppRuntimeData s_snapshot;

static void app_data_enter_critical(void)
{
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        taskENTER_CRITICAL();
    }
}

static void app_data_exit_critical(void)
{
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        taskEXIT_CRITICAL();
    }
}

void AppData_Init(void)
{
    memset(&s_snapshot, 0, sizeof(s_snapshot));
}

void AppData_SetSnapshot(const AppRuntimeData *snapshot)
{
    if (snapshot == NULL) {
        return;
    }

    app_data_enter_critical();
    s_snapshot = *snapshot;
    app_data_exit_critical();
}

void AppData_GetSnapshot(AppRuntimeData *snapshot)
{
    if (snapshot == NULL) {
        return;
    }

    app_data_enter_critical();
    *snapshot = s_snapshot;
    app_data_exit_critical();
}
