# Architecture

## Vision global

Cada nodo ejecuta el mismo firmware base sobre ESP32, pero conserva autoridad exclusiva sobre su estado fisico local. El sistema distribuido replica snapshots y deriva estado global de partida, sin meter consenso fuerte ni control remoto directo del punto.

Objetivos:

- separar logica local, capa distribuida, motor de modos, HAL y UI
- soportar varios modos en el mismo firmware
- soportar topologia y numero de nodos activos configurables
- permitir seleccion local del modo si no existe nodo organizador
- dejar preparado el futuro soporte de organizacion sin volverlo obligatorio

## Capas

### `include/config/`

- pinout
- hardware fijo
- tiempos locales y distribuidos
- flags de compilacion
- defaults por nodo

### `include/core/`

- `types.h`: estados locales, remotos, `MatchConfig`, topologia, disponibilidad de objetivos y estado global
- `events.h`: eventos locales y remotos separados
- `protocol.h`: payload binario y tipos de mensaje
- `constants.h`: limites y dimensiones fijas

### `src/core/`

- `state_machine`: comportamiento fisico local del punto
- `game_logic`: botones, estado local, salidas y broadcast local
- `token_system`: drenado local del punto
- `distributed_state`: registro remoto incremental y salud de comunicaciones
- `match_config`: defaults, nodos activos y topologia
- `game_mode_engine`: interpretacion global del modo, superioridad, disponibilidad, tickets y victoria
- `local_mode_selector`: selector local simple con botones
- `scheduler`: ticks periodicos

### `src/hal/`

- transporte LoRa
- display
- SPI compartido
- botones y salidas

### `src/ui/`

- pantalla principal
- pantalla de captura
- resumen remoto
- selector local de modo

### `src/app/`

- arranque
- self-test
- selector local
- polling LoRa
- scheduler
- conexion entre estado local, remoto y global

## Flujo de datos

1. `buttons` alimenta `game_logic`.
2. `state_machine` decide solo el punto local.
3. `distributed_state` replica otros nodos y mantiene conectividad.
4. `match_config` define nodos activos, topologia y modo.
5. `game_mode_engine` deriva superioridad, disponibilidad de objetivos, tickets, victoria y degradacion global.
6. `app` decide que enviar por radio y que renderizar en pantalla.

## Fronteras obligatorias

- `state_machine` no conoce modos globales
- `game_mode_engine` no toca pines ni drivers
- `lora_manager` no interpreta reglas de juego
- `distributed_state` no altera el punto local
- el selector local cambia `MatchConfig`, no la maquina de estados
- la victoria de `ESCALATION` sale del estado global derivado, no de eventos fisicos locales aislados
- la deshabilitacion progresiva de objetivos no se modela como fallo de hardware ni como perdida de comunicacion

## Escalabilidad actual

- maximo interno: `8` nodos
- visible en UI a la vez: `3` remotos por limitacion de LCD
- hardware actualmente previsto: `3` nodos de juego y posible `4o` organizador

## Decisiones clave

- single-writer por estado local: cada nodo publica solo su punto
- agregacion global determinista y local a cada nodo
- `ESCALATION` usa mayoria directa en mapas pequenos y superioridad sostenida en mapas grandes
- la disponibilidad de objetivo se deriva globalmente y se mantiene separada de owner y conectividad
- degradacion explicita cuando faltan snapshots de nodos activos
- configuracion de partida anunciada por radio como resumen, no aun como sincronizacion obligatoria
