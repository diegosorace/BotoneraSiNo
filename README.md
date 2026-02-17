# BotoneraSiNo

Sistema de botonera con dos botones fisicos que reproducen audio ("sii" / "noo") a traves de un modulo DFPlayer Mini, controlado por un microcontrolador ESP32-C3 usando ESP-IDF v5.5.2.

## Arquitectura de Hardware

```mermaid
graph TB
    subgraph Alimentacion
        USB["USB-C / 5V"]
    end

    subgraph MCU["ESP32-C3"]
        GPIO10["GPIO 10"]
        GPIO9["GPIO 9"]
        GPIO21["GPIO 21 (TX)"]
        GPIO20["GPIO 20 (RX)"]
    end

    subgraph DFP["DFPlayer Mini (MP3-TF-I6P)"]
        RX_PIN["RX (Pin 2)"]
        TX_PIN["TX (Pin 3)"]
        SPK1["SPK_1 (Pin 6)"]
        SPK2["SPK_2 (Pin 8)"]
        SD["microSD Slot"]
    end

    BTN_SI["Boton SI"]
    BTN_NO["Boton NO"]
    SPK["Parlante 8 ohm"]
    SDCARD["microSD FAT32"]

    USB --> MCU
    USB --> DFP

    BTN_SI --- GPIO10
    BTN_SI --- GND1["GND"]
    BTN_NO --- GPIO9
    BTN_NO --- GND2["GND"]

    GPIO21 -->|"UART TX"| RX_PIN
    GPIO20 <--|"UART RX"| TX_PIN

    SPK1 --- SPK
    SPK2 --- SPK
    SDCARD --- SD
```

## Conexiones

### ESP32-C3 a DFPlayer Mini

| ESP32-C3 | DFPlayer Mini | Funcion |
|----------|---------------|---------|
| GPIO 21  | RX (Pin 2)    | UART TX (ESP -> DFPlayer) |
| GPIO 20  | TX (Pin 3)    | UART RX (DFPlayer -> ESP) |
| 5V / VIN | VCC (Pin 1)   | Alimentacion |
| GND      | GND (Pin 7)   | Tierra comun |

### Botones

| Boton | GPIO | Configuracion |
|-------|------|---------------|
| SI    | 10   | Pull-up interno, activo en bajo |
| NO    | 9    | Pull-up interno, activo en bajo |

Cada boton conecta el GPIO a GND cuando se presiona.

### DFPlayer Mini a Parlante

| DFPlayer Mini | Parlante |
|---------------|----------|
| SPK_1 (Pin 6) | Terminal + |
| SPK_2 (Pin 8) | Terminal - |

## Arquitectura de Software

```mermaid
graph TD
    subgraph "FreeRTOS"
        MAIN["app_main()"]
        TASK["button_poll_task<br/>Stack: 4096 bytes<br/>Prioridad: 10<br/>Polling: 10ms"]
    end

    subgraph "botonera_main.c"
        INIT["Inicializacion"]
        CB["on_button_pressed()<br/>Callback"]
    end

    subgraph "button_handler.c"
        GPIO_CFG["GPIO Config<br/>Pull-up, Input"]
        POLL["Polling Loop<br/>Debounce: 50ms"]
    end

    subgraph "dfplayer.c"
        UART["UART Driver<br/>9600 baud, 8N1"]
        CMD["Protocolo 10 bytes<br/>Checksum complemento a 2"]
    end

    MAIN --> INIT
    INIT -->|"dfplayer_init()"| UART
    INIT -->|"button_handler_init(callback)"| GPIO_CFG
    GPIO_CFG --> TASK
    TASK --> POLL
    POLL -->|"Flanco de bajada detectado"| CB
    CB -->|"dfplayer_play_track()"| CMD
    CMD -->|"uart_write_bytes()"| UART
```

## Diagrama de Secuencia

```mermaid
sequenceDiagram
    participant BTN as Boton Fisico
    participant GPIO as GPIO (Pull-up)
    participant POLL as button_poll_task
    participant CB as on_button_pressed()
    participant DFP as dfplayer.c
    participant UART as UART1
    participant MOD as DFPlayer Mini
    participant SPK as Parlante

    Note over POLL: Loop cada 10ms

    BTN->>GPIO: Presion (conecta a GND)
    GPIO->>POLL: gpio_get_level() = 0
    POLL->>POLL: Verificar debounce (>50ms)
    POLL->>CB: user_callback(BUTTON_EVENT_SI_PRESSED)
    CB->>DFP: dfplayer_play_track(1)
    DFP->>DFP: Construir paquete 10 bytes + checksum
    DFP->>UART: uart_write_bytes()
    UART->>MOD: 7E FF 06 03 00 00 01 xx xx EF
    MOD->>MOD: Leer 0001.mp3 de SD
    MOD->>SPK: Audio "sii"
```

## Protocolo DFPlayer Mini

Cada comando es un paquete de 10 bytes enviado por UART a 9600 baud:

