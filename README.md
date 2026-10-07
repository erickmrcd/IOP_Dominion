# IOP Dominion - Game Nodes BLE

`feature/game-nodes-ble` amplía `feature/game-nodes-core` con una interfaz BLE GATT de configuración local, monitorización, diagnóstico y mantenimiento. Conserva captura local, comunicación LoRa distribuida, UI de punto y compatibilidad con el nodo de organización mediante el protocolo y la topología compartidos.

## Objetivo de la rama

La rama concentra el firmware operativo de los puntos de juego:

- maquina de estados local de captura
- radio LoRa comun entre nodos
- replicacion incremental de estado distribuido
- configuracion de partida y topologia comun
- interfaz local en `128x64`
- selector local de servicio y configuracion embarcada

## Hardware de nodos de campo

El hardware objetivo de la rama es:

- `ESP32 DevKit` clasico con `CP2102`
- `LCD12864-06D` SPI con `ST7565R`
- `RA-02` con `SX1278` a `433 MHz`
- bateria `LiPo 3S` como alimentacion principal
- un unico bus SPI compartido entre display y LoRa
- cableado fisico comun y fijo para `node1`, `node2` y `node3`, descrito en [`docs/pinout.md`](docs/pinout.md)
- dos botones, teclado 4x3, dos grupos de luz y dos zumbadores
- salidas de campo controladas mediante `MOSFET` o driver externo

## Alcance funcional

La rama implementa:

- captura, neutralizacion y senalizacion del punto local
- snapshots de estado y heartbeat de red
- tabla remota con estados `Fresh`, `Stale` y `Offline`
- `StatePacket` con resumen de configuracion de partida
- deteccion de mismatch de configuracion entre nodos
- calculo local de estado global derivado

La rama mantiene el contrato de integracion con el nodo de organizacion mediante protocolo, topologia y configuracion compartidos. La HMI central y el plano de control del organizador quedan fuera de esta linea de trabajo.

## Modos de juego

Estado actual por modo:

- `ESCALATION`: funcional como modo base operativo
- `CONQUEST_SUPERIORITY`: funcional con estado global derivado
- `KING_OF_THE_HILL`: base estructural parcial
- `RUSH_OR_SECTOR`: base estructural parcial

### Semantica actual de `ESCALATION`

- con `3` nodos activos, gana el equipo que controle `2`
- con mas de `3` nodos activos, el equipo con superioridad territorial sostenida durante `superiority_hold_ms` deshabilita un objetivo rival
- el objetivo deshabilitado deja de contar como objetivo activo
- si la calidad global no es fiable, el temporizador de superioridad no avanza y no se deshabilitan objetivos
- la deshabilitacion progresiva es parte del estado global derivado, no de la `state_machine` local

La configuracion de partida escala a un numero variable de nodos activos y conserva la topologia comun del sistema.

## Arquitectura

- `src/ble/`: transporte NimBLE encapsulado, codec binario GATT v1 y política de autorización
- `src/app/`: arranque, runtime, selector local, self-test y Application API BLE
- `src/board/`: bring-up fisico y autotest
- `src/core/`: `state_machine`, logica local, `distributed_state`, `match_config`, `game_mode_engine` y selector local
- `src/hal/`: arbitraje SPI, display, LoRa, botones, teclado y salidas de luz/zumbador
- `src/ui/`: pantallas locales para LCD `128x64`
- `include/config/`: pinout, feature flags y configuracion por nodo
- `include/core/`: tipos, eventos y protocolo LoRa compartido

Reglas estructurales de la rama:

- la logica local del punto permanece separada del hardware
- `distributed_state` replica nodos conocidos
- `game_mode_engine` deriva estado global, superioridad, disponibilidad de objetivos, tickets y victoria
- la logica de modos globales no reside dentro de `state_machine`

## Compilacion

Entornos operativos de la rama:

- `node1`
- `node2`
- `node3`
- `node1_selftest`
- `native_test`

Comandos habituales:

```bash
pio run -e node1
pio run -e node2
pio run -e node3
pio run -e node1_selftest
pio test -e native_test
```

## Estado real de implementacion

Implementado:

