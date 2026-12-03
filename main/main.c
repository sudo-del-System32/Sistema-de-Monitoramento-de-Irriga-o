#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "mqtt_client.h"


#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"

// Verificar se existe o env.h
#if __has_include("env.h")
    #include "env.h"
#else
    #define WIFI_SSID ""
    #define WIFI_PASS ""
    
    // THINGSBOARD
    #define TB_HOST "mqtt://"
    #define TB_PORT 8000
    #define TB_ACCESS_TOKEN ""
    #define TB_TOPIC ""
    
    // BOARD PINS
    #define SOIL_ANALOG_CHAN_0 0
    #define SOIL_ANALOG_CHAN_1 1
    #define DS18B20_PIN 3
#endif

// Include of Modules
#include "wifi_module.h"
#include "own_ds18b20.h"
#include "sleep_mgr.h"
#include "own_hd38.h"
#include "own_mqtt.h"

static const char *TAG = "ESP32_C3"; 

void app_main(void)
{
    sleep_log_wakeup_reason();

    // NVS é necessário para o Wi-Fi
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    hd38_init(SOIL_ANALOG_CHAN_0, SOIL_ANALOG_CHAN_1);
    ds18b20_init(DS18B20_PIN);
    
    
    // 3. WIFI + MQTT
    wifi_init();
    mqtt_init(TB_HOST, TB_PORT, TB_ACCESS_TOKEN);
    vTaskDelay(pdMS_TO_TICKS(1000*5));
    
    int humidity_1 = 0;
    int humidity_2 = 0;
    float temp = 0;
    
    
    ESP_LOGI(TAG, "Sensor HD-38 Inicializado com Sucesso no ESP32-C3!");
    while(1)
    {
        hd38_read_input(&humidity_1, &humidity_2);
        ESP_ERROR_CHECK(ds18b20_read_temperature(DS18B20_PIN, &temp));
        
        ESP_LOGI(TAG, "Valor Analógico (ADC 0): %0.2f%%", (1 - humidity_1/4095.0)*100);
        ESP_LOGI(TAG, "Valor Analógico (ADC 1): %0.2f%%", (1 - humidity_2/4095.0)*100);
        ESP_LOGI(TAG, "Temperatura: %.2f °C", temp);

        vTaskDelay(pdMS_TO_TICKS(1000*5));

        // Envia para o ThingsBoard
        // mqtt_send(&humidity_1, &humidity_2, &temp, TB_TOPIC);

        sleep_5_minutes(mqtt_client_value());
    }
}
