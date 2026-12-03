#include "own_mqtt.h"

#include "esp_event.h"
#include "esp_log.h"
#include "mqtt_client.h"

esp_mqtt_client_handle_t mqtt_client = NULL;
static volatile bool mqtt_connected = false;
static const char *TAG = "MQTT"; 

// ---------- MQTT ----------
void mqtt_event_handler(void *args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "Conectado ao ThingsBoard");
        mqtt_connected = true;
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "MQTT desconectado");
        mqtt_connected = false;
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGE(TAG, "Erro MQTT");
        break;
    default:
        break;
    }
}

void mqtt_init(const char* host, const int port, const char* access_token)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = host,
        .broker.address.port = port,
        .credentials.username = access_token,   // Access Token = username, sem senha
    };
    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(mqtt_client);
}


void mqtt_send(int *humidity_1, int *humidity_2, float *temp, const char *topic)
{
    if (mqtt_connected) {
    char payload[128];

    // Response to the MQTT server
    snprintf(payload, sizeof(payload), "{"
    "\"raw_analog_value_0\":%0.2f,"
    "\"raw_analog_value_1\":%0.2f,"
    "\"temperature\":%0.2f"
    "}", 
    ((1 - *humidity_1/4095.0)*100), ((1 - *humidity_2/4095.0)*100), *temp);

    int msg_id = esp_mqtt_client_publish(mqtt_client, topic, payload, 0, 1, 0);
    ESP_LOGI(TAG, "Publicado (id=%d): %s", msg_id, payload);

    } else {
        ESP_LOGW(TAG, "MQTT ainda não conectado, pulando envio");
    }

}

esp_mqtt_client_handle_t mqtt_client_value(void)
{
    return mqtt_client;
}