- pinout y configuracion por nodo centralizados
- self-test manual por Serial en `node1_selftest` con pulsos individuales y LoRa RX; TX exige bandera y comando explicitos
- arbitraje del SPI compartido en HAL
- protocolo LoRa comun y snapshots de estado
- `distributed_state` como replica incremental de nodos
- `match_config` y `game_mode_engine` para configuracion y estado global
- `ESCALATION` con mayoria `2/3` en mapas pequenos y superioridad sostenida en mapas grandes
- disponibilidad de objetivo separada de owner y conectividad remota
- selector local de servicio
- UI `128x64` para estado local y resumen remoto
- tests nativos para protocolo, timeout, `ESCALATION`, superioridad, selector, pinout fisico, HAL GPIO/SPI simulada y comandos/pulsos del self-test; ver `test/README.md`

Estado parcial:

- logica completa de `KING_OF_THE_HILL`
- logica completa de `RUSH_OR_SECTOR`
- emision y adopcion distribuida de mensajes globales de superioridad o deshabilitacion
- sincronizacion endurecida de configuracion con el nodo de organizacion
- diagnostico de red con metricas ampliadas

## Validaciones fisicas pendientes

- validacion en bancada de `MATCH_CONFIG_ANNOUNCE`
- validacion de mismatch de configuracion entre nodos reales
- validacion del selector local con botones y LCD reales
- medida de estabilidad del rail `3.3V` durante TX del `RA-02`
- confirmacion del perfil final de la `LCD12864-06D` en `U8x8` o `U8g2`
- comprobacion de pull-ups externos en las filas GPIO34/35/36/39, polaridad de botones y drivers, y arranque con BUTTON_2/GPIO2 pulsado
- validacion en radio real de la deshabilitacion progresiva y su pausa en estado degradado

## Endurecimiento futuro

- sincronizacion distribuida de configuracion con trazabilidad de cambios
- payload dedicado para `SUPERIORITY_STARTED`, `SUPERIORITY_LOST`, `OBJECTIVE_WARNING`, `OBJECTIVE_DISABLED` y `MATCH_WON`
- `ACK` y reintentos globales
- telemetria de red con `RSSI` y `SNR`
- endurecimiento de temporizacion y consistencia del estado global derivado
- cierre funcional de `KING_OF_THE_HILL` y `RUSH_OR_SECTOR`

## Interfaz BLE GATT v1

IMPLEMENTADO: cinco dominios GATT (Identity, Status, Configuration, Diagnostics y Maintenance), cola estática de comandos, codec Little-endian, respuestas tipadas, notifications por cambio, API de aplicación, autorización central y self-test BLE (Serial `13`). Dependencia única NimBLE-Arduino 2.3.6, aislada de `native_test`.

Advertising `IOP-NODE-01`/`02`/`03` con servicio principal `d0101000-7b3a-4b6e-9f20-494f50444f4d`. Consultas READ y notifications permanecen disponibles durante partida. Cambios de modo, número de nodos, hold, tiempos de captura/neutralización y nombre administrativo requieren selector abierto físicamente, flags habilitados y ausencia de lock/organizador. Owner neutral no desbloquea BLE. Identidad y rol siguen definidos por compilación.

PARCIAL: cambios administrativos volátiles, pairing/passkey opcional configurable, self-test interactivo con salida por Serial y anuncio LoRa limitado al resumen existente. Persistencia, distribución completa de configuración, telemetría RSSI/SNR/batería y aplicación móvil quedan pendientes. No hay comando de reinicio ni activación de salidas por BLE.

PENDIENTE DE VALIDACIÓN FÍSICA: discovery y GATT con Android/iOS, MTU y long reads, notifications/reconexión, pairing/bonding y convivencia BLE/LoRa/LCD sobre ESP32 real.

Documentación:

- [Arquitectura BLE](docs/ble-architecture.md)
- [Perfil GATT](docs/ble-gatt-profile.md)
- [Protocolo binario y enums](docs/ble-protocol.md)
- [Autorización y seguridad](docs/ble-security.md)
- [Bring-up BLE](docs/ble-bringup.md)
- [Contrato Flutter](docs/mobile-integration.md)
- [Registro de implementación y validación](docs/ble-implementation-report.md)

Flags y límites: `include/config/ble_config.h`. BLE, escrituras y diagnóstico habilitados por defecto; security y logging verbose deshabilitados. Security habilitada exige passkey provisionado fuera del repositorio. La política física se mantiene también con pairing activo.
