/* main.c  - Simple HX711 raw reader + Reed status for ESP-IDF */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "HX711_TEST";

/* Pins: adjust if you used different pins */
#define HX711_DOUT 21
#define HX711_SCK  22
#define REED_PIN   23

static inline void delay_us(uint32_t us)
{
    int64_t start = esp_timer_get_time();
    while ((uint32_t)(esp_timer_get_time() - start) < us) { /* busy wait */ }
}

long hx711_read_raw(void)
{
    long count = 0;
    gpio_set_level(HX711_SCK, 0);

    /* Wait until DOUT goes LOW (data ready) with timeout */
    int wait = 0;
    while (gpio_get_level(HX711_DOUT) == 1) {
        vTaskDelay(pdMS_TO_TICKS(1));
        if (++wait > 500) return 0; // timeout - no data
    }

    for (int i = 0; i < 24; i++) {
        gpio_set_level(HX711_SCK, 1);
        delay_us(1);
        count = count << 1;
        gpio_set_level(HX711_SCK, 0);
        delay_us(1);
        if (gpio_get_level(HX711_DOUT)) count++;
    }
    /* extra clock pulse to set gain */
    gpio_set_level(HX711_SCK, 1);
    delay_us(1);
    gpio_set_level(HX711_SCK, 0);

    if (count & 0x800000) count |= ~0xffffff; // sign extend
    return count;
}

void app_main(void)
{
    /* configure pins */
    gpio_reset_pin(HX711_SCK);
    gpio_reset_pin(HX711_DOUT);
    gpio_reset_pin(REED_PIN);

    gpio_set_direction(HX711_SCK, GPIO_MODE_OUTPUT);
    gpio_set_direction(HX711_DOUT, GPIO_MODE_INPUT);
    gpio_set_direction(REED_PIN, GPIO_MODE_INPUT);
    gpio_pullup_en(REED_PIN);

    ESP_LOGI(TAG, "Starting HX711 + Reed test. Ctrl-] to exit monitor.");

    while (1) {
        long raw = hx711_read_raw();
        int reed = gpio_get_level(REED_PIN);

        ESP_LOGI(TAG, "Raw HX711: %ld | Reed: %s", raw, reed ? "OPEN" : "CLOSED");
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

