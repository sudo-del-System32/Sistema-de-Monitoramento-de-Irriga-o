#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"

adc_oneshot_unit_handle_t hd38_init(int gpio_port_1, int gpio_port_2);

void hd38_read_input(int *humidity_1, int *humidity_2);
