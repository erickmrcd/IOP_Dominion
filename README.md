# IOP Dominion - Game Nodes Core

Esta rama contiene el firmware base de los nodos de juego de campo. Si necesitas la vision global del proyecto y de las ramas activas, usa `master`; este `README.md` solo describe la responsabilidad de `feature/game-nodes-core`.

## Proposito de la rama

`feature/game-nodes-core` desarrolla el baseline operativo de los puntos de juego:

- maquina de estados local de captura
- radio LoRa comun entre nodos
- replicacion incremental de estado distribuido
- modos de juego y topologia compartidos
- selector local de configuracion cuando no existe organizador
- UI sobria en `128x64`

## Hardware de los nodos de campo

El hardware objetivo de esta rama es:

- `ESP32 DevKit` clasico con `CP2102`
- `LCD12864-06D` SPI con `ST7565R`
- `RA-02` con `SX1278` a `433 MHz`
- bateria `LiPo 3S` como alimentacion principal
- un unico bus SPI compartido entre display y LoRa
- salidas de campo previstas mediante `MOSFET` o driver externo

El pinout y el perfil exacto del LCD siguen tratandose como provisionales hasta validacion en bancada.

## Arquitectura del firmware

- `src/app/`: boot, runtime, selector local y self-test
- `src/board/`: bring-up fisico y autotest
- `src/core/`: `state_machine`, logica local, `distributed_state`, `match_config`, `game_mode_engine` y selector local
- `src/hal/`: arbitraje SPI, display, LoRa, botones, buzzer, LEDs y salidas
- `src/ui/`: pantallas locales para LCD `128x64`
- `include/config/`: pinout, feature flags y configuracion por nodo
- `include/core/`: tipos, eventos y protocolo LoRa compartido

La separacion importante aqui es:

- la logica local del punto no llama directamente al hardware
- `distributed_state` replica nodos conocidos
- `game_mode_engine` deriva estado global a partir de snapshots
- la rama no incrusta la logica de modos globales dentro de `state_machine`

## Capa distribuida

Implementado ya:

- tabla remota en memoria con estados `Fresh`, `Stale` y `Offline`
- heartbeat periodico
- snapshot inmediato por cambio local relevante
- `StatePacket` con resumen de configuracion de partida
- deteccion de mismatch de configuracion entre nodos
- calculo local de estado global derivado

Todavia no implementado de forma endurecida:

- consenso fuerte
- coordinacion obligatoria por nodo maestro
- reconciliacion completa de configuracion entre nodos
- `ACK` y reintentos globales
- sincronizacion completa desde un organizador externo

## Modos de juego

Estado actual por modo:

- `DOMINATION_SIMPLE`: base funcional
- `CONQUEST_SUPERIORITY`: funcional con estado global derivado
- `KING_OF_THE_HILL`: base estructural parcial
- `RUSH_OR_SECTOR`: base estructural parcial

La rama esta preparada para escalar el numero de nodos activos sin asumir siempre `3`, aunque el despliegue fisico previsto hoy siga partiendo de tres nodos de campo.

## Selector local

El selector local existe para operar sin nodo de organizacion:

- puede abrirse al arrancar si `IOP_LOCAL_MODE_SELECTOR_AUTOSTART=1`
- puede abrirse en runtime manteniendo ambos botones durante `kModeSelectorHoldOpenMs`
- permite elegir modo, numero de nodos activos y revisar el `node_id`

Limitacion actual:

- la seleccion se anuncia por radio, pero no hay reconciliacion automatica completa entre todos los nodos

## Compilacion

Entornos de trabajo de esta rama:

- `node1`
- `node2`
- `node3`
- `node1_selftest`
- `native_test`

Si aparece un entorno `organizer`, debe entenderse como arrastre estructural de la base compartida y no como el foco de esta rama.

Comandos habituales:

```bash
pio run -e node1
pio run -e node2
pio run -e node3
pio run -e node1_selftest
pio test -e native_test
```

## Estado actual de implementacion

Implementado ya:

- pinout y configuracion por nodo centralizados
- arbitraje del SPI compartido en HAL
- protocolo LoRa comun y snapshots de estado
- `distributed_state` como replica incremental de nodos
- `match_config` y `game_mode_engine` para configuracion y estado global
- selector local de modo por feature flag
- UI `128x64` para estado local y resumen remoto
- base de tests nativos para protocolo, timeout, superioridad y selector

Parcial o pendiente:

- logica completa de `KING_OF_THE_HILL`
- logica completa de `RUSH_OR_SECTOR`
- sincronizacion endurecida de configuracion
- metricas y diagnostico de red mas completos

## Validaciones fisicas pendientes

- validar en bancada `MATCH_CONFIG_ANNOUNCE`
- validar mismatch de configuracion entre nodos reales
- confirmar comportamiento del selector local con botones y LCD reales
- medir estabilidad del rail `3.3V` durante TX del `RA-02`
- confirmar el perfil final de la `LCD12864-06D` en `U8x8` o `U8g2`

## Que no pertenece a esta rama

- una HMI tactil grande para operador
- dashboard de organizacion
- configuracion central con `CONFIG_PUSH` endurecido
- monitor global rico de partida como responsabilidad principal
- arbitraje de partida desde un nodo organizador

Eso corresponde a `feature/hmi-control-node`.

## Documentacion util en esta rama

- [`docs/architecture.md`](docs/architecture.md)
- [`docs/game-modes.md`](docs/game-modes.md)
- [`docs/match-configuration.md`](docs/match-configuration.md)
- [`docs/topology.md`](docs/topology.md)
- [`docs/lora-protocol.md`](docs/lora-protocol.md)
- [`docs/state-machine.md`](docs/state-machine.md)
- [`docs/ui-layout.md`](docs/ui-layout.md)
- [`docs/bringup-plan.md`](docs/bringup-plan.md)
- [`docs/troubleshooting.md`](docs/troubleshooting.md)
