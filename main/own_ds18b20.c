#include "own_ds18b20.h"

#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_sys.h"   // esp_rom_delay_us
#include "esp_log.h"

static const char *TAG = "DS18B20";

// Comandos do DS18B20
#define CMD_SKIP_ROM        0xCC
#define CMD_CONVERT_T       0x44
#define CMD_READ_SCRATCHPAD 0xBE

// Protege os trechos de microssegundos contra interrupções/troca de task
static portMUX_TYPE s_ow_mux = portMUX_INITIALIZER_UNLOCKED;

// Em open-drain: nível 0 puxa a linha para GND, nível 1 "solta" (o pull-up leva a 3.3V)
static inline void ow_low(gpio_num_t pin)     { gpio_set_level(pin, 0); }
static inline void ow_release(gpio_num_t pin) { gpio_set_level(pin, 1); }
static inline int  ow_sample(gpio_num_t pin)  { return gpio_get_level(pin); }

// ---------- Camada 1-Wire (bit-banging) ----------

/** Pulso de reset. Retorna true se algum sensor respondeu com "presence". */
static bool ow_reset(gpio_num_t pin)
{
    bool present;

    portENTER_CRITICAL(&s_ow_mux);
    ow_low(pin);
    esp_rom_delay_us(480);          // reset: linha em 0 por >= 480 us
    ow_release(pin);
    esp_rom_delay_us(70);           // espera o sensor responder
    present = (ow_sample(pin) == 0); // sensor puxa para 0 = presente
    portEXIT_CRITICAL(&s_ow_mux);

    esp_rom_delay_us(410);          // completa a janela de presence
    return present;
}

static void ow_write_bit(gpio_num_t pin, int bit)
{
    portENTER_CRITICAL(&s_ow_mux);
    ow_low(pin);
    if (bit) {
        esp_rom_delay_us(6);        // bit 1: pulso curto
        ow_release(pin);
        esp_rom_delay_us(64);
    } else {
        esp_rom_delay_us(60);       // bit 0: pulso longo
        ow_release(pin);
        esp_rom_delay_us(10);
    }
    portEXIT_CRITICAL(&s_ow_mux);
}

static int ow_read_bit(gpio_num_t pin)
{
    int bit;

    portENTER_CRITICAL(&s_ow_mux);
    ow_low(pin);
    esp_rom_delay_us(6);            // inicia o slot de leitura
    ow_release(pin);
    esp_rom_delay_us(9);
    bit = ow_sample(pin);           // amostra dentro dos primeiros 15 us
    portEXIT_CRITICAL(&s_ow_mux);

    esp_rom_delay_us(55);
    return bit;
}

static void ow_write_byte(gpio_num_t pin, uint8_t byte)
{
    for (int i = 0; i < 8; i++) {   // LSB primeiro
        ow_write_bit(pin, byte & 0x01);
        byte >>= 1;
    }
}

static uint8_t ow_read_byte(gpio_num_t pin)
{
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) {
        if (ow_read_bit(pin)) {
            byte |= (1 << i);
        }
    }
    return byte;
}

/** CRC-8 Dallas/Maxim (polinômio x^8 + x^5 + x^4 + 1). */
static uint8_t ow_crc8(const uint8_t *data, int len)
{
    uint8_t crc = 0;
    for (int i = 0; i < len; i++) {
        uint8_t in = data[i];
        for (int b = 0; b < 8; b++) {
            uint8_t mix = (crc ^ in) & 0x01;
            crc >>= 1;
            if (mix) {
                crc ^= 0x8C;
            }
            in >>= 1;
        }
    }
    return crc;
}

// ---------- API pública ----------

esp_err_t ds18b20_init(gpio_num_t pin)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << pin,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,  // open-drain: pode ler e escrever no mesmo pino
        .pull_up_en = GPIO_PULLUP_ENABLE,   // ajuda, mas NÃO substitui o 4.7kΩ externo
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) {
        return err;
    }
    ow_release(pin);

    if (!ow_reset(pin)) {
        ESP_LOGE(TAG, "Nenhum DS18B20 encontrado no GPIO %d (confira o pull-up de 4.7k)", pin);
        return ESP_ERR_NOT_FOUND;
    }
    ESP_LOGI(TAG, "DS18B20 detectado no GPIO %d", pin);
    return ESP_OK;
}

esp_err_t ds18b20_read_temperature(gpio_num_t pin, float *temp_c)
{
    // 1) Manda converter
    if (!ow_reset(pin)) {
        return ESP_ERR_NOT_FOUND;
    }
    ow_write_byte(pin, CMD_SKIP_ROM);
    ow_write_byte(pin, CMD_CONVERT_T);

    // 2) Espera a conversão (12 bits = até 750 ms). vTaskDelay libera a CPU.
    vTaskDelay(pdMS_TO_TICKS(750));

    // 3) Lê o scratchpad (9 bytes: 8 de dados + 1 de CRC)
    if (!ow_reset(pin)) {
        return ESP_ERR_NOT_FOUND;
    }
    ow_write_byte(pin, CMD_SKIP_ROM);
    ow_write_byte(pin, CMD_READ_SCRATCHPAD);

    uint8_t sp[9];
    for (int i = 0; i < 9; i++) {
        sp[i] = ow_read_byte(pin);
    }

    if (ow_crc8(sp, 8) != sp[8]) {
        ESP_LOGW(TAG, "CRC inválido");
        return ESP_ERR_INVALID_CRC;
    }

    // 4) Bytes 0 e 1 = temperatura em complemento de dois, resolução 1/16 °C
    int16_t raw = (int16_t)((sp[1] << 8) | sp[0]);
    *temp_c = raw / 16.0f;

    // 85.0 °C é o valor de power-on: a conversão não aconteceu de fato
    if (raw == 0x0550) {
        ESP_LOGW(TAG, "Leitura 85.0 °C (valor de reset) — verifique a alimentação do sensor");
    }
    return ESP_OK;
}
