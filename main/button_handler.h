/*
 * Button Handler with GPIO Interrupts and Debouncing
 */

#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include "esp_err.h"
#include "driver/gpio.h"

// Pines de los botones (cambiados temporalmente para prueba)
#define BUTTON_SI_PIN           GPIO_NUM_5
#define BUTTON_NO_PIN           GPIO_NUM_6

// Eventos de botones
typedef enum {
    BUTTON_EVENT_SI_PRESSED,
    BUTTON_EVENT_NO_PRESSED
} button_event_t;

// Callback para eventos de botones
typedef void (*button_callback_t)(button_event_t event);

/**
 * @brief Inicializar el manejador de botones
 *
 * Configura GPIO con pull-up interno, interrupciones en flanco de bajada,
 * y crea una tarea FreeRTOS para procesar eventos con debouncing.
 *
 * @param callback Función a llamar cuando se presiona un botón
 * @return ESP_OK si la inicialización es exitosa
 */
esp_err_t button_handler_init(button_callback_t callback);

/**
 * @brief Desinicializar el manejador de botones
 */
void button_handler_deinit(void);

#endif // BUTTON_HANDLER_H
