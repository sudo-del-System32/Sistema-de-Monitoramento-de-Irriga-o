#pragma once

#include "esp_err.h"
#include "driver/gpio.h"

/*
 * Driver mínimo para UM sensor DS18B20 no barramento 1-Wire
 * (usa o comando SKIP ROM, então só funciona com um sensor por pino).
 *
 * Ligação:
 *   DS18B20 VDD  -> 3.3V
 *   DS18B20 GND  -> GND
 *   DS18B20 DQ   -> GPIO escolhido + resistor de 4.7kΩ para 3.3V (obrigatório)
 *
 * Não use modo parasita (VDD no GND) com este driver.
 */

/** Configura o GPIO como open-drain e verifica se o sensor responde. */
esp_err_t ds18b20_init(gpio_num_t pin);

/**
 * Faz uma conversão (12 bits, ~750 ms) e devolve a temperatura em °C.
 * Retorna:
 *   ESP_OK               leitura válida
 *   ESP_ERR_NOT_FOUND    nenhum sensor respondeu ao reset
 *   ESP_ERR_INVALID_CRC  dados corrompidos (fio longo, mau contato, falta do pull-up)
 */
esp_err_t ds18b20_read_temperature(gpio_num_t pin, float *temp_c);
