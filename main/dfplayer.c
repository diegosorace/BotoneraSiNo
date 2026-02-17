/*
 * DFPlayer Mini (MP3-TF-I6P) Driver Implementation
 */

#include "dfplayer.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "DFPlayer";

// Estructura del comando DFPlayer (10 bytes)
typedef struct {
    uint8_t start;      // 0x7E
    uint8_t version;    // 0xFF
    uint8_t length;     // 0x06
    uint8_t cmd;        // Comando
    uint8_t feedback;   // 0x00 = sin feedback, 0x01 = con feedback
    uint8_t param_h;    // Parámetro high byte
    uint8_t param_l;    // Parámetro low byte
    uint8_t checksum_h; // Checksum high byte
    uint8_t checksum_l; // Checksum low byte
    uint8_t end;        // 0xEF
} __attribute__((packed)) dfplayer_cmd_t;

static void dfplayer_calculate_checksum(dfplayer_cmd_t *cmd)
{
    uint16_t sum = cmd->version + cmd->length + cmd->cmd +
                   cmd->feedback + cmd->param_h + cmd->param_l;
    uint16_t checksum = (uint16_t)(-(int16_t)sum);
    cmd->checksum_h = (checksum >> 8) & 0xFF;
    cmd->checksum_l = checksum & 0xFF;
}

static esp_err_t dfplayer_send_command(uint8_t command, uint16_t parameter)
{
    dfplayer_cmd_t cmd = {
        .start = 0x7E,
        .version = 0xFF,
        .length = 0x06,
        .cmd = command,
        .feedback = 0x00,
        .param_h = (parameter >> 8) & 0xFF,
        .param_l = parameter & 0xFF,
        .end = 0xEF
    };

    dfplayer_calculate_checksum(&cmd);
    uart_flush_input(DFPLAYER_UART_NUM);

    int written = uart_write_bytes(DFPLAYER_UART_NUM, &cmd, sizeof(cmd));
    if (written != sizeof(cmd)) {
        ESP_LOGE(TAG, "Failed to write all bytes: %d/%d", written, sizeof(cmd));
        return ESP_FAIL;
    }

    vTaskDelay(pdMS_TO_TICKS(100));
    return ESP_OK;
}

esp_err_t dfplayer_init(void)
{
    uart_config_t uart_config = {
        .baud_rate = DFPLAYER_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_param_config(DFPLAYER_UART_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(DFPLAYER_UART_NUM,
                                  DFPLAYER_TX_PIN,
                                  DFPLAYER_RX_PIN,
                                  UART_PIN_NO_CHANGE,
                                  UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(DFPLAYER_UART_NUM,
                                        DFPLAYER_BUF_SIZE, 0, 0, NULL, 0));

    ESP_LOGI(TAG, "UART initialized on TX:%d RX:%d", DFPLAYER_TX_PIN, DFPLAYER_RX_PIN);

    vTaskDelay(pdMS_TO_TICKS(500));

    // Reset para reindexar la SD
    dfplayer_send_command(DFPLAYER_CMD_RESET, 0);
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Seleccionar SD Card como fuente
    dfplayer_send_command(0x09, 0x02);
    vTaskDelay(pdMS_TO_TICKS(500));

    // Volumen al máximo
    dfplayer_set_volume(30);

    return ESP_OK;
}

esp_err_t dfplayer_play_track(uint16_t track_number)
{
    ESP_LOGI(TAG, "Playing track %d", track_number);
    return dfplayer_send_command(DFPLAYER_CMD_PLAY_TRACK, track_number);
}

esp_err_t dfplayer_set_volume(uint8_t volume)
{
    if (volume > 30) {
        volume = 30;
    }
    return dfplayer_send_command(DFPLAYER_CMD_SET_VOLUME, volume);
}

esp_err_t dfplayer_stop(void)
{
    return dfplayer_send_command(DFPLAYER_CMD_STOP, 0);
}

void dfplayer_deinit(void)
{
    uart_driver_delete(DFPLAYER_UART_NUM);
}
