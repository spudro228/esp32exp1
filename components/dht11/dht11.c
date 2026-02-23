#include "dht11.h"
#include "esp_log.h"
#include "rom/ets_sys.h"

static const char *TAG = "dht11";

static int dht11_wait_level(gpio_num_t gpio, int level, int timeout_us)
{
    int elapsed = 0;
    while (gpio_get_level(gpio) == level) {
        if (elapsed > timeout_us) return -1;
        ets_delay_us(1);
        elapsed++;
    }
    return elapsed;
}

esp_err_t dht11_read(gpio_num_t gpio_num, dht11_data_t *data)
{
    uint8_t bytes[5] = {0};

    // Старт: тянем линию LOW на 20мс
    gpio_set_direction(gpio_num, GPIO_MODE_OUTPUT);
    gpio_set_level(gpio_num, 0);
    ets_delay_us(20000);
    gpio_set_level(gpio_num, 1);
    ets_delay_us(30);

    // Переключаемся на вход
    gpio_set_direction(gpio_num, GPIO_MODE_INPUT);

    // Ждём ответ DHT11: LOW ~80us, HIGH ~80us
    if (dht11_wait_level(gpio_num, 0, 100) < 0) {
        ESP_LOGD(TAG, "Timeout waiting for response LOW");
        return ESP_ERR_TIMEOUT;
    }
    if (dht11_wait_level(gpio_num, 1, 100) < 0) {
        ESP_LOGD(TAG, "Timeout waiting for response HIGH");
        return ESP_ERR_TIMEOUT;
    }

    // Читаем 40 бит (5 байт)
    for (int i = 0; i < 40; i++) {
        // Ждём LOW (начало бита) ~50us
        if (dht11_wait_level(gpio_num, 0, 100) < 0) {
            ESP_LOGD(TAG, "Timeout at bit %d LOW", i);
            return ESP_ERR_TIMEOUT;
        }
        // Измеряем длительность HIGH: ~26us = 0, ~70us = 1
        int high_us = dht11_wait_level(gpio_num, 1, 100);
        if (high_us < 0) {
            ESP_LOGD(TAG, "Timeout at bit %d HIGH", i);
            return ESP_ERR_TIMEOUT;
        }
        bytes[i / 8] <<= 1;
        if (high_us > 40) {
            bytes[i / 8] |= 1;
        }
    }

    // Проверка контрольной суммы
    uint8_t checksum = bytes[0] + bytes[1] + bytes[2] + bytes[3];
    if (checksum != bytes[4]) {
        ESP_LOGD(TAG, "CRC error: %d+%d+%d+%d=%d, expected %d",
                 bytes[0], bytes[1], bytes[2], bytes[3], checksum, bytes[4]);
        return ESP_ERR_INVALID_CRC;
    }

    data->humidity = bytes[0] + bytes[1] * 0.1f;
    data->temperature = bytes[2] + bytes[3] * 0.1f;

    ESP_LOGD(TAG, "T=%.1f H=%.1f", data->temperature, data->humidity);
    return ESP_OK;
}
