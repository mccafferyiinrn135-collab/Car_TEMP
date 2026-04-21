#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

void Error_Handler(void);

#define MAX31865_CS_Pin        GPIO_PIN_0
#define MAX31865_CS_GPIO_Port  GPIOB

#define LED_GREEN_Pin          GPIO_PIN_0
#define LED_GREEN_GPIO_Port    GPIOA

#define RELAY_IN_Pin           GPIO_PIN_12
#define RELAY_IN_GPIO_Port     GPIOB

#define BUZZER_Pin             GPIO_PIN_13
#define BUZZER_GPIO_Port       GPIOB

#define LED_RED_Pin            GPIO_PIN_13
#define LED_RED_GPIO_Port      GPIOC

#ifdef __cplusplus
}
#endif

#endif