```
Byte:  [0]   [1]   [2]   [3]   [4]     [5]     [6]     [7]     [8]     [9]
       0x7E  0xFF  0x06  CMD   FBACK   PAR_H   PAR_L   CS_H    CS_L    0xEF
       Start Ver   Len   Cmd   Feedbk  Param   Param   Check   Check   End
                               0x00    High    Low     High    Low
```

**Checksum**: Complemento a 2 de la suma de bytes 1-6.

```
checksum = -(Version + Length + Cmd + Feedback + Param_H + Param_L)
```

### Comandos utilizados

| Comando | Hex  | Parametro | Descripcion |
|---------|------|-----------|-------------|
| Play    | 0x03 | N track   | Reproduce track N (1-255) |
| Volume  | 0x06 | 0-30      | Ajusta volumen |
| Reset   | 0x0C | 0         | Reinicia modulo, reindexa SD |
| Source  | 0x09 | 0x02      | Selecciona SD card como fuente |
| Stop    | 0x16 | 0         | Detiene reproduccion |

## Estructura del Proyecto

```
BotoneraSiNo/
├── CMakeLists.txt              # Build config ESP-IDF
├── README.md                   # Este archivo
├── .gitignore
├── .mcp.json                   # Config MCP server para SD card
├── main/
│   ├── CMakeLists.txt          # Registro de componentes
│   ├── botonera_main.c         # App principal, callback de botones
│   ├── button_handler.c        # Polling de GPIOs con debounce
│   ├── button_handler.h        # Pines, eventos, callback type
│   ├── dfplayer.c              # Driver UART para DFPlayer
│   └── dfplayer.h              # Comandos, config, tracks
└── mcp_sd_tools/
    └── server.py               # MCP server para gestionar SD card
```

## Preparacion de la Tarjeta SD

### Formato requerido

- **Filesystem**: FAT32
- **Archivos en la raiz**:

| Archivo    | Contenido | Track |
|------------|-----------|-------|
| 0001.mp3   | Audio "sii" | 1   |
| 0002.mp3   | Audio "noo" | 2   |

### Formato de audio compatible

El DFPlayer Mini es sensible al formato. Los MP3 deben cumplir:

| Parametro   | Valor requerido |
|-------------|-----------------|
| Codec       | MP3 (MPEG Layer 3) |
| Bitrate     | 32 kbps CBR |
| Sample rate | 22050 Hz |
| Canales     | Mono |
| Tags ID3v2  | Ninguno |
| Xing header | Ninguno |

### Re-encodear con ffmpeg

```bash
ffmpeg -y -i input.mp3 \
  -codec:a libmp3lame \
  -b:a 32k \
  -ar 22050 \
  -ac 1 \
  -id3v2_version 0 \
  -write_xing 0 \
  output.mp3
```

### MCP Server incluido

El proyecto incluye un MCP server (`mcp_sd_tools/server.py`) que permite gestionar la SD card directamente desde Claude Code:

- `find_sd_card` - Detectar volumenes externos montados
- `list_sd_files` - Listar archivos en la SD
- `get_audio_info` - Verificar formato de un MP3 con ffprobe
- `reencode_for_dfplayer` - Re-encodear MP3 con parametros compatibles
- `copy_to_sd` - Copiar archivo a la SD
- `delete_file` - Eliminar archivo de la SD
- `eject_sd` - Expulsar SD de forma segura

## Compilacion y Flasheo

### Requisitos

- ESP-IDF v5.5.2
- Python 3.x
- Cable USB-C al ESP32-C3

### Comandos

```bash
# Compilar
idf.py build

# Flashear y monitorear
idf.py flash monitor

# Solo monitorear (Ctrl+] para salir)
idf.py monitor
```

## Troubleshooting

### El DFPlayer no reproduce audio

1. **Verificar conexiones UART**: TX del ESP (GPIO 21) debe ir a RX del DFPlayer, y viceversa (cruzadas)
2. **SD card sucia**: Eliminar archivos `._*` (basura de macOS) y carpetas duplicadas. El DFPlayer indexa por orden FAT, no por nombre
3. **Formato MP3 incompatible**: Re-encodear con los parametros exactos (32kbps CBR, 22050Hz, mono, sin ID3v2)
4. **LED parpadea rapido**: Error interno del DFPlayer. Hacer power cycle (desconectar VCC, esperar 10s, reconectar)

### Los botones no responden

1. **Verificar conexion**: Cada boton debe ir de GPIO a GND (activo en bajo con pull-up interno)
2. **GPIOs problematicos**: En ESP32-C3, los GPIO 3-8 pueden tener conflictos por strapping pins. Usar GPIO 9 y 10

### Solo un audio funciona

1. **Archivos duplicados en la SD**: El DFPlayer se confunde si hay copias en multiples carpetas. Mantener SOLO los archivos necesarios en la raiz
2. **Orden de copia FAT**: Copiar 0001.mp3 primero, luego 0002.mp3. El DFPlayer asigna tracks por orden de escritura en FAT, no por nombre
