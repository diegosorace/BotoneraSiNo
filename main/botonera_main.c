/*
 * Botonera SÍ/NO con DFPlayer Mini
 * Sistema de reproducción de audio mediante botones
 */

#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "dfplayer.h"
#include "button_handler.h"

static const char *TAG = "Botonera";

/**
 * @brief Callback cuando se presiona un botón
 *
 * Esta función se llama desde el button_handler cuando se detecta
 * una pulsación válida de botón (después de debouncing).
 */
static void on_button_pressed(button_event_t event)
{
    switch (event) {
        case BUTTON_EVENT_SI_PRESSED:
            ESP_LOGI(TAG, "=== BOTÓN SÍ PRESIONADO ===");
            dfplayer_play_track(TRACK_SI);  // Reproducir 0001.mp3 - Audio "sii"
            break;

        case BUTTON_EVENT_NO_PRESSED:
            ESP_LOGI(TAG, "=== BOTÓN NO PRESIONADO ===");
            dfplayer_play_track(TRACK_NO);  // Reproducir 0004.mp3 - Audio "noo"
            break;

        default:
            ESP_LOGW(TAG, "Unknown button event: %d", event);
            break;
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  Botonera SÍ/NO con DFPlayer Mini");
    ESP_LOGI(TAG, "  ESP32-C3 + ESP-IDF v5.5.2");
    ESP_LOGI(TAG, "========================================");

    // Inicializar NVS (requerido por algunos drivers)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Inicializar DFPlayer
    ESP_LOGI(TAG, "Initializing DFPlayer...");
    ESP_ERROR_CHECK(dfplayer_init());

    // Delay para que el DFPlayer termine de inicializar
    vTaskDelay(pdMS_TO_TICKS(1000));

    // ========================================
    // TEST DE VALIDACIÓN DE AUDIOS
    // ========================================
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  VALIDACIÓN DE AUDIOS");
    ESP_LOGI(TAG, "========================================");

    ESP_LOGI(TAG, "Test 1/2: Reproduciendo 0001.mp3 (debería decir 'sii')...");
    dfplayer_play_track(TRACK_SI);
    vTaskDelay(pdMS_TO_TICKS(3000));  // Esperar 3 segundos para escuchar

    ESP_LOGI(TAG, "Test 2/2: Reproduciendo 0004.mp3 (debería decir 'noo')...");
    dfplayer_play_track(TRACK_NO);
    vTaskDelay(pdMS_TO_TICKS(3000));  // Esperar 3 segundos para escuchar

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  FIN DE VALIDACIÓN DE AUDIOS");
    ESP_LOGI(TAG, "  Si escuchaste 'sii' y luego 'noo',");
    ESP_LOGI(TAG, "  los audios están correctos!");
    ESP_LOGI(TAG, "========================================");

    // Inicializar manejo de botones
    ESP_LOGI(TAG, "Initializing button handler...");
    ESP_ERROR_CHECK(button_handler_init(on_button_pressed));

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  Sistema listo!");
    ESP_LOGI(TAG, "  Presiona los botones para reproducir");
    ESP_LOGI(TAG, "  - Botón SÍ (GPIO5): audio 'sii'");
    ESP_LOGI(TAG, "  - Botón NO (GPIO6): audio 'noo'");
    ESP_LOGI(TAG, "========================================");

    // Loop principal - monitorear heap
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10000));  // 10 segundos
        ESP_LOGI(TAG, "Free heap: %"PRIu32" bytes", esp_get_free_heap_size());
    }
}
