#ifndef STM32F1XX_HAL_CONF_LOCAL_OVERRIDE_H
#define STM32F1XX_HAL_CONF_LOCAL_OVERRIDE_H

#include "../../../Core/Inc/stm32f1xx_hal_conf.h"

#ifndef HAL_I2C_MODULE_ENABLED
#define HAL_I2C_MODULE_ENABLED
#include "stm32f1xx_hal_i2c.h"
#endif

#ifndef HAL_SPI_MODULE_ENABLED
#define HAL_SPI_MODULE_ENABLED
#include "stm32f1xx_hal_spi.h"
#endif

#ifndef HAL_UART_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#include "stm32f1xx_hal_uart.h"
#endif

#endif
