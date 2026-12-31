# IOP Dominion - Game Nodes Core

`feature/game-nodes-core` documenta y desarrolla el firmware de los nodos de campo. La rama cubre captura local, estado distribuido, UI de punto e integracion con el modelo comun del sistema.

IOP Dominion está en desarrollo y validación. El firmware, Dominion Control
para Android y la consola Windows disponen de compilaciones de prueba.
La [matriz de compatibilidad](docs/compatibility.md) indica qué funciones
requieren comprobación física y el [roadmap](ROADMAP.md) recoge los módulos
planificados. Las contribuciones pasan por [CI](CONTRIBUTING.md) y siguen una
[política de versionado independiente](docs/versioning.md) por componente.
La [Wiki oficial](https://github.com/erickmrcd/IOP_Dominion/wiki) organiza las
guías públicas generadas desde este repositorio. Consulta la
[guía de mantenimiento de la Wiki](docs/wiki.md) para revisar la vista previa.

## Conquista encadenada

Dos maletines pueden jugar en modo `RELE` sin enlace entre ellos. Los equipos
transportan cuatro codigos y mantienen puntos independientes en cada nodo.
La [guia de Conquista encadenada](docs/conquista-encadenada.md) incluye la
configuracion de ambos maletines y la prueba de bancada.

## Consola de campo para Windows

El paquete Windows incluye un asistente de instalación por USB, un monitor LoRa
y una pantalla de actualizaciones desde GitHub Releases. Su editor permite
guardar, importar y exportar perfiles de **Dominio**, **Escalada**, **Rey de la
colina**, **Rush por sectores**, **Descarga de datos** y **Conquista encadenada**.
La carga funciona sin Internet.
Consulta la [guía de la consola Windows](docs/windows-flasher.md).

## Prueba de campo: Dominio con dos nodos LoRa

El [instalador multinodo Windows](docs/windows-flasher.md) genera un unico
`IOP-Dominio-Flasher.exe`: mismo firmware `field_dominion`, ID y total de puntos
elegidos al instalar. Para esta prueba cargar ambos nodos con **2 puntos** e
IDs **1 y 2**. Arranca en Dominio con tickets (`CONQ`), Bluetooth y captura local.
Controlar ambos da mayoria; un reparto 1-1 no drena. Incluye monitor Serial de
RX, RSSI, SNR, perdida y recuperacion, con lectura simultanea de ambos COM.

Preparar esta prueba **sustituye NVS, ajustes, PIN y emparejamientos anteriores**.
No requiere conexion remota ni PlatformIO en el receptor. Admite hasta 7 puntos
con IDs `1,2,3,5,6,7,8`; ID 4 reservado al organizador. La prueba radio real
queda pendiente de ejecutar con antenas en ambos dispositivos.

## Actualizar la mision del nodo 1

Usar `node1_mission` para ID 1 / ALFA, con Bluetooth `IOP-Dominion-1`. La luz
del bando que descarga parpadea y queda fija al completar cada ubicacion;
pausa, formulario y servicio la apagan. Las ubicaciones y claves guardadas en
NVS conservan prioridad sobre los defaults de campo del codigo.

```powershell
pio run -e node1_mission -t upload --upload-port COM9
```

COM9 es el puerto observado en la prueba; comprobarlo con `pio device list`.
Mantiene Bluetooth y el selector USA/ESP del nodo 1. El perfil sin Bluetooth
y USA fijo del segundo maletin se describe a continuacion.

## Instalar y probar el segundo maletin

**ESP32 de reemplazo:** el [instalador multinodo](docs/windows-flasher.md) puede
preparar Dominio/LoRa con **ID 2 y 2 puntos**, o cargar un perfil de Descarga de
datos. Usar `node2_mission` desde PlatformIO para recuperar el perfil legacy con
Bluetooth y los valores de campo del firmware.
Revisar el montaje y repetir la validacion fisica de la placa nueva.

**Perfil de prueba sin Bluetooth:** usar `node2_mission_usb`. Arranca directamente
en DATA con **USA/azul fijo**, en el formulario de coordenadas. Para Oficina
introducir **`40825557#7971#`**, sin `1#`/`2#`. Rojo pausa y la misma secuencia reanuda.
Serial muestra `[BT] DISABLED`; no aparece en Android. Este perfil fuerza DATA
solo en RAM y conserva las credenciales/duracion guardadas en NVS, si existen.

```powershell
pio run -e node2_mission_usb -t upload --upload-port COM7
```

COM7 es un ejemplo; identificar el puerto real con `pio device list`. El perfil
normal descrito a continuacion conserva Bluetooth y la eleccion de ambos bandos.

Destinos de campo actuales:

| Punto | Lugar | Secuencia con USA fijo |
| --- | --- | --- |
| P1 | Oficina | `40825557#7971#` |
| P2 | Bunker | `40835556#3782#` |
| P3 | C. Mando. | `40885555#7219#` |

Durante una descarga, la luz del bando activo parpadea (350 ms encendida y
350 ms apagada). Al completar cada ubicacion queda fija. Pausa, formulario o
servicio la apagan; la siguiente descarga vuelve a parpadear. Con USA fijo se
activa el grupo azul (GPIO16 hacia el driver); el rojo queda apagado. Las lamparas
requieren su alimentacion nominal y rele/MOSFET/driver externo. El firmware no
las alimenta desde 3V3. El zumbador permanece apagado.

El segundo maletin usa **ID 2 / BRAVO** y Bluetooth **IOP-Dominion-2**. Cargar
`node2_selftest` para comprobar el montaje y `node2_mission` para la mision DATA.
El primer maletin conserva ID 1; no cargarle estos perfiles.

1. Abrir esta carpeta en VS Code con PlatformIO IDE. Ejecutar los comandos desde
   **PlatformIO: Open Core CLI**. La primera compilacion necesita Internet.
2. Verificar el [pinout comun](docs/pinout.md): R2=GPIO33, C3=GPIO32 y driver de
   BUZZER_2 desconectado de GPIO33. Conservar pull-ups externos de 10 kohm a 3.3 V
   en GPIO34/35/36/39 y masa comun. Las cargas usan MOSFET o driver externo.
3. Conectar antena al RA-02 antes del firmware operativo, que transmite
   automaticamente. Empezar por USB de datos, con bateria/cargas desconectadas.
   Identificar el puerto CP2102 con `pio device list`; COM7 es solo ejemplo:

   ```powershell
   pio run -e node2_selftest
   pio run -e node2_selftest -t upload --upload-port COM7
   pio device monitor --port COM7 --baud 115200 --echo --eol LF
   ```

4. Pulsar EN/RESET. Enviar numeros y Enter por Serial: `3` comprueba LCD,
   `4`/`5` pulsadores, `6` teclado y `11` LoRa. Pulsar y soltar las doce teclas
   una a una: cada accion debe producir solo su pareja `PRESSED`/`RELEASED`.
   Seguir la [prueba completa de bancada](docs/second-case.md) para las salidas y RX.
5. Cerrar monitor con Ctrl+C y cargar la mision:

   ```powershell
   pio run -e node2_mission
   pio run -e node2_mission -t upload --upload-port COM7
   pio device monitor --port COM7 --baud 115200
   ```

6. Tras EN/RESET, comprobar `[FW] scripted-live-3`,
   `[INPUT] BOOT BUTTON_BLUE=0 BUTTON_RED=0` y
   `[BT] IOP-Dominion-2 READY CONFIG=DEFAULT` (o `CONFIG=NVS`). Sin ajustes
   guardados, arranca DATA con tres puntos de 15 minutos.
7. En el teclado introducir `1#40825557#7971#`: USA comienza P1. Azul no interrumpe;
   rojo pausa conservando el tiempo. Repetir la secuencia reanuda. Probar
   `2#40825557#7971#`: ESP tiene progreso independiente y azul lo pausa.
   En DATA la luz parpadea al descargar y queda fija al completar cada lugar; buzzer apagado.

Para configurar desde Android, emparejar **IOP-Dominion-2** y abrir
[Dominion Control](android/DominionControl/README.md), con codigo inicial
**246810** si no se ha cambiado. Elegir Guionizada y guardar si NVS conserva
otro modo. La configuracion del primer maletin no se copia automaticamente:
preparar cada unidad. Guardar reinicia progreso; apagar tambien lo borra, pero
conserva configuracion. Comprobar los ajustes del evento antes de usarlo.

`default_envs` sigue siendo `node1_mission`: en Project Tasks elegir explicitamente
**node2_selftest** o **node2_mission**; en terminal usar siempre `-e`.
Los binarios quedan en `.pio/build/<entorno>/firmware.bin`. Para captura territorial
usar `node2` (default ESC), teniendo en cuenta la prioridad de NVS.
[Instalacion, pruebas y fallos habituales](docs/second-case.md).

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
de los modos territoriales y DATA reside en RAM. Conquista encadenada guarda el
progreso en NVS. Un guardado exige pausar primero cualquier descarga activa.
Dominion Control 1.5 configura los tiempos y muestra el estado de Rey de la
colina y Rush con el firmware 1.5. [Protocolo y límites](docs/bluetooth-control.md).

La configuracion es por nodo; los parametros nuevos no se sincronizan por LoRa.

## Capas del firmware

En `DATA`, de 1 a 8 ubicaciones son destinos del maletin independientes de los
nodos LoRa. Elegir `1 USA` (azul) o `2 ESP` (rojo) y confirmar con `#` antes de
coordenadas/clave. El pulsador rival pausa conservando el progreso de ese ejercito
y posicion; el propio no interrumpe. La pantalla alterna cuenta atras/barra simulada
cada cuatro segundos. La app permite preparar el bando, editar los nombres
operativos (USOCOM/MOE por defecto), poner nombre a cada lugar (Oficina, Iglesia,
C. Mando.) y consultar ambos progresos cada 500 ms.
`#` confirma y `*` borra o pausa desde el resumen. La luz del bando activo se
enciende con parpadeo al descargar y queda fija al completar cada lugar; el zumbador permanece apagado. El progreso se pierde al reiniciar y no se
transmite por radio. Los receptores del modo nuevo deben aceptar `game_mode=5`;
los modos anteriores conservan su contrato. Comprobar los datos del evento antes de usarlo.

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
- `node2_mission` (segundo maletin; arranca en `DATA` sin configuracion NVS)
- `node2_mission_usb` (segundo maletin; DATA, USA fijo y Bluetooth desactivado)
- `node2_selftest` (diagnostico del segundo maletin)
- `node3`
- `node1_selftest`
- `field_dominion` (provisión de identidad por USB)
- `native_test`
- `native_field_test`

Comandos habituales:

```bash
pio run -e node1_mission
pio run -e node1
pio run -e node2
pio run -e node2_mission
pio run -e node2_mission_usb
pio run -e node2_selftest
pio run -e node3
pio run -e node1_selftest
pio run -e field_dominion
pio test -e native_test -e native_field_test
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

- validación de campo de `KING_OF_THE_HILL` y `RUSH_OR_SECTOR`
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
