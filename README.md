# IOP Dominion - HMI Control Node

Esta rama desarrolla el nodo de organizacion opcional del ecosistema Dominion. Si necesitas la vision global del repositorio y de sus ramas activas, usa `master`; este `README.md` solo cubre la responsabilidad de `feature/hmi-control-node`.

## Proposito de la rama

`feature/hmi-control-node` prepara una capa de control y supervision central que se acopla a la red de nodos existente sin convertirla en dependiente de un maestro obligatorio.

El foco de la rama es:

- interfaz local del organizador
- configuracion de partida
- monitor global de nodos y estado derivado
- mensajes de organizacion y flujo de control
- compatibilidad conceptual con la rama de nodos de campo

## Rol del nodo de organizacion

El organizador actua como:

- panel local de control
- configurador de partida
- monitor de nodos conocidos
- visor del estado global derivado
- base para futuros flujos de arbitraje y control

No actua como:

- nodo de captura fisica principal
- sustituto de la autonomia local de los nodos de campo
- protocolo alternativo al dominio comun de la red
- dependencia obligatoria para que una partida basica funcione

## Hardware HMI previsto

Estado actual de la rama:

- existe un entorno `organizer` sobre `esp32-s3-devkitc-1`
- se asume una HMI tactil grande como interfaz de operador
- se mantiene radio LoRa compatible con la red Dominion
- la operacion local no depende de WiFi

Importa leer esto con precision:

- el `ESP32-S3` y la HMI tactil siguen siendo provisionales en esta rama
- no sustituyen el hardware baseline ya definido para los nodos de campo
- el backend visual y el tactil real todavia no estan cerrados ni validados en bancada

## Arquitectura de la interfaz

La rama ya separa modelo, navegacion y HAL:

- `src/core/control_session.*`: config activa, draft, cambios pendientes y cola de control
- `src/core/node_registry.*`: nodos conocidos, freshness, rol y mismatch de config
- `src/core/global_match_state.*`: vista enriquecida del estado global derivado
- `src/ui/ui_manager.*`: navegacion y coordinacion de pantallas
- `src/ui/screen_*.cpp`: `dashboard`, `mode_select`, `match_config`, `node_monitor`, `global_status` y `confirm`
- `src/hal/display_manager.*`: backend HMI provisional
- `src/hal/touch_input.*`: abstraccion tactil lista para integrar hardware real

La separacion importante es:

- `distributed_state` sigue replicando la red
- `game_mode_engine` sigue derivando estado global comun
- `control_session` administra la intencion de control del organizador
- `ui_manager` renderiza y navega, pero no define las reglas de juego

## Configuracion de partida

La rama ya contempla:

- borrador local de `MatchConfig`
- configuracion activa frente a configuracion pendiente
- deteccion de mismatch de configuracion en nodos
- anuncio compatible mediante `MATCH_CONFIG_ANNOUNCE`
- base estructural para `CONFIG_PUSH`, `CONFIG_ACK`, `MATCH_START`, `MATCH_STOP` y `MATCH_RESET`

Limitacion actual:

- el push remoto endurecido y la aplicacion distribuida completa de configuracion siguen en placeholder

## Monitor global

La HMI ya plantea vistas separadas para:

- dashboard general
- selector de modo
- configurador de partida
- monitor de nodos
- estado global
- confirmaciones

El objetivo actual no es un acabado visual final, sino dejar clara la arquitectura de pantallas y el modelo de datos que deben consumir.

## Compatibilidad con la rama de nodos

Esta rama sigue siendo compatible a nivel conceptual con `feature/game-nodes-core`:

- comparte `StatePacket`, `MatchConfig`, modos y topologia
- usa el mismo dominio LoRa base y la misma logica de snapshots
- reutiliza `distributed_state` y `game_mode_engine` como base comun
- no exige que los nodos de campo dejen de operar si el organizador no esta presente

## Estado actual de implementacion

Implementado ya:

- `control_session`
- `node_registry`
- `global_match_state`
- `ui_manager` desacoplado del modelo
- conjunto inicial de pantallas HMI
- abstraccion `touch_input`
- backend `display_manager` provisional
- mensajes base de organizacion en protocolo
- tests nativos para protocolo, sesion de control, registro de nodos, estado global y navegacion UI

## Placeholders y trabajo pendiente

Pendiente de implementacion real:

- rendering final sobre panel fisico concreto
- driver tactil real
- recepcion y tratamiento completo de `OrganizerControlPacket`
- `CONFIG_PUSH` con `ACK` y reintentos reales
- flujo de arbitraje activo de campo

Pendiente de validacion fisica:

- confirmar pinout real del `ESP32-S3` con LoRa y HMI
- decidir el panel tactil concreto
- decidir si la HMI comparte SPI o usa bus propio definitivo
- validar en radio real `MATCH_CONFIG_ANNOUNCE` y `ORGANIZER_HEARTBEAT`

## Que no pertenece a esta rama

- el firmware principal de captura local de un punto
- el detalle de bring-up del hardware baseline de nodos de campo
- endurecer la `state_machine` local como responsabilidad principal
- describir `master` como si fuera una rama de firmware del organizador

## Documentacion util en esta rama

- [`docs/organization-node.md`](docs/organization-node.md)
- [`docs/ui-flow.md`](docs/ui-flow.md)
- [`docs/screen-map.md`](docs/screen-map.md)
- [`docs/match-configuration.md`](docs/match-configuration.md)
- [`docs/control-protocol.md`](docs/control-protocol.md)
- [`docs/lora-integration.md`](docs/lora-integration.md)
- [`docs/bringup-plan.md`](docs/bringup-plan.md)
- [`docs/troubleshooting.md`](docs/troubleshooting.md)
