# IOP Dominion - Game Nodes Core

`feature/game-nodes-core` documenta y desarrolla el firmware de los nodos de campo. La rama cubre captura local, estado distribuido, UI de punto e integracion con el modelo comun del sistema.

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
- dos botones, teclado 4x3, dos grupos de luz y dos zumbadores (BUZZER_2 deshabilitado durante la prueba R2/GPIO33)
- salidas de campo controladas mediante `MOSFET` o driver externo

## Alcance funcional

La rama implementa:

- captura, neutralizacion y senalizacion del punto local
- en captura, controles equivalentes por botones o teclado: `*` azul y `#` rojo, tambien para el selector local; en mision se usan para introducir datos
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
- `DATA_DOWNLOAD`: mision del maletin con coordenadas/clave numericas, tres descargas de 15 minutos y pausa/reanudacion en RAM; [guia y datos DEMO](docs/scripted-mission.md)

### Semantica actual de `ESCALATION`

- con `3` nodos activos, gana el equipo que controle `2`
- con mas de `3` nodos activos, el equipo con superioridad territorial sostenida durante `superiority_hold_ms` deshabilita un objetivo rival
- el objetivo deshabilitado deja de contar como objetivo activo
- si la calidad global no es fiable, el temporizador de superioridad no avanza y no se deshabilitan objetivos
- la deshabilitacion progresiva es parte del estado global derivado, no de la `state_machine` local

La configuracion de partida escala a un numero variable de nodos activos y conserva la topologia comun del sistema.

## Configuracion desde Android

La app Kotlin [Dominion Control](android/DominionControl/README.md) se abre como
proyecto independiente en Android Studio. Se conecta por Bluetooth clasico a
`IOP-Dominion-<id>`; codigo inicial de administracion: `246810`.
Permite elegir modo, ajustar tiempos/tokens/tickets y editar ubicaciones y claves
de la guionizada. Incluye consulta de estado, pausa y reinicio de sesion.

Guardar desde el movil conserva configuracion y codigo en NVS del ESP32. La
configuracion guardada prevalece sobre el modo por defecto del perfil. El progreso
de juego permanece en RAM. Un guardado reinicia el progreso y exige pausar primero
si hay una descarga activa. KOTH y RUSH aparecen como experimentales porque su
motor sigue siendo parcial. [Protocolo y limites](docs/bluetooth-control.md).

La configuracion es por nodo; los parametros nuevos no se sincronizan por LoRa.

## Capas del firmware

En `DATA`, de 1 a 8 ubicaciones son destinos del maletin independientes de los
nodos LoRa. Elegir `1 USA` (azul) o `2 ESP` (rojo) y confirmar con `#` antes de
coordenadas/clave. El pulsador rival pausa conservando el progreso de ese ejercito
y posicion; el propio no interrumpe. La pantalla alterna cuenta atras/barra simulada
cada cuatro segundos. La app permite preparar el bando, editar los nombres
operativos (USOCOM/MOE por defecto), poner nombre a cada lugar (Oficina, Iglesia,
Centro de mando) y consultar ambos progresos cada 500 ms.
`#` confirma y `*` borra o pausa desde el resumen. Luces y zumbador
permanecen logicamente apagados. El progreso se pierde al reiniciar y no se
transmite por radio. Los receptores del modo nuevo deben aceptar `game_mode=5`;
los modos anteriores conservan su contrato. Cambiar los datos DEMO antes del evento.

- `src/app/`: arranque, runtime, selector local y self-test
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

- `node1_mission` (por defecto en PlatformIO; arranca en `DATA`)
- `node1`
- `node2`
- `node3`
- `node1_selftest`
- `native_test`

Comandos habituales:

```bash
pio run -e node1_mission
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
- validacion del perfil `JLX12864` de la `LCD12864-06D` en los otros nodos y durante TX real; texto legible confirmado en una unidad el 2026-10-09
- comprobacion de pull-ups externos de 10 kohm a 3.3 V en columnas GPIO34/35 y pulsadores GPIO36/39, polaridad de botones y drivers, y validacion de las doce teclas con R2/GPIO33, C3/GPIO32 y BUZZER_2 desconectado
- validacion en radio real de la deshabilitacion progresiva y su pausa en estado degradado

## Endurecimiento futuro

- sincronizacion distribuida de configuracion con trazabilidad de cambios
- payload dedicado para `SUPERIORITY_STARTED`, `SUPERIORITY_LOST`, `OBJECTIVE_WARNING`, `OBJECTIVE_DISABLED` y `MATCH_WON`
- `ACK` y reintentos globales
- telemetria de red con `RSSI` y `SNR`
- endurecimiento de temporizacion y consistencia del estado global derivado
- cierre funcional de `KING_OF_THE_HILL` y `RUSH_OR_SECTOR`
