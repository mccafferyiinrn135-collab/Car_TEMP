#include "bsp_spi.h"

#include "app_config.h"
#include "cmsis_os2.h"
#include "main.h"
#include "spi.h"

static osMutexId_t s_spi_mutex;

static bool bsp_spi_lock(void)
{
    if (s_spi_mutex == NULL) {
        return true;
    }

    if (osKernelGetState() != osKernelRunning) {
        return true;
    }

    return osMutexAcquire(s_spi_mutex, APP_SPI_TIMEOUT_MS) == osOK;
}

static void bsp_spi_unlock(void)
{
    if ((s_spi_mutex != NULL) && (osKernelGetState() == osKernelRunning)) {
        (void)osMutexRelease(s_spi_mutex);
    }
}

bool BSP_SPI_OS_Init(void)
{
    static const osMutexAttr_t mutex_attr = {
        .name = "spi1Mutex",
    };

    if (s_spi_mutex == NULL) {
        s_spi_mutex = osMutexNew(&mutex_attr);
    }

    return s_spi_mutex != NULL;
}

HAL_StatusTypeDef BSP_SPI_Transceive(const uint8_t *tx_data, uint8_t *rx_data, uint16_t size)
{
    HAL_StatusTypeDef status;

    if (!bsp_spi_lock()) {
        return HAL_BUSY;
    }

    HAL_GPIO_WritePin(MAX31865_CS_GPIO_Port, MAX31865_CS_Pin, GPIO_PIN_RESET);
    status = HAL_SPI_TransmitReceive(&hspi1, (uint8_t *)tx_data, rx_data, size, APP_SPI_TIMEOUT_MS);
    HAL_GPIO_WritePin(MAX31865_CS_GPIO_Port, MAX31865_CS_Pin, GPIO_PIN_SET);

    bsp_spi_unlock();
    return status;
}
