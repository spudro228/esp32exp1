/**
 * @file main.c
 * @brief OLED + IR Sensor + DHT11
 *
 * Подключение:
 *   ESP32 GPIO21 -> SSD1306 SDA
 *   ESP32 GPIO22 -> SSD1306 SCL
 *   ESP32 GPIO5  <- LM393 OUT
 *   ESP32 GPIO4  <- DHT11 DATA
 *   3V3 -> VCC всех датчиков
 *   GND -> GND всех датчиков
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "ssd1306.h"
#include "dht11.h"

static const char *TAG = "app";

#define IR_SENSOR_GPIO  GPIO_NUM_5
#define DHT11_GPIO      GPIO_NUM_4

void app_main(void)
{
    ESP_LOGI(TAG, "=== OLED + IR + DHT11 ===");

    // --- ИК-датчик ---
    gpio_config_t ir_conf = {
        .pin_bit_mask = (1ULL << IR_SENSOR_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&ir_conf);

    // --- OLED ---
    SSD1306_t dev;

#if CONFIG_I2C_INTERFACE
    ESP_LOGI(TAG, "OLED I2C: SDA=%d SCL=%d", CONFIG_SDA_GPIO, CONFIG_SCL_GPIO);
    i2c_master_init(&dev, CONFIG_SDA_GPIO, CONFIG_SCL_GPIO, CONFIG_RESET_GPIO);
#endif
#if CONFIG_SPI_INTERFACE
    spi_master_init(&dev, CONFIG_MOSI_GPIO, CONFIG_SCLK_GPIO,
                    CONFIG_CS_GPIO, CONFIG_DC_GPIO, CONFIG_RESET_GPIO);
#endif

#if CONFIG_SSD1306_128x64
    int width = 128;
    int height = 64;
#endif
#if CONFIG_SSD1306_128x32
    int width = 128;
    int height = 32;
#endif

    ssd1306_init(&dev, width, height);
    ssd1306_clear_screen(&dev, false);
    ssd1306_contrast(&dev, 0xFF);

    // Заголовок
    ssd1306_display_text(&dev, 0, " Hello, wdh!", 12, false);
    ssd1306_display_text(&dev, 1, "================", 16, false);

    // IR переменные
    uint32_t trigger_count = 0;
    int prev_level = 1;
    bool ir_ever_changed = false;
    uint32_t ticks = 0;
    const uint32_t no_signal_threshold = 200;

    // DHT11 переменные
    dht11_data_t dht_data = {0};
    bool dht_ok = false;
    uint32_t dht_read_interval = 40; // каждые 2с (40 * 50мс)

    char line[17];

    while (1) {
        int level = gpio_get_level(IR_SENSOR_GPIO);
        ticks++;

        // --- ИК-датчик ---
        if (level == 0 && prev_level == 1) {
            trigger_count++;
            ir_ever_changed = true;
        }
        if (level == 1 && prev_level == 0) {
            ir_ever_changed = true;
        }
        prev_level = level;

        // Строка 2: ИК статус
        if (!ir_ever_changed && ticks > no_signal_threshold && level == 1) {
            ssd1306_display_text(&dev, 2, "IR: no sensor?  ", 16, false);
        } else if (level == 0) {
            ssd1306_display_text(&dev, 2, "IR: OBSTACLE!   ", 16, true);
        } else {
            snprintf(line, sizeof(line), "IR: ok  cnt:%-4lu", (unsigned long)trigger_count);
            ssd1306_display_text(&dev, 2, line, 16, false);
        }

        // --- DHT11: читаем каждые 2 секунды ---
        if (ticks % dht_read_interval == 0) {
            esp_err_t ret = dht11_read(DHT11_GPIO, &dht_data);
            dht_ok = (ret == ESP_OK);
            if (!dht_ok) {
                ESP_LOGW(TAG, "DHT11 read error: %s", esp_err_to_name(ret));
            }
        }

        // Строка 4: температура
        if (dht_ok) {
            snprintf(line, sizeof(line), "Temp:  %.1f C    ", dht_data.temperature);
        } else {
            snprintf(line, sizeof(line), "Temp:  --.-     ");
        }
        ssd1306_display_text(&dev, 4, line, 16, false);

        // Строка 5: влажность
        if (dht_ok) {
            snprintf(line, sizeof(line), "Humid: %.0f %%    ", dht_data.humidity);
        } else {
            snprintf(line, sizeof(line), "Humid: --       ");
        }
        ssd1306_display_text(&dev, 5, line, 16, false);

        // Строка 7: бегущая строка
        ssd1306_wrap_arround(&dev, SCROLL_RIGHT, 7, 7, 0);

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
