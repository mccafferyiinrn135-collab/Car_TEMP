#ifndef DEV_MAX31865_H
#define DEV_MAX31865_H

#include <stdbool.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"

typedef struct {
    float resistance_ohms;
    float temperature_c;
    uint16_t raw_rtd;
    uint8_t fault;
    bool valid;
} MAX31865_Sample;

bool MAX31865_Init(void);
HAL_StatusTypeDef MAX31865_ReadSample(MAX31865_Sample *sample);

#endif
