/*
 * Button Handler Implementation - POLLING MODE
 * Lee el estado de los botones periódicamente (sin interrupciones)
 */

#include "button_handler.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <inttypes.h>

static const char *TAG = "ButtonHandler";

static button_callback_t user_callback = NULL;
static TaskHandle_t button_task_handle = NULL;

// Configuración de polling y debouncing
#define POLL_INTERVAL_MS        10      // Leer botones cada 10ms
#define DEBOUNCE_TIME_MS        50      // 50ms de debounce

/**
 * @brief Task que lee el estado de los botones periódicamente
 */
static void button_task(void* arg)
{
    static uint32_t last_press_time[2] = {0, 0}; // Para cada botón
    static uint8_t last_state[2] = {1, 1};       // Estados anteriores (1 = no presionado)

    ESP_LOGI(TAG, "Button polling task started");

    while (1) {
        uint32_t current_time = xTaskGetTickCount();

        // Leer estado del botón SÍ (GPIO 5)
        uint8_t si_state = gpio_get_level(BUTTON_SI_PIN);

        if (si_state == 0 && last_state[0] == 1) {  // Flanco de bajada (presionado)
            uint32_t time_diff = current_time - last_press_time[0];
            if (time_diff > pdMS_TO_TICKS(DEBOUNCE_TIME_MS)) {
                ESP_LOGI(TAG, "Button SI on GPIO %d pressed", BUTTON_SI_PIN);
                if (user_callback != NULL) {
                    user_callback(BUTTON_EVENT_SI_PRESSED);
                }
                last_press_time[0] = current_time;
            }
        }
        last_state[0] = si_state;

        // Leer estado del botón NO (GPIO 6)
        uint8_t no_state = gpio_get_level(BUTTON_NO_PIN);

        if (no_state == 0 && last_state[1] == 1) {  // Flanco de bajada (presionado)
            uint32_t time_diff = current_time - last_press_time[1];
            if (time_diff > pdMS_TO_TICKS(DEBOUNCE_TIME_MS)) {
                ESP_LOGI(TAG, "Button NO on GPIO %d pressed", BUTTON_NO_PIN);
                if (user_callback != NULL) {
                    user_callback(BUTTON_EVENT_NO_PRESSED);
                }
                last_press_time[1] = current_time;
            }
        }
        last_state[1] = no_state;

        // Esperar antes de la próxima lectura
        vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
    }
}

esp_err_t button_handler_init(button_callback_t callback)
{
    user_callback = callback;

    // Configurar GPIOs como entrada con pull-up (sin interrupciones)
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,      // SIN interrupciones
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = (1ULL << BUTTON_SI_PIN) | (1ULL << BUTTON_NO_PIN),
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&io_conf));

    // Crear task de polling de botones
    BaseType_t ret = xTaskCreate(button_task, "button_poll_task", 2048, NULL,
                                 10, &button_task_handle);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create button task");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Button handler initialized in POLLING mode (SI:GPIO%d, NO:GPIO%d)",
             BUTTON_SI_PIN, BUTTON_NO_PIN);

    return ESP_OK;
}

void button_handler_deinit(void)
{
    if (button_task_handle != NULL) {
        vTaskDelete(button_task_handle);
    }

    ESP_LOGI(TAG, "Button handler deinitialized");
}
