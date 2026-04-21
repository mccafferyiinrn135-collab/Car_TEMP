#ifndef DEV_AT24C02_H
#define DEV_AT24C02_H

#include <stdbool.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"

bool AT24C02_IsReady(void);
HAL_StatusTypeDef AT24C02_Read(uint8_t mem_addr, uint8_t *data, uint16_t size);
HAL_StatusTypeDef AT24C02_Write(uint8_t mem_addr, const uint8_t *data, uint16_t size);

#endif
