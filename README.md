# IOP Dominion Organizer Node

Esta rama deja de estar centrada en un nodo de captura de campo y pasa a preparar un nodo de organizacion opcional para el ecosistema Dominion.

Este firmware:

- usa `ESP32-S3` como objetivo principal de la rama
- asume una HMI tactil grande como interfaz local principal
- mantiene compatibilidad conceptual con la rama principal de nodos de juego
- conserva `StatePacket`, `MatchConfig`, modos, topologia y estado global compartidos
- no convierte al organizador en dependencia obligatoria para que la partida funcione

## Que es este nodo

El nodo de organizacion actua como:

- panel de control local
- supervisor del estado global de la partida
- selector de modos de juego
- configurador de partida
- monitor de nodos
- base para futuro arbitro/controlador de campo

## Que no es

- no es un nodo de captura fisica convencional
- no toma como responsabilidad central la maquina de captura local del punto
- no define un protocolo alternativo al de la rama principal
- no obliga todavia a los nodos de campo a depender de el

## Estado real de implementacion

Implementado ya:

- `control_session` para config activa, draft, cambios pendientes y colas de control
- `node_registry` para nodos conocidos, freshness, rol, estado reportado y mismatch de config
- `global_match_state` como vista enriquecida del estado derivado por `game_mode_engine`
- `ui_manager` desacoplado del modelo con pantallas `dashboard`, `mode select`, `match config`, `node monitor`, `global status` y `confirm`
- `touch_input` abstracto como stub listo para integrar hardware tactil real
- `display_manager` como backend HMI provisional listo para sustituirse por LVGL o equivalente
- `MATCH_CONFIG_ANNOUNCE` compatible con la red actual
- estructura de mensajes de organizacion `CONFIG_PUSH`, `CONFIG_ACK`, `ORGANIZER_HEARTBEAT`, `MATCH_START`, `MATCH_STOP`, `MATCH_RESET`, `ORGANIZER_PING`, `ORGANIZER_STATUS`
- tests nativos preparados para protocolo, `control_session`, `node_registry`, enriquecimiento global y navegacion UI

Placeholder aun:

- rendering HMI real sobre panel fisico concreto
- driver tactil real
- recepcion y tratamiento completo de `OrganizerControlPacket`
- push global con ACK/reintentos reales
- flujo de arbitraje activo de campo

## Arquitectura

- `src/app/`: runtime del organizador, orquestacion de UI, control y radio
- `src/core/`: modelo comun y capas nuevas del organizador (`control_session`, `node_registry`, `global_match_state`)
- `src/hal/`: LoRa, SPI, display HMI provisional y entrada tactil abstracta
- `src/ui/`: navegacion HMI y pantallas separadas por responsabilidad
- `include/core/`: tipos, protocolo y eventos compartidos
- `include/config/`: flags, nodo, pinout y configuracion de display/HMI

La separacion importante de esta rama es:

- `distributed_state` replica la red
- `game_mode_engine` deriva estado global compartido
- `control_session` gestiona configuracion y cola de control del organizador
- `ui_manager` solo navega y renderiza modelos de pantalla

## Modos preparados

- `DOMINATION_SIMPLE`
- `CONQUEST_SUPERIORITY`
- `KING_OF_THE_HILL`
- `RUSH_OR_SECTOR`

## Build

Entornos principales:

- `organizer`
- `node1`
- `node2`
- `node3`
- `native_test`

Comandos previstos:

```bash
pio run -e organizer
pio test -e native_test
```

En este entorno de trabajo no habia `pio` disponible en `PATH`, asi que la validacion automatica no se pudo ejecutar aqui.

## Hardware asumido en esta rama

- `ESP32-S3`
- panel HMI tactil grande
- LoRa externo compatible con el ecosistema Dominion
- operacion local sin dependencia obligatoria de WiFi

Estado del hardware:

- pinout provisional
- panel tactil no fijado aun
- backend visual real pendiente de seleccion/integracion

## Implementado ya

- arquitectura HMI modular
- dashboard inicial
- selector de modos preparado
- editor/configurador basico de partida
- monitor de nodos
- vista global de partida
- cola de mensajes de control placeholder
- modo observador

## Pendiente de validacion fisica

- confirmar pinout real del `ESP32-S3` con modulo LoRa y HMI
- integrar controlador tactil concreto
- sustituir backend `hmi_stub` por LVGL o equivalente
- validar `MATCH_CONFIG_ANNOUNCE` y `ORGANIZER_HEARTBEAT` en radio real
- decidir si la HMI comparte SPI o usa bus propio definitivo

## Pendiente de endurecimiento futuro

- `CONFIG_PUSH` real con ACK/reintentos
- aplicacion remota de configuracion
- recepcion de `OrganizerControlPacket`
- telemetria de red y diagnostico extendido
- arbitraje de partida y control de campo avanzados

## Documentacion clave

- [organization-node.md](/c:/Users/erick/Documents/IOP_Dominion/docs/organization-node.md)
- [architecture.md](/c:/Users/erick/Documents/IOP_Dominion/docs/architecture.md)
- [ui-flow.md](/c:/Users/erick/Documents/IOP_Dominion/docs/ui-flow.md)
- [screen-map.md](/c:/Users/erick/Documents/IOP_Dominion/docs/screen-map.md)
- [match-configuration.md](/c:/Users/erick/Documents/IOP_Dominion/docs/match-configuration.md)
- [control-protocol.md](/c:/Users/erick/Documents/IOP_Dominion/docs/control-protocol.md)
- [lora-integration.md](/c:/Users/erick/Documents/IOP_Dominion/docs/lora-integration.md)
- [bringup-plan.md](/c:/Users/erick/Documents/IOP_Dominion/docs/bringup-plan.md)
- [troubleshooting.md](/c:/Users/erick/Documents/IOP_Dominion/docs/troubleshooting.md)
