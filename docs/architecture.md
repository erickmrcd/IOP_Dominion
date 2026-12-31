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

El servicio de configuracion Bluetooth sigue la misma separacion: `core` contiene
`runtime_settings`, parametros locales, framing, codec y politica de acceso;
`hal` contiene BluetoothSerial y almacenamiento NVS; `app` autentica y coordina
guardados/reset en el loop. Los callbacks Bluetooth solo transportan bytes.
La app Kotlin vive en `android/DominionControl`, separada del firmware PlatformIO.
No cambia el papel del organizador. Ver [bluetooth-control.md](bluetooth-control.md).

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

1. HAL lee `buttons` y `keypad_manager`; `control_inputs` combina boton/tecla por equipo (`*` azul, `#` rojo), conserva flancos y mide el hold para `game_logic` y el selector.
2. `state_machine` decide solo el punto local.
3. `distributed_state` replica otros nodos y mantiene conectividad.
4. `match_config` define nodos activos, topologia y modo.
5. `game_mode_engine` deriva superioridad, disponibilidad de objetivos, tickets, victoria y degradacion global.
6. `app` decide que enviar por radio y que renderizar en pantalla.

## Fronteras obligatorias

En `DATA_DOWNLOAD`, `core/download_mission` mantiene estados y tiempos locales
sin GPIO. `ui/mission_input` interpreta las teclas como coordenadas/clave y
`ui/screen_mission` construye las ocho filas. `app` coordina estos componentes
con HAL de entradas, LCD y LoRa. `state_machine` conserva solo la captura.
La configuracion por nodo selecciona `include/config/mission_config.h`; las
ubicaciones del plano no son replicas de nodos de radio.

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

## Componentes de la plataforma

| Componente | Estado | Responsabilidad e interfaz |
| --- | --- | --- |
| IOP Dominion Core | Implementado, con validación física parcial | Firmware de campo, captura local y motor de modos. LoRa replica estado entre nodos. Bluetooth SPP ofrece configuración y diagnóstico en proximidad. |
| IOP Dominion Control | Implementado, con validación física parcial | Cliente Android de configuración, telemetría y OTA firmada por Bluetooth. Se adapta a las capacidades que anuncia el firmware. |
| IOP Dominion Console | Implementado, con validación física parcial | Instalación y provisión USB, perfiles, diagnóstico y distribución para Windows. La actualización desde GitHub es opcional para usar la consola. |
| IOP Dominion Command Center | Planificado | Monitorización y gestión de partidas desde la red local del evento. Consumiría telemetría mediante un adaptador del nodo organizador y enviaría comandos explícitos y autorizados. |
| IOP Dominion Studio | Planificado | Edición visual de misiones, condiciones, eventos, acciones y objetivos. Exportaría archivos de misión versionados para validarlos, simularlos y desplegarlos. |
| IOP Dominion Simulator | Planificado | Ejecutaría la lógica portable del Core con reloj y red controlados para reproducir partidas, pérdida de paquetes, desconexiones y reinicios. |
| IOP Dominion Analytics | Planificado | Importaría registros locales para reconstruir cronologías, estadísticas e informes por partida. |

El Core conserva la autoridad sobre la captura física y ejecuta la partida
sin Internet. El nodo organizador y la futura red local de gestión deben
conservar esa propiedad cuando un servicio quede fuera de alcance. Las
estaciones de trabajo intercambiarían perfiles, misiones y registros mediante
archivos versionados. Las operaciones de actualización y exportación
permitirían almacenamiento local y transferencia manual. Los contratos de
misión, comandos y eventos se definirán antes de implementar estos módulos.
