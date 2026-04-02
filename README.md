# IOP Dominion - HMI Control Node

`feature/hmi-control-node` documenta y desarrolla el firmware del nodo de organizacion. La rama cubre supervision global, configuracion de partida, monitor HMI y plano central de control sobre el modelo comun del sistema.

## Objetivo de la rama

La rama concentra la capa central de organizacion:

- interfaz local de operacion
- configuracion de partida
- monitor global de nodos y estado derivado
- mensajes de control y supervision
- integracion del organizador con el protocolo comun

## Rol del nodo de organizacion

El nodo de organizacion ejecuta las funciones centrales del sistema:

- configuracion y publicacion de `MatchConfig`
- supervision del estado de red
- monitor de nodos conocidos
- presentacion HMI del estado global
- generacion de acciones de control

Los nodos de campo conservan captura y señalizacion local. El organizador concentra coordinacion, visibilidad global y operacion HMI.

## Hardware previsto

La rama se apoya en:

- `ESP32-S3 DevKitC-1` como entorno `organizer`
- HMI tactil de formato grande
- radio LoRa integrada en el mismo dominio Dominion
- operacion local sin dependencia de WiFi

La definicion electrica, el panel y el controlador tactil permanecen en validacion fisica.

## Alcance funcional

La rama implementa:

- sesion de control con configuracion activa y borrador de configuracion
- registro de nodos con freshness, rol y mismatch de configuracion
- vista global enriquecida a partir de `game_mode_engine`
- navegacion HMI por pantallas de dashboard, configuracion, monitor y estado global
- mensajes base de organizacion para configuracion y control

La captura fisica de puntos y la UI de campo permanecen en `feature/game-nodes-core`.

## Relacion con la rama de nodos

La integracion entre ramas se apoya en elementos comunes:

- `StatePacket`
- `MatchConfig`
- `GameModeType`
- topologia de partida
- `distributed_state`
- `game_mode_engine`
- protocolo LoRa compartido

`feature/game-nodes-core` resuelve captura local y estado de punto. `feature/hmi-control-node` resuelve supervision central, HMI y control de partida.

## Arquitectura

- `src/app/`: runtime del organizador y orquestacion general
- `src/core/control_session.*`: configuracion activa, draft y cola de control
- `src/core/node_registry.*`: nodos conocidos, freshness y mismatch
- `src/core/global_match_state.*`: estado global enriquecido
- `src/ui/ui_manager.*`: navegacion y coordinacion de pantallas
- `src/ui/screen_*.cpp`: `dashboard`, `mode_select`, `match_config`, `node_monitor`, `global_status` y `confirm`
- `src/hal/display_manager.*`: backend de display del organizador
- `src/hal/touch_input.*`: capa de entrada tactil
- `include/core/`: protocolo, tipos y eventos compartidos
- `include/config/`: configuracion del organizador y hardware asociado

## Estado real de implementacion

Implementado:

- `control_session`
- `node_registry`
- `global_match_state`
- `ui_manager` desacoplado del modelo
- conjunto inicial de pantallas HMI
- abstraccion `touch_input`
- backend `display_manager`
- mensajes base de organizacion en protocolo
- tests nativos para protocolo, sesion de control, registro de nodos, estado global y navegacion UI

Estado parcial:

- backend visual definitivo sobre panel concreto
- driver tactil real
- recepcion y tratamiento completo de `OrganizerControlPacket`
- `CONFIG_PUSH` con `ACK` y reintentos reales
- flujo de arbitraje activo de campo

## Validaciones fisicas pendientes

- confirmacion del pinout final del `ESP32-S3` con LoRa y HMI
- seleccion y validacion del panel tactil
- seleccion y validacion del controlador tactil
- decision final sobre topologia de bus para display y tactil
- validacion en radio real de `MATCH_CONFIG_ANNOUNCE` y `ORGANIZER_HEARTBEAT`

## Endurecimiento futuro

- push distribuido de configuracion con confirmacion de entrega
- aplicacion remota de configuracion con trazabilidad
- telemetria de red y diagnostico ampliado
- arbitraje de partida y control de campo endurecidos
- cierre de la cadena HMI sobre hardware definitivo
