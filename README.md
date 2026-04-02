# IOP Dominion

`master` es la vision global del proyecto. Esta rama debe leerse como punto de entrada documental y mapa de responsabilidades, no como la descripcion definitiva del firmware de un nodo concreto.

## Que es este repositorio

IOP Dominion agrupa el trabajo de firmware para un sistema distribuido de puntos de juego con ESP32 y radio LoRa a 433 MHz. El repositorio separa dos responsabilidades:

- nodos de juego de campo, que controlan un punto fisico local y siguen siendo jugables aunque la red se degrade
- nodo de organizacion opcional, que configura, observa y en el futuro podra coordinar la partida sin convertirse en dependencia obligatoria

La base conceptual compartida es:

- `ESP32 DevKit` clasico con `CP2102`, `LCD12864-06D` con `ST7565R` y `RA-02` con `SX1278` para los nodos de campo
- un unico bus SPI compartido entre display y LoRa en el baseline de nodos
- protocolo LoRa comun en [`include/core/protocol.h`](include/core/protocol.h)
- configuracion de partida comun en [`docs/match-configuration.md`](docs/match-configuration.md)
- topologia y estado global derivados de snapshots distribuidos, no de una maquina de estados global embebida en cada nodo

## Arquitectura general

El proyecto mantiene separacion entre capas:

- `src/app/`: arranque, runtime y orquestacion
- `src/board/`: bring-up y autotest
- `src/core/`: logica local, estado distribuido, modos y configuracion
- `src/hal/`: SPI compartido, radio, display y perifericos
- `src/ui/`: interfaces locales por tipo de nodo
- `include/config/`: configuracion por nodo y feature flags
- `include/core/`: tipos, eventos y protocolo
- `docs/`: arquitectura, modos, topologia, bring-up y troubleshooting

La arquitectura distribuida compartida sigue esta idea:

- `distributed_state` replica snapshots de nodos conocidos
- `game_mode_engine` deriva el estado global a partir de esos snapshots
- la logica local del punto sigue separada del hardware
- el organizador, cuando existe, se acopla a ese modelo en lugar de redefinirlo

## Nodos de juego vs nodo de organizacion

### Nodos de juego

- controlan captura, neutralizacion, salidas y UI local de un punto fisico
- usan la `LCD12864-06D` y el selector local cuando no hay organizador
- son el baseline operativo del sistema

### Nodo de organizacion

- es opcional
- observa el estado global de la red
- prepara configuracion de partida y flujo HMI
- no sustituye la autonomia local de los nodos de campo

## Ramas activas

| Rama | Responsabilidad | Estado actual | Usar cuando |
| --- | --- | --- | --- |
| `master` | Vision global del proyecto | README y documentacion de entrada; sirve para entender la arquitectura comun y el reparto entre ramas | necesites onboarding, mapa de arquitectura o decidir donde trabajar |
| `feature/game-nodes-core` | Firmware de nodos de campo | base funcional de nodos distribuidos con selector local, modos base y validaciones fisicas todavia pendientes | vayas a tocar captura local, LoRa base, UI 128x64 o topologia de nodos |
| `feature/hmi-control-node` | Nodo de organizacion y HMI | arquitectura de control, monitor global y flujo UI ya planteados; hardware final, tactil real y push endurecido siguen parciales | vayas a tocar configuracion central, supervision global o interfaz del organizador |

## Que rama usar segun el objetivo

- Usa `master` para entender el sistema completo y sus ramas, no como especificacion unica de un firmware.
- Usa `feature/game-nodes-core` para trabajo sobre nodos de campo, logica local, radio comun y selector local.
- Usa `feature/hmi-control-node` para trabajo sobre el organizador, dashboard, configuracion de partida y monitor global.

## Compatibilidad conceptual compartida entre ramas

Las ramas activas no son proyectos independientes. Comparten:

- `StatePacket`, `MatchConfig`, `GameModeType` y la topologia logica de partida
- la idea de red degradable: si falla LoRa, el punto local no deja de funcionar por ello
- la capa incremental donde los nodos replican estado y el motor de modos deriva el estado global
- el mismo dominio de juego, los mismos modos y la misma necesidad de escalar mas alla de tres nodos sin hardcodear siempre `3`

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

## Nota de estado

En este momento `master` coincide funcionalmente con una base compartida cercana al trabajo de nodos, pero su README ya no intenta describir un firmware especifico. La responsabilidad detallada de cada linea de trabajo vive en el `README.md` de su propia rama.
