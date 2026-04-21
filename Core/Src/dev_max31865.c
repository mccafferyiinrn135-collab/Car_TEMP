#include "dev_max31865.h"

#include <math.h>
#include <string.h>

#include "app_config.h"
#include "bsp_spi.h"

#define MAX31865_REG_CONFIG            0x00U
#define MAX31865_REG_RTD_MSB           0x01U
#define MAX31865_REG_HIGH_FAULT_MSB    0x03U
#define MAX31865_REG_LOW_FAULT_MSB     0x05U
#define MAX31865_REG_FAULT_STATUS      0x07U

#define MAX31865_REG_WRITE_FLAG        0x80U

#define MAX31865_CFG_VBIAS             0x80U
#define MAX31865_CFG_AUTO_CONVERT      0x40U
#define MAX31865_CFG_3WIRE             0x10U
#define MAX31865_CFG_CLEAR_FAULT       0x02U
#define MAX31865_CFG_FILTER_50HZ       0x01U

static uint8_t s_max31865_config;

static HAL_StatusTypeDef max31865_write_register(uint8_t reg, uint8_t value)
{
    uint8_t tx[2];
    uint8_t rx[2];

    tx[0] = (uint8_t)(reg | MAX31865_REG_WRITE_FLAG);
    tx[1] = value;
    return BSP_SPI_Transceive(tx, rx, sizeof(tx));
}

static HAL_StatusTypeDef max31865_read_registers(uint8_t reg, uint8_t *data, uint16_t size)
{
    uint8_t tx[9] = {0};
    uint8_t rx[9] = {0};
    HAL_StatusTypeDef status;

    if ((data == NULL) || (size == 0U) || (size > 8U)) {
        return HAL_ERROR;
    }

    tx[0] = reg & (uint8_t)(~MAX31865_REG_WRITE_FLAG);
    status = BSP_SPI_Transceive(tx, rx, (uint16_t)(size + 1U));
    if (status != HAL_OK) {
        return status;
    }

    memcpy(data, &rx[1], size);
    return HAL_OK;
}

static HAL_StatusTypeDef max31865_apply_runtime_config(void)
{
    return max31865_write_register(MAX31865_REG_CONFIG, s_max31865_config);
}

static HAL_StatusTypeDef max31865_clear_fault(void)
{
    HAL_StatusTypeDef status;

    status = max31865_write_register(MAX31865_REG_CONFIG, (uint8_t)(s_max31865_config | MAX31865_CFG_CLEAR_FAULT));
    if (status != HAL_OK) {
        return status;
    }

    return max31865_apply_runtime_config();
}

static float max31865_resistance_to_temperature(float resistance)
{
    const float rtd_a = 3.9083e-3f;
    const float rtd_b = -5.775e-7f;
    float z1;
    float z2;
    float z3;
    float z4;
    float temp;

    z1 = -rtd_a;
    z2 = rtd_a * rtd_a - (4.0f * rtd_b);
    z3 = (4.0f * rtd_b) / APP_PT100_RNOMINAL_OHMS;
    z4 = 2.0f * rtd_b;

    temp = z2 + (z3 * resistance);
    temp = (sqrtf(temp) + z1) / z4;

    if (temp >= 0.0f) {
        return temp;
    }

    resistance /= APP_PT100_RNOMINAL_OHMS;
    resistance *= 100.0f;

    temp = -242.02f;
    temp += 2.2228f * resistance;
    resistance *= resistance;
    temp += 2.5859e-3f * resistance;
    resistance *= resistance;
    temp -= 4.8260e-6f * resistance;
    resistance *= resistance;
    temp -= 2.8183e-8f * resistance;
    resistance *= resistance;
    temp += 1.5243e-10f * resistance;

    return temp;
}

bool MAX31865_Init(void)
{
    s_max31865_config = MAX31865_CFG_VBIAS | MAX31865_CFG_AUTO_CONVERT;

    if (APP_PT100_WIRE_MODE == 3U) {
        s_max31865_config |= MAX31865_CFG_3WIRE;
    }

    if (APP_MAX31865_USE_50HZ_FILTER != 0U) {
        s_max31865_config |= MAX31865_CFG_FILTER_50HZ;
    }

    if (max31865_clear_fault() != HAL_OK) {
        return false;
    }

    if (max31865_write_register(MAX31865_REG_HIGH_FAULT_MSB, 0xFFU) != HAL_OK) {
        return false;
    }

    if (max31865_write_register((uint8_t)(MAX31865_REG_HIGH_FAULT_MSB + 1U), 0xFFU) != HAL_OK) {
        return false;
    }

    if (max31865_write_register(MAX31865_REG_LOW_FAULT_MSB, 0x00U) != HAL_OK) {
        return false;
    }

    if (max31865_write_register((uint8_t)(MAX31865_REG_LOW_FAULT_MSB + 1U), 0x00U) != HAL_OK) {
        return false;
    }

    HAL_Delay(10U);
    return max31865_apply_runtime_config() == HAL_OK;
}

HAL_StatusTypeDef MAX31865_ReadSample(MAX31865_Sample *sample)
{
    uint8_t raw[2];
    uint16_t rtd_value;
    HAL_StatusTypeDef status;

    if (sample == NULL) {
        return HAL_ERROR;
    }

    memset(sample, 0, sizeof(*sample));

    status = max31865_read_registers(MAX31865_REG_RTD_MSB, raw, sizeof(raw));
    if (status != HAL_OK) {
        return status;
    }

    rtd_value = (uint16_t)(((uint16_t)raw[0] << 8U) | raw[1]);
    if ((rtd_value & 0x0001U) != 0U) {
        status = max31865_read_registers(MAX31865_REG_FAULT_STATUS, &sample->fault, 1U);
        (void)max31865_clear_fault();
        sample->valid = false;
        return status;
    }

    sample->raw_rtd = (uint16_t)(rtd_value >> 1U);
    if (sample->raw_rtd == 0U) {
        sample->fault = 0xFEU;
        sample->valid = false;
        (void)max31865_clear_fault();
        return HAL_OK;
    }

    sample->resistance_ohms = ((float)sample->raw_rtd * APP_MAX31865_RREF_OHMS) / 32768.0f;
    sample->temperature_c = max31865_resistance_to_temperature(sample->resistance_ohms);
    sample->valid = true;

    return HAL_OK;
}
