#ifndef BSP_I2C_H
#define BSP_I2C_H

#include <stdbool.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"

bool BSP_I2C_OS_Init(void);
bool BSP_I2C_IsReady(uint16_t dev_addr);
HAL_StatusTypeDef BSP_I2C_Transmit(uint16_t dev_addr, const uint8_t *data, uint16_t size);
HAL_StatusTypeDef BSP_I2C_ReadReg(uint16_t dev_addr, uint16_t reg_addr, uint16_t reg_size, uint8_t *data, uint16_t size);
HAL_StatusTypeDef BSP_I2C_WriteReg(uint16_t dev_addr, uint16_t reg_addr, uint16_t reg_size, const uint8_t *data, uint16_t size);

#endif
