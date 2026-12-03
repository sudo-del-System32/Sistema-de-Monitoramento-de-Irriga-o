#include "sleep_mgr.h"

#include "esp_sleep.h"
#include "esp_wifi.h"
#include "esp_log.h"

static const char *TAG = "SLEEP";

// Variáveis com RTC_DATA_ATTR ficam na memória RTC e SOBREVIVEM ao deep sleep
// (mas são zeradas se o chip perder energia ou for resetado pelo botão).
static RTC_DATA_ATTR uint32_t s_boot_count = 0;

void sleep_log_wakeup_reason(void)
{
    s_boot_count++;

    switch (esp_sleep_get_wakeup_cause()) {
    case ESP_SLEEP_WAKEUP_TIMER:
        ESP_LOGI(TAG, "Acordou pelo timer (ciclo %lu)", (unsigned long)s_boot_count);
        break;
    case ESP_SLEEP_WAKEUP_UNDEFINED:
    default:
        ESP_LOGI(TAG, "Boot normal: energia ligada ou reset (ciclo %lu)", (unsigned long)s_boot_count);
        break;
    }
}

void sleep_deep_seconds(esp_mqtt_client_handle_t mqtt_client, uint32_t seconds)
{
    // 1) Encerra o MQTT (manda DISCONNECT ao broker e para a task)
    if (mqtt_client) {
        esp_mqtt_client_stop(mqtt_client);
        esp_mqtt_client_destroy(mqtt_client);
    }

    // 2) Desliga o rádio
    esp_wifi_stop();

    // 3) Programa o timer (em microssegundos — use 64 bits!)
    uint64_t us = (uint64_t)seconds * 1000000ULL;
    ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(us));

    ESP_LOGI(TAG, "Entrando em deep sleep por %lu s...", (unsigned long)seconds);

    // 4) Dorme. Daqui o chip só sai reiniciando.
    esp_deep_sleep_start();
}
