#include "dev_at24c02.h"

#include "app_config.h"
#include "bsp_i2c.h"

#define AT24C02_PAGE_SIZE 8U

bool AT24C02_IsReady(void)
{
    return BSP_I2C_IsReady(APP_AT24C02_I2C_ADDR);
}

HAL_StatusTypeDef AT24C02_Read(uint8_t mem_addr, uint8_t *data, uint16_t size)
{
    return BSP_I2C_ReadReg(APP_AT24C02_I2C_ADDR, mem_addr, I2C_MEMADD_SIZE_8BIT, data, size);
}

HAL_StatusTypeDef AT24C02_Write(uint8_t mem_addr, const uint8_t *data, uint16_t size)
{
    HAL_StatusTypeDef status = HAL_OK;
    uint16_t offset = 0U;

    while ((offset < size) && (status == HAL_OK)) {
        uint16_t remaining = (uint16_t)(size - offset);
        uint16_t page_offset = (uint16_t)((mem_addr + offset) % AT24C02_PAGE_SIZE);
        uint16_t writable = (uint16_t)(AT24C02_PAGE_SIZE - page_offset);

        if (writable > remaining) {
            writable = remaining;
        }

        status = BSP_I2C_WriteReg(APP_AT24C02_I2C_ADDR,
                                  (uint16_t)(mem_addr + offset),
                                  I2C_MEMADD_SIZE_8BIT,
                                  &data[offset],
                                  writable);
        if (status != HAL_OK) {
            break;
        }

        HAL_Delay(5U);
        offset = (uint16_t)(offset + writable);
    }

    return status;
}
