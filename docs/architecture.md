# Architecture

## Objetivo de la rama

Esta rama modela un nodo de organizacion opcional para Dominion.

Comparte con la rama principal:

- modos de juego
- `MatchConfig`
- snapshots y heartbeats
- topologia
- estado global derivado

No comparte como foco principal:

- la captura fisica local
- la UI 128x64 de campo
- la operacion por botones como interfaz central

## Capas

### `include/core/`

- `types.h`: tipos compartidos y estructuras nuevas del organizador
- `protocol.h`: `StatePacket` compatible y `OrganizerControlPacket` extensible
- `events.h`: eventos locales/remotos y eventos del organizador
- `constants.h`: limites comunes

### `src/core/`

- `distributed_state`: replica incremental de nodos y salud de red
- `match_config`: modelo comun editable
- `match_topology`: presets y reconstruccion de topologia
- `game_mode_engine`: deriva superioridad, tickets y calidad global
- `node_registry`: vista de monitorizacion de nodos conocida por el organizador
- `global_match_state`: vista enriquecida para HMI
- `control_session`: config activa, draft, cambios pendientes y cola de control
- `scheduler`: ticks periodicos

### `src/ui/`

- `ui_manager`: navegacion HMI y seleccion de pantalla
- `screen_dashboard`: vista inicial
- `screen_mode_select`: selector de modos
- `screen_match_config`: editor basico de partida
- `screen_node_monitor`: monitor de nodos
- `screen_global_status`: estado global
- `screen_confirm`: confirmaciones de control

### `src/hal/`

- `display_manager`: backend HMI provisional
- `touch_input`: capa abstracta de tactil
- `lora_manager`: transporte LoRa
- `spi_bus`: arbitraje del bus SPI compartido con LoRa y futura periferia SPI

### `src/app/`

- `app`: orquesta UI, sesion de control, replicas remotas y anuncios de red

## Flujo de datos

1. `lora_manager` recibe `StatePacket` de nodos de campo.
2. `distributed_state` replica esos snapshots sin aplicar reglas de juego.
3. `game_mode_engine` deriva el estado global compartido.
4. `node_registry` reorganiza la informacion remota para monitorizacion HMI.
5. `control_session` mantiene config activa, draft y acciones pendientes.
6. `global_match_state` enriquece la vista final con red, sync y alertas.
7. `ui_manager` construye pantallas desde el modelo.
8. `display_manager` renderiza la vista con backend HMI provisional.

## Fronteras obligatorias

- `ui_manager` no interpreta LoRa ni reglas de radio.
- `control_session` no toca hardware.
- `distributed_state` no decide superioridad.
- `game_mode_engine` no toca HMI.
- `display_manager` no conoce `MatchConfig`.
- `touch_input` no edita partida; solo produce acciones.

## Compatibilidad con la rama principal

- se mantiene `StatePacket` sin romper tamano
- se mantiene `MATCH_CONFIG_ANNOUNCE`
- se mantienen `GameModeType`, `MatchConfig` y topologia comun
- se mantiene el caracter opcional del organizador

## Estado real

Implementado:

- estructura modular completa del organizador
- mensajes de control modelados
- runtime HMI desacoplado

Pendiente:

- backend LVGL real
- tactil fisico real
- ACK/reintentos y recepcion completa de control
