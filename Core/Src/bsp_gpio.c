#include "bsp_gpio.h"

#include "app_config.h"
#include "main.h"

static bool s_relay_on;
static bool s_buzzer_on;

static GPIO_PinState bsp_active_state(bool active_low, bool on)
{
    if (on) {
        return active_low ? GPIO_PIN_RESET : GPIO_PIN_SET;
    }

    return active_low ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

void BSP_GPIO_ApplySafeState(void)
{
    BSP_GPIO_SetRelay(false);
    BSP_GPIO_SetBuzzer(false);
    BSP_GPIO_SetGreenLed(false);
    BSP_GPIO_SetRedLed(false);
}

void BSP_GPIO_SetRelay(bool on)
{
    s_relay_on = on;
    HAL_GPIO_WritePin(RELAY_IN_GPIO_Port, RELAY_IN_Pin, bsp_active_state(APP_RELAY_ACTIVE_LOW != 0U, on));
}

void BSP_GPIO_SetBuzzer(bool on)
{
    s_buzzer_on = on;
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, bsp_active_state(APP_BUZZER_ACTIVE_LOW != 0U, on));
}

void BSP_GPIO_SetGreenLed(bool on)
{
    HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, bsp_active_state(APP_GREEN_LED_ACTIVE_LOW != 0U, on));
}

void BSP_GPIO_SetRedLed(bool on)
{
    HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, bsp_active_state(APP_RED_LED_ACTIVE_LOW != 0U, on));
}

bool BSP_GPIO_IsRelayOn(void)
{
    return s_relay_on;
}

bool BSP_GPIO_IsBuzzerOn(void)
{
    return s_buzzer_on;
}
