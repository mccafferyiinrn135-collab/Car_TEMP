#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

#define APP_OLED_WIDTH                    128U
#define APP_OLED_HEIGHT                   64U
#define APP_OLED_I2C_ADDR                 0x3CU
#define APP_AT24C02_I2C_ADDR              0x50U
#define APP_DS3231_I2C_ADDR               0x68U

#define APP_OLED_CONTROLLER_SSD1306       1U
#define APP_OLED_CONTROLLER_SH1106        2U

/*
 * Default assumptions that still need hardware confirmation:
 * - APP_OLED_CONTROLLER defaults to SSD1306
 * - APP_PT100_WIRE_MODE defaults to 3-wire
 */
#define APP_OLED_CONTROLLER               APP_OLED_CONTROLLER_SSD1306
#define APP_PT100_WIRE_MODE               3U

#if APP_OLED_CONTROLLER == APP_OLED_CONTROLLER_SH1106
#define APP_OLED_COLUMN_OFFSET            2U
#else
#define APP_OLED_COLUMN_OFFSET            0U
#endif

#define APP_I2C_CLOCK_HZ                  100000U
#define APP_I2C_TIMEOUT_MS                100U
#define APP_SPI_TIMEOUT_MS                100U
#define APP_UART_TIMEOUT_MS               1000U

#define APP_MAX31865_RREF_OHMS            430.0f
#define APP_PT100_RNOMINAL_OHMS           100.0f
#define APP_MAX31865_USE_50HZ_FILTER      1U

#define APP_CONTROL_SAMPLE_PERIOD_MS      100U
#define APP_UI_REFRESH_PERIOD_MS          200U
#define APP_WIFI_TASK_PERIOD_MS            20U
#define APP_UI_PAGE_SWITCH_PERIOD_MS      3000U
#define APP_SENSOR_FILTER_ALPHA           0.25f
#define APP_ALARM_RECOVERY_MARGIN_C       2.0f
#define APP_HIGH_ALARM_OFFSET_C           4.0f
#define APP_ALARM_LEVEL2_OFFSET_C         2.0f
#define APP_ALARM_LEVEL3_OFFSET_C         2.0f
#define APP_ALARM_L1_BUZZER_PERIOD_MS     800U
#define APP_ALARM_L2_BUZZER_PERIOD_MS     400U
#define APP_ALARM_L3_BUZZER_PERIOD_MS     200U
#define APP_ALARM_L1_LED_PERIOD_MS        400U
#define APP_ALARM_L2_LED_PERIOD_MS        250U
#define APP_ALARM_L3_LED_PERIOD_MS        150U

#define APP_WIFI_BAUDRATE                115200U
#define APP_WIFI_RX_BUFFER_SIZE            512U
#define APP_WIFI_CMD_TIMEOUT_MS          5000U
#define APP_WIFI_JOIN_TIMEOUT_MS        20000U
#define APP_ONENET_RETRY_DELAY_MS        5000U
#define APP_ONENET_UPLOAD_PERIOD_MS      5000U
#define APP_ONENET_PING_TIMEOUT_MS      15000U
#define APP_ONENET_RX_TIMEOUT_MS        20000U
#define APP_ONENET_HOST          "mqtts.heclouds.com"
#define APP_ONENET_PORT                  1883U
#define APP_ONENET_KEEP_ALIVE_S           60U
#define APP_ONENET_AUTH_VERSION  "2018-10-31"
#define APP_ONENET_AUTH_EXPIRES   1956499200U
#define APP_ONENET_ACCESS_KEY_IS_BASE64    1U
#define APP_ONENET_AUTH_TOKEN_OVERRIDE \
    "version=2018-10-31&res=products%2FG058IB9vBf%2Fdevices%2Fq&et=1808144140&method=md5&sign=5DkmAor7nqQ1Lrp09%2FjS%2BA%3D%3D"

/*
 * Fill these values before using WiFi/OneNet on real hardware.
 * The port intentionally does not copy credentials from the source project.
 */
#define APP_WIFI_SSID                     "quexingjiang"
#define APP_WIFI_PASSWORD                 "12345678"
#define APP_ONENET_PRODUCT_ID             "G058IB9vBf"
#define APP_ONENET_DEVICE_NAME            "q"
#define APP_ONENET_ACCESS_KEY             "RGtWaE9WZUIzbjNiR3I1WDhHam5ua2p1andETVNBSFY="

#define APP_DEFAULT_TARGET_TEMP_C         36.0f
#define APP_DEFAULT_HYSTERESIS_C          2.0f
#define APP_DEFAULT_ALARM_HIGH_C          (APP_DEFAULT_TARGET_TEMP_C + APP_HIGH_ALARM_OFFSET_C)
#define APP_DEFAULT_TEMP_OFFSET_C         0.0f

#define APP_TARGET_TEMP_MIN_C             0.0f
#define APP_TARGET_TEMP_MAX_C            100.0f
#define APP_HYSTERESIS_MIN_C              0.5f
#define APP_HYSTERESIS_MAX_C             20.0f
#define APP_TEMP_OFFSET_MIN_C           -20.0f
#define APP_TEMP_OFFSET_MAX_C            20.0f

#define APP_RELAY_ON_OFFSET_C             2.0f
#define APP_RELAY_OFF_OFFSET_C            0.0f
#define APP_RELAY_ACTIVE_LOW              0U
#define APP_BUZZER_ACTIVE_LOW             1U
#define APP_GREEN_LED_ACTIVE_LOW          0U
#define APP_RED_LED_ACTIVE_LOW            0U

#endif
