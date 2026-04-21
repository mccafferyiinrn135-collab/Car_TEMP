#ifndef BSP_SPI_H
#define BSP_SPI_H

#include <stdbool.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"

bool BSP_SPI_OS_Init(void);
HAL_StatusTypeDef BSP_SPI_Transceive(const uint8_t *tx_data, uint8_t *rx_data, uint16_t size);

#endif
