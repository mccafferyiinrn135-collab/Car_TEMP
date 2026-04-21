#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

#include "app_config.h"
#include "app_control.h"
#include "app_net.h"
#include "app_ui.h"

static void StartControlTask(void *argument);
static void StartNetTask(void *argument);
static void StartUiTask(void *argument);

static osThreadId_t controlTaskHandle;
static osThreadId_t netTaskHandle;
static osThreadId_t uiTaskHandle;

static const osThreadAttr_t controlTask_attributes = {
    .name = "controlTask",
    .stack_size = 384U * 4U,
    .priority = (osPriority_t)osPriorityAboveNormal,
};

static const osThreadAttr_t uiTask_attributes = {
    .name = "uiTask",
    .stack_size = 512U * 4U,
    .priority = (osPriority_t)osPriorityNormal,
};

static const osThreadAttr_t netTask_attributes = {
    .name = "netTask",
    .stack_size = 768U * 4U,
    .priority = (osPriority_t)osPriorityBelowNormal,
};

void MX_FREERTOS_Init(void)
{
    (void)AppControl_Init();
    (void)AppNet_Init();
    (void)AppUI_Init();

    controlTaskHandle = osThreadNew(StartControlTask, NULL, &controlTask_attributes);
    netTaskHandle = osThreadNew(StartNetTask, NULL, &netTask_attributes);
    uiTaskHandle = osThreadNew(StartUiTask, NULL, &uiTask_attributes);

    (void)controlTaskHandle;
    (void)netTaskHandle;
    (void)uiTaskHandle;
}

static void StartControlTask(void *argument)
{
    (void)argument;

    for (;;) {
        AppControl_Process();
        osDelay(APP_CONTROL_SAMPLE_PERIOD_MS);
    }
}

static void StartNetTask(void *argument)
{
    (void)argument;

    for (;;) {
        AppNet_Process();
        osDelay(APP_WIFI_TASK_PERIOD_MS);
    }
}

static void StartUiTask(void *argument)
{
    (void)argument;

    for (;;) {
        AppUI_Process();
        osDelay(APP_UI_REFRESH_PERIOD_MS);
    }
}
