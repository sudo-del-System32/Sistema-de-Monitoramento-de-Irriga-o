#include "esp_event.h"
#include "mqtt_client.h"

void mqtt_event_handler(void *args, esp_event_base_t base, int32_t event_id, void *event_data);

void mqtt_init(const char* host, const int port, const char* access_token);

void mqtt_send(int *humidity_1, int *humidity_2, float *temp, const char *topic);

esp_mqtt_client_handle_t mqtt_client_value(void);
