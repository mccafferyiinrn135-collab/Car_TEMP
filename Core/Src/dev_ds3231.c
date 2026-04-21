#include "dev_ds3231.h"

#include "app_config.h"
#include "bsp_i2c.h"

#define DS3231_TIME_REG 0x00U

static uint8_t ds3231_bcd_to_bin(uint8_t value)
{
    return (uint8_t)(((value >> 4U) * 10U) + (value & 0x0FU));
}

bool DS3231_IsReady(void)
{
    return BSP_I2C_IsReady(APP_DS3231_I2C_ADDR);
}

HAL_StatusTypeDef DS3231_ReadDateTime(DS3231_DateTime *date_time)
{
    uint8_t raw[7];
    uint8_t hour_reg;
    uint8_t hours;
    HAL_StatusTypeDef status;

    if (date_time == NULL) {
        return HAL_ERROR;
    }

    status = BSP_I2C_ReadReg(APP_DS3231_I2C_ADDR, DS3231_TIME_REG, I2C_MEMADD_SIZE_8BIT, raw, sizeof(raw));
    if (status != HAL_OK) {
        return status;
    }

    date_time->seconds = ds3231_bcd_to_bin(raw[0] & 0x7FU);
    date_time->minutes = ds3231_bcd_to_bin(raw[1] & 0x7FU);

    hour_reg = raw[2];
    if ((hour_reg & 0x40U) != 0U) {
        hours = ds3231_bcd_to_bin(hour_reg & 0x1FU);
        if ((hour_reg & 0x20U) != 0U) {
            if (hours < 12U) {
                hours = (uint8_t)(hours + 12U);
            }
        } else if (hours == 12U) {
            hours = 0U;
        }
    } else {
        hours = ds3231_bcd_to_bin(hour_reg & 0x3FU);
    }

    date_time->hours = hours;
    date_time->day = ds3231_bcd_to_bin(raw[3] & 0x07U);
    date_time->date = ds3231_bcd_to_bin(raw[4] & 0x3FU);
    date_time->month = ds3231_bcd_to_bin(raw[5] & 0x1FU);
    date_time->year = (uint16_t)(2000U + ds3231_bcd_to_bin(raw[6]));

    return HAL_OK;
}
