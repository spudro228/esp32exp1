#pragma once

#include "esp_err.h"
#include "driver/gpio.h"

typedef struct {
    float temperature;
    float humidity;
} dht11_data_t;

/**
 * Считать данные с DHT11.
 * @param gpio_num GPIO пин, к которому подключен DATA
 * @param data указатель на структуру для результата
 * @return ESP_OK при успехе, ESP_ERR_TIMEOUT или ESP_ERR_INVALID_CRC при ошибке
 */
esp_err_t dht11_read(gpio_num_t gpio_num, dht11_data_t *data);
