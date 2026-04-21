#include "bsp_i2c.h"

#include "app_config.h"
#include "cmsis_os2.h"
#include "i2c.h"

static osMutexId_t s_i2c_mutex;

static bool bsp_i2c_lock(void)
{
    if (s_i2c_mutex == NULL) {
        return true;
    }

    if (osKernelGetState() != osKernelRunning) {
        return true;
    }

    return osMutexAcquire(s_i2c_mutex, APP_I2C_TIMEOUT_MS) == osOK;
}

static void bsp_i2c_unlock(void)
{
    if ((s_i2c_mutex != NULL) && (osKernelGetState() == osKernelRunning)) {
        (void)osMutexRelease(s_i2c_mutex);
    }
}

static uint16_t bsp_i2c_make_address(uint16_t dev_addr)
{
    return (uint16_t)(dev_addr << 1U);
}

bool BSP_I2C_OS_Init(void)
{
    static const osMutexAttr_t mutex_attr = {
        .name = "i2c1Mutex",
    };

    if (s_i2c_mutex == NULL) {
        s_i2c_mutex = osMutexNew(&mutex_attr);
    }

    return s_i2c_mutex != NULL;
}

bool BSP_I2C_IsReady(uint16_t dev_addr)
{
    bool ready;

    if (!bsp_i2c_lock()) {
        return false;
    }

    ready = HAL_I2C_IsDeviceReady(&hi2c1, bsp_i2c_make_address(dev_addr), 2U, APP_I2C_TIMEOUT_MS) == HAL_OK;
    bsp_i2c_unlock();

    return ready;
}

HAL_StatusTypeDef BSP_I2C_Transmit(uint16_t dev_addr, const uint8_t *data, uint16_t size)
{
    HAL_StatusTypeDef status;

    if (!bsp_i2c_lock()) {
        return HAL_BUSY;
    }

    status = HAL_I2C_Master_Transmit(&hi2c1, bsp_i2c_make_address(dev_addr), (uint8_t *)data, size, APP_I2C_TIMEOUT_MS);
    bsp_i2c_unlock();

    return status;
}

HAL_StatusTypeDef BSP_I2C_ReadReg(uint16_t dev_addr, uint16_t reg_addr, uint16_t reg_size, uint8_t *data, uint16_t size)
{
    HAL_StatusTypeDef status;

    if (!bsp_i2c_lock()) {
        return HAL_BUSY;
    }

    status = HAL_I2C_Mem_Read(&hi2c1, bsp_i2c_make_address(dev_addr), reg_addr, reg_size, data, size, APP_I2C_TIMEOUT_MS);
    bsp_i2c_unlock();

    return status;
}

HAL_StatusTypeDef BSP_I2C_WriteReg(uint16_t dev_addr, uint16_t reg_addr, uint16_t reg_size, const uint8_t *data, uint16_t size)
{
    HAL_StatusTypeDef status;

    if (!bsp_i2c_lock()) {
        return HAL_BUSY;
    }

    status = HAL_I2C_Mem_Write(&hi2c1, bsp_i2c_make_address(dev_addr), reg_addr, reg_size, (uint8_t *)data, size, APP_I2C_TIMEOUT_MS);
    bsp_i2c_unlock();

    return status;
}
