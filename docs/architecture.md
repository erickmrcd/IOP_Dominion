# Architecture

## Vision global

El repositorio queda organizado para un nodo ESP32 que comparte una sola base de firmware entre varios puntos de juego. Cada build cambia solo configuracion de nodo, nunca la arquitectura.

Objetivos de la arquitectura:

- pinout y tiempos centralizados
- SPI compartido controlado desde un solo punto
- juego desacoplado del hardware
- UI sobria para 128x64 monocroma
- bring-up incremental por fases
- minima necesidad de refactor cuando llegue el material

## Capas

### `include/config/`

Punto de verdad para:

- pinout ESP32 provisional
- perfil de nodo
- tiempos globales
- flags de compilacion
- supuestos de hardware

### `include/core/`

Contratos del dominio:

- tipos de estado
- eventos
- protocolo LoRa
- constantes compartidas

### `src/core/`

Nucleo de negocio:

- `state_machine`: estados y transiciones explicitas
- `game_logic`: coordinacion local, eventos, remoto y broadcast
- `token_system`: drenado y reinicio de tokens
- `scheduler`: ticks de entrada, logica, pantalla y heartbeat

Esta capa no debe hablar con pines, SPI ni librerias concretas.

### `src/hal/`

Adaptacion al hardware:

- `spi_bus`: arbitraje del bus SPI compartido
- `display_manager`: wrapper del LCD12864-06D con U8g2/U8x8
- `lora_manager`: wrapper del RA-02/SX1278
- `buttons`, `status_led`, `outputs`, `buzzer`

La HAL encapsula librerias de terceros y detalles electricos.

### `src/ui/`

Layouts para la pantalla 128x64:

- arranque
- estado principal
- progreso/captura
- resumen remoto

### `src/board/`

Flujo de integracion fisica:

- `board_init`: estado seguro y bring-up del nodo
- `self_test`: rutina guiada de bancada

### `src/app/`

Orquestacion del firmware:

- secuencia de arranque
- deteccion de self-test
- paso a runtime normal
- coordinacion de scheduler, HAL y core

## Dependencias permitidas

Direccion de dependencias:

`app -> board -> hal -> core contracts`

`app -> core`

`ui -> core contracts`

`core` no depende de `hal`.

## Decisiones clave

- Un unico `SpiBus` conoce el bus compartido entre display y LoRa.
- `DisplayManager` y `LoRaManager` dependen de `SpiBus`, no se gestionan por libre.
- La capa de protocolo esta en `include/core/protocol.h`; `lora_manager` solo transporta bytes.
- La configuracion por nodo vive en `node_config.h`; no se dispersa por `cpp`.
- El modo self-test es parte del firmware, no un sketch separado.
