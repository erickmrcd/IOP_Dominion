# IOP Dominion

Base de firmware para un sistema distribuido de captura con ESP32, LCD12864-06D y RA-02, preparada para varios modos de juego, topologia configurable y seleccion local del modo cuando no exista nodo de organizacion.

Hardware fijo por nodo:

- ESP32 DevKit clasico con USB-C y CP2102
- LCD12864-06D monocroma 128x64 SPI con ST7565R
- LoRa Ai-Thinker RA-02 con SX1278 a 433 MHz
- bateria LiPo 3S como alimentacion principal
- un unico bus SPI compartido entre pantalla y LoRa
- salidas de campo previstas mediante MOSFET o driver externo

## Principios del sistema

- cada nodo conserva autoridad sobre su punto fisico local
- la maquina de estados local no contiene reglas globales de modo
- el estado global se deriva de snapshots replicados de los nodos activos
- la red es degradable: si LoRa cae, el punto local sigue siendo jugable
- el nodo de organizacion futuro queda preparado, pero no es obligatorio

## Modos preparados

- `DOMINATION_SIMPLE`
- `CONQUEST_SUPERIORITY`
- `KING_OF_THE_HILL` como base estructural
- `RUSH_OR_SECTOR` como base estructural

## Escalabilidad

- maximo interno de nodos soportados por arquitectura: `8`
- nodos activos por partida configurables por `active_node_count`
- topologia configurable con nodos activos, nodos especiales y dependencias
- hardware actualmente previsto y documentado para `3` nodos de juego y posible `4o` nodo organizador

## Arquitectura

- `src/app/`: orquestacion general, boot, runtime, selector local y self-test
- `src/board/`: bring-up fisico y autotest
- `src/core/`: state machine local, logica local, tokens, capa distribuida, configuracion de partida, motor de modos y selector
- `src/hal/`: SPI compartido, display, LoRa, botones, salidas, buzzer y LEDs
- `src/ui/`: pantallas sobrias para 128x64, incluida pantalla de seleccion de modo
- `include/config/`: configuracion centralizada de nodo, hardware, pinout y flags
- `include/core/`: tipos, eventos, protocolo y constantes
- `docs/`: arquitectura, protocolo, modos, topologia, bring-up y backlog

## Capa distribuida actual

Implementado ya:

- tabla remota en memoria con `Fresh`, `Stale`, `Offline`
- heartbeat periodico
- snapshot inmediato por cambio local relevante
- resumen de configuracion de partida dentro del `StatePacket`
- deteccion de mismatch de configuracion entre nodos
- calculo local de estado global derivado

No implementado aun:

- consenso fuerte
- nodo maestro obligatorio
- sincronizacion completa de configuracion desde organizador
- ACK/reintentos globales

## Selector local de modo

Si `IOP_ENABLE_LOCAL_MODE_SELECTOR=1`, el nodo puede abrir un selector local:

- automaticamente en arranque si `IOP_LOCAL_MODE_SELECTOR_AUTOSTART=1`
- en runtime manteniendo ambos botones durante `kModeSelectorHoldOpenMs` mientras el punto este en `NEUTRAL_IDLE` y no haya organizador presente

Desde ahi se puede:

- elegir modo de juego
- elegir numero de nodos activos
- revisar `node_id` local
- confirmar la configuracion local

La seleccion se usa localmente y se anuncia por radio en `MATCH_CONFIG_ANNOUNCE`. Aun no existe reconciliacion automatica completa entre nodos; eso queda preparado para el futuro nodo de organizacion.

## Configuracion por nodo

Entornos principales de PlatformIO:

- `node1`
- `node2`
- `node3`
- `organizer`
- `node1_selftest`

Configuracion efectiva:

- [node_config.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/node_config.h)
- [pinout_config.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/pinout_config.h)
- [feature_flags.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/feature_flags.h)
- [app_config.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/app_config.h)

## Compilacion

```bash
pio run -e node1
pio run -e node2
pio run -e node3
pio run -e organizer
pio run -e node1_selftest
pio test -e native_test
```

## Estado actual

Preparado ya:

- pinout centralizado para ESP32
- SPI compartido encapsulado
- protocolo LoRa con snapshots de estado y resumen de configuracion de partida
- `distributed_state` como registro remoto incremental
- `match_config` y `game_mode_engine` para modos de juego y estado global
- selector local de modo por feature flag
- UI 128x64 con modo actual, superioridad y resumen remoto
- base de tests nativos para protocolo, timeout, superioridad y selector

Pendiente de validacion fisica:

- validar en bancada los mensajes `MATCH_CONFIG_ANNOUNCE`
- validar mismatch de configuracion en dos nodos reales
- confirmar comportamiento del selector local con botones y LCD reales
- medir estabilidad del rail 3.3V durante TX del RA-02
- confirmar el perfil final de la LCD12864-06D en U8x8/U8g2

Pendiente de endurecimiento futuro:

- sincronizacion real de configuracion desde nodo organizador
- persistencia limpia de configuracion si finalmente se necesita
- logs de red y metricas RSSI/SNR
- endurecimiento de tickets globales frente a ausencia de sincronizacion temporal comun
- logica completa de `KING_OF_THE_HILL` y `RUSH_OR_SECTOR`

## Documentacion clave

- [architecture.md](/c:/Users/erick/Documents/IOP_Dominion/docs/architecture.md)
- [game-modes.md](/c:/Users/erick/Documents/IOP_Dominion/docs/game-modes.md)
- [match-configuration.md](/c:/Users/erick/Documents/IOP_Dominion/docs/match-configuration.md)
- [topology.md](/c:/Users/erick/Documents/IOP_Dominion/docs/topology.md)
- [lora-protocol.md](/c:/Users/erick/Documents/IOP_Dominion/docs/lora-protocol.md)
- [state-machine.md](/c:/Users/erick/Documents/IOP_Dominion/docs/state-machine.md)
- [ui-layout.md](/c:/Users/erick/Documents/IOP_Dominion/docs/ui-layout.md)
- [bringup-plan.md](/c:/Users/erick/Documents/IOP_Dominion/docs/bringup-plan.md)
