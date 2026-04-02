# IOP Dominion

`master` documenta la estructura global del repositorio. Esta rama no describe el firmware completo de un nodo concreto.

## Que es IOP Dominion

IOP Dominion es un sistema distribuido de control de puntos de juego con comunicacion LoRa, firmware por nodo y una capa central de organizacion.

El sistema se compone de:

- nodos de campo encargados de captura local, estado fisico del punto, señalizacion y UI embarcada
- nodo de organizacion encargado de configuracion de partida, supervision global, monitor de red y control HMI

La base compartida del proyecto fija:

- hardware de nodos de campo sobre `ESP32 DevKit` clasico con `CP2102`, `LCD12864-06D` con `ST7565R` y `RA-02` con `SX1278` a `433 MHz`
- protocolo comun en [`include/core/protocol.h`](include/core/protocol.h)
- configuracion de partida comun en [`docs/match-configuration.md`](docs/match-configuration.md)
- topologia y estado global derivados a partir de snapshots distribuidos

## Arquitectura general del sistema

El repositorio mantiene separacion por capas:

- `src/app/`: arranque, runtime y orquestacion
- `src/board/`: bring-up y autotest
- `src/core/`: logica local, estado distribuido, modos y configuracion
- `src/hal/`: transporte radio, arbitraje SPI, display y perifericos
- `src/ui/`: interfaces locales por tipo de nodo
- `include/config/`: configuracion por nodo y feature flags
- `include/core/`: tipos, eventos y protocolo
- `docs/`: arquitectura, modos, topologia, bring-up y troubleshooting

El modelo distribuido compartido sigue estas reglas:

- `distributed_state` replica snapshots de nodos conocidos
- `game_mode_engine` deriva el estado global a partir de esos snapshots
- la logica local del punto permanece separada del hardware
- el nodo de organizacion consume y extiende el mismo modelo comun de partida

## Nodos de campo

Los nodos de campo constituyen la capa operativa del terreno. Su responsabilidad incluye:

- captura y neutralizacion del punto local
- activacion de salidas de campo mediante `MOSFET` o driver externo
- visualizacion local en `128x64`
- emision y recepcion de estado por LoRa
- publicacion del estado local hacia el resto de la red

## Nodo de organizacion

El nodo de organizacion constituye la capa central del sistema. Su responsabilidad incluye:

- configuracion de partida
- monitor global de nodos y estado derivado
- flujo HMI de operacion
- mensajes de control y supervision
- integracion del plano central con el protocolo comun

## Ramas activas

| Rama | Responsabilidad | Estado |
| --- | --- | --- |
| `master` | Documentacion global del proyecto y coherencia entre ramas | README global alineado con la arquitectura compartida y el reparto de responsabilidades |
| `feature/game-nodes-core` | Firmware de nodos de campo | Base funcional de captura local, red distribuida, modos base y UI `128x64`; validacion fisica y endurecimiento pendientes |
| `feature/hmi-control-node` | Firmware del nodo de organizacion | Arquitectura HMI, configuracion de partida, monitor global y protocolo de control en integracion; validacion de hardware y endurecimiento pendientes |

## Responsabilidad de cada rama

- `master`: punto de entrada del repositorio, arquitectura comun y estado de lineas activas
- `feature/game-nodes-core`: firmware de campo, maquina de estados local, radio comun y UI de punto
- `feature/hmi-control-node`: firmware del organizador, HMI, configuracion central y supervision global

## Compatibilidad compartida entre ramas

Las ramas activas comparten el mismo contrato conceptual:

- `StatePacket`, `MatchConfig`, `GameModeType` y la topologia logica de partida
- el dominio LoRa y el protocolo comun
- la capa incremental basada en `distributed_state`
- la derivacion de estado global mediante `game_mode_engine`
- el criterio de escalabilidad a mas nodos sin fijar la arquitectura a `3`

<<<<<<< HEAD
La separacion por ramas distribuye responsabilidades. No divide el sistema en productos independientes.
=======
Tambien comparten limitaciones actuales:

- la validacion fisica de radio, pinout y LCD sigue siendo parcial
- no hay consenso fuerte ni coordinacion distribuida endurecida
- la sincronizacion completa desde un organizador sigue siendo trabajo en curso

## Documentacion comun recomendada

- [`docs/architecture.md`](docs/architecture.md)
- [`docs/game-modes.md`](docs/game-modes.md)
- [`docs/match-configuration.md`](docs/match-configuration.md)
- [`docs/topology.md`](docs/topology.md)
- [`docs/lora-protocol.md`](docs/lora-protocol.md)
- [`docs/bringup-plan.md`](docs/bringup-plan.md)
- [`docs/troubleshooting.md`](docs/troubleshooting.md)
>>>>>>> 2ae55277e4b6437d5097393cf37f25e5d53137be
