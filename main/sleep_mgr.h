#pragma once

#include <stdint.h>
#include "mqtt_client.h"

#define SLEEP_5_MIN_S (5)

/**
 * Desliga MQTT e Wi-Fi de forma limpa e coloca o ESP em deep sleep.
 * Acorda pelo timer depois de `seconds` segundos.
 *
 * ATENÇÃO: deep sleep não "continua" o código. Ao acordar, o chip
 * reinicia e roda app_main() do zero. Esta função nunca retorna.
 *
 * mqtt_client pode ser NULL se o MQTT não estiver em uso.
 */
void sleep_deep_seconds(esp_mqtt_client_handle_t mqtt_client, uint32_t seconds);

/** Atalho: dorme 5 minutos. */
static inline void sleep_5_minutes(esp_mqtt_client_handle_t mqtt_client)
{
    sleep_deep_seconds(mqtt_client, SLEEP_5_MIN_S);
}

/** Loga o motivo do boot (ligou agora / acordou pelo timer) e o contador de ciclos. */
void sleep_log_wakeup_reason(void);
