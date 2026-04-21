#ifndef DEV_DS3231_H
#define DEV_DS3231_H

#include <stdbool.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t date;
    uint8_t day;
    uint8_t hours;
    uint8_t minutes;
    uint8_t seconds;
} DS3231_DateTime;

bool DS3231_IsReady(void);
HAL_StatusTypeDef DS3231_ReadDateTime(DS3231_DateTime *date_time);

#endif
