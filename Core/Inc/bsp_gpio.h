#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>

void BSP_GPIO_ApplySafeState(void);
void BSP_GPIO_SetRelay(bool on);
void BSP_GPIO_SetBuzzer(bool on);
void BSP_GPIO_SetGreenLed(bool on);
void BSP_GPIO_SetRedLed(bool on);

bool BSP_GPIO_IsRelayOn(void);
bool BSP_GPIO_IsBuzzerOn(void);

#endif
