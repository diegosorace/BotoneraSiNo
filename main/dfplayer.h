/*
 * DFPlayer Mini (MP3-TF-I6P) Driver for ESP32-C3
 * UART Serial Communication Driver
 */

#ifndef DFPLAYER_H
#define DFPLAYER_H

#include <stdint.h>
#include "esp_err.h"

// Comandos del DFPlayer Mini
#define DFPLAYER_CMD_PLAY_TRACK    0x03
#define DFPLAYER_CMD_SET_VOLUME    0x06
#define DFPLAYER_CMD_RESET         0x0C
#define DFPLAYER_CMD_PLAY          0x0D
#define DFPLAYER_CMD_PAUSE         0x0E
#define DFPLAYER_CMD_STOP          0x16

// Configuración de hardware
#define DFPLAYER_UART_NUM          UART_NUM_1
#define DFPLAYER_TX_PIN            21
#define DFPLAYER_RX_PIN            20
#define DFPLAYER_BAUD_RATE         9600
#define DFPLAYER_BUF_SIZE          256

// Pistas de audio
#define TRACK_SI                   1    // 0001.mp3 - Audio "sii"
#define TRACK_NO                   2    // 0002.mp3 - Audio "noo"

/**
 * @brief Inicializar el módulo DFPlayer Mini
 *
 * Configura UART a 9600 bps, 8N1
 * Establece volumen inicial al 50% (15 de 30)
 *
 * @return ESP_OK si la inicialización es exitosa
 */
esp_err_t dfplayer_init(void);

/**
 * @brief Reproducir una pista específica
 *
 * @param track_number Número de pista a reproducir (1-255)
 * @return ESP_OK si el comando se envió correctamente
 */
esp_err_t dfplayer_play_track(uint16_t track_number);

/**
 * @brief Ajustar el volumen del DFPlayer
 *
 * @param volume Nivel de volumen (0-30)
 * @return ESP_OK si el comando se envió correctamente
 */
esp_err_t dfplayer_set_volume(uint8_t volume);

/**
 * @brief Detener la reproducción actual
 *
 * @return ESP_OK si el comando se envió correctamente
 */
esp_err_t dfplayer_stop(void);

/**
 * @brief Desinicializar el driver DFPlayer
 */
void dfplayer_deinit(void);

#endif // DFPLAYER_H
