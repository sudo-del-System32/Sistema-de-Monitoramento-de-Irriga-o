#include "own_ds18b20.h"
#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"

static adc_oneshot_unit_handle_t adc_handle;
static int hd38_level_1,hd38_level_2;

adc_oneshot_unit_handle_t hd38_init(int gpio_port_1, int gpio_port_2)
{
    hd38_level_1 = gpio_port_1;
    hd38_level_2 = gpio_port_2;

    adc_oneshot_unit_handle_t adc_handle;
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config, &adc_handle));
    
    
    adc_oneshot_chan_cfg_t adc_config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT, // Padrão de 12-bits (0 a 4095)
        .atten = ADC_ATTEN_DB_12, // Ler de 0V a 3.3V (Ideal alimentação = 3.3V)
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, hd38_level_1, &adc_config));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, hd38_level_2, &adc_config));
    
    return adc_handle;
}

void hd38_read_input(int *humidity_1, int *humidity_2)
{
    ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, hd38_level_1, humidity_1));
    ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, hd38_level_2, humidity_2));

}