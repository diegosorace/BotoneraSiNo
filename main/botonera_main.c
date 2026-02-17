/*
 * Botonera SÍ/NO con DFPlayer Mini
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "dfplayer.h"
#include "button_handler.h"

static const char *TAG = "Botonera";

static void on_button_pressed(button_event_t event)
{
    switch (event) {
        case BUTTON_EVENT_SI_PRESSED:
            ESP_LOGI(TAG, "Botón SÍ presionado");
            dfplayer_play_track(TRACK_SI);
            break;
        case BUTTON_EVENT_NO_PRESSED:
            ESP_LOGI(TAG, "Botón NO presionado");
            dfplayer_play_track(TRACK_NO);
            break;
        default:
            break;
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Botonera SÍ/NO - Iniciando...");

    // Inicializar NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Inicializar DFPlayer
    ESP_ERROR_CHECK(dfplayer_init());
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Inicializar botones
    ESP_ERROR_CHECK(button_handler_init(on_button_pressed));

    ESP_LOGI(TAG, "Sistema listo - SÍ(GPIO%d) NO(GPIO%d)", BUTTON_SI_PIN, BUTTON_NO_PIN);
}
