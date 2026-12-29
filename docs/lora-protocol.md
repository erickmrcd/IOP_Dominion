# LoRa Protocol

## Diagnóstico de campo

`field_dominion` conserva version 1 y `StatePacket` de 27 bytes. Sus lineas
Serial `[FIELD]` publican recepcion por ID, RSSI/SNR, edad, conectividad y
tickets; no se transmiten por radio. TX cuenta escritura local sin ACK. RX
cuenta paquetes con formato/checksum/ID validos, no certifica por si solo
coherencia de configuracion. CRC rechazado por el SX1278 no incrementa
necesariamente el contador de rechazos de software.

La prueba actual exige RX fresco 1 <- 2 y 2 <- 1, con ambos provisionados para
2 puntos y Dominio. Los heartbeat del perfil usan base `max(1000, N*500)` mas
`ID*53` ms, evitando periodos identicos; Stale/Offline son 3/5 periodos locales.
No es TDMA ni hay garantia de entrega. Los perfiles anteriores conservan sus
tiempos de red. Ver [instalador y prueba bidireccional](windows-flasher.md).

## Principio de autoridad

El servicio Bluetooth usa JSON v1 por SPP, un contrato separado documentado en
[bluetooth-control.md](bluetooth-control.md). No modifica `StatePacket`: sigue
version 1, 27 bytes. Los guardados anuncian modo, cantidad y revision con los
mensajes existentes; tiempos, claves y resto de parametros editables no viajan
por LoRa. Ajustar cada nodo y comprobar coherencia en radio real; igualdad de
revision por si sola no verifica igualdad de todos los parametros.

- cada nodo publica solo su estado local
- Escalada y Dominio derivan localmente sus resultados de los snapshots
- En Rey de la colina y Rush, el primer punto activo arbitra el progreso y
  el resultado, y lo replica a los demás puntos con `MODE_PROGRESS`
- LoRa no gobierna la maquina de estados local

## Capas

- `src/hal/lora_manager.*`: transporte del SX1278
- `include/core/protocol.h`: layout del payload
- `src/core/distributed_state.*`: validacion y registro remoto

## Tipos de mensaje

- `HELLO`
- `HEARTBEAT`
- `STATE_SNAPSHOT`
- `STATE_CHANGED`
- `CAPTURE_STARTED`
- `CAPTURE_PROGRESS`
- `CAPTURE_COMPLETED`
- `NEUTRALIZED`
- `ERROR_STATUS`
- `PING`
- `PONG`
- `SELF_TEST_PING`
- `ADMIN_COMMAND`
- `MATCH_CONFIG_ANNOUNCE`
- `MATCH_CONFIG_REQUEST`
- `SUPERIORITY_STARTED`
- `SUPERIORITY_LOST`
- `OBJECTIVE_WARNING`
- `OBJECTIVE_DISABLED`
- `MATCH_WON`
- `MODE_PROGRESS`

## Payload base

`StatePacket` actual: `27 bytes`.

```text
protocol_version     : 1 byte
message_type         : 1 byte
node_id              : 1 byte
node_role            : 1 byte
sequence             : 2 bytes
owner_state          : 1 byte
control_state        : 1 byte
active_team          : 1 byte
capture_progress     : 1 byte
token_count          : 2 bytes
logical_tick         : 4 bytes
uptime_ms            : 4 bytes
flags                : 1 byte
match_game_mode      : 1 byte
match_active_nodes   : 1 byte
match_config_rev     : 2 bytes
match_flags          : 1 byte
checksum             : 1 byte
```

## Que resume el payload

Estado local del nodo:

- owner local
- control state local
- progreso
- tokens locales

Resumen de configuracion de partida:

- modo de juego anunciado
- numero de nodos activos
- revision de configuracion
- flags de selector local, config lock, organizador presente y nodo activo/habilitado

## Flags

`flags`:

- `degraded_mode`
- `display_ready`
- `lora_ready`
- `self_test_active`

`match_flags`:

- selector local habilitado
- config bloqueada
- organizador presente
- nodo local activo en la partida
- nodo local habilitado para el modo

## Registro remoto

Cada nodo guarda por remoto:

- conectividad `Fresh/Stale/Offline/Unknown`
- estado local anunciado por ese nodo
- resumen de configuracion anunciada por ese nodo
- `role`
- si ese nodo es activo o habilitado segun la configuracion local

## Validacion

- version fija de protocolo
- checksum XOR simple
- tipo de mensaje conocido
- `game_mode` conocido
- Los snapshots se ordenan por `logical_tick`, con desempate por `sequence`
  modular. Un nodo que vuelve tras pasar a `Offline` puede anunciar su nuevo
  tick tras reiniciar.

## Uso actual de configuracion por radio

- `MATCH_CONFIG_ANNOUNCE` publica un resumen de configuracion local
- hoy no existe adopcion obligatoria automatica de esa configuracion
- el sistema detecta mismatch, pero no entra en consenso fuerte

## Progreso de Rey de la colina y Rush

`MODE_PROGRESS` tiene tipo 21 y conserva el paquete de 27 bytes y su
cabecera. Lo emite el primer punto activo junto al heartbeat y al cambiar
fase, sector o ganador. Los receptores lo guardan aparte de los snapshots.
Sirve para el marcador y el bloqueo de captura y no refresca el estado físico
de su emisor. Los participantes de ambos modos deben ejecutar firmware 1.5 o
posterior. El resto de modos conserva su formato y su contrato con organización.

| Campos | Rey de la colina | Rush |
| --- | --- | --- |
| `owner_state` | Ganador (0 pendiente, 1 azul, 2 rojo) | Ganador (mismos valores) |
| `control_state` | 1 si la colina está puntuando | 1 si la partida está en marcha |
| `logical_tick` | Milisegundos acumulados por azul | Milisegundos restantes |
| `token_count`, `capture_progress`, `active_team` | Bits 0–15, 16–23 y 24–31 del tiempo rojo, en ms | Mismo empaquetado para la cantidad de sectores tomados |

Se comprueban origen, rol, modo, total, revisión, checksum y rangos. Secuencia
y tiempo de actividad permiten descartar repeticiones de informes frescos.
El informe deja de habilitar captura si supera el umbral `Stale`. Los eventos
`SUPERIORITY_STARTED`, `SUPERIORITY_LOST`, `OBJECTIVE_WARNING`,
`OBJECTIVE_DISABLED` y `MATCH_WON` permanecen reservados.

## Mision local `DATA_DOWNLOAD`

`match_game_mode=5` identifica `DATA_DOWNLOAD`. Se conserva version 1 y tamano
27 bytes, sin nuevos campos ni mensajes. `App` emite `MATCH_CONFIG_ANNOUNCE` y
`HEARTBEAT` con `NEUTRAL_IDLE`, sin owner, equipo activo ni progreso de captura.
La pertenencia del nodo sigue activa, pero no se emite `kMatchFlagLocalNodeEnabled`.
Se mantienen RX y revision de timeout.

Coordenadas, claves, ejercito seleccionado (USA/ESP), tiempos y estados de cada
pareja ejercito/ubicacion quedan locales. El designador solo se expone por LCD
y en `status.army` del servicio Bluetooth; no se reutiliza `active_team` de LoRa. La cuenta
atras simula descarga y no depende de RX; no transfiere archivos ni verifica GPS.
`RF+` significa inicializacion del driver.

Los validadores previos que solo conocen modos 1..4 rechazan el modo 5. Recompilar
los participantes, incluido el organizador, con los encabezados comunes actualizados.
Los valores y layout anteriores siguen compatibles. No se incorpora control central
del progreso; la sincronizacion de configuracion en radio real sigue pendiente.

## Futuro previsto de transporte

- sincronizacion de config desde nodo organizador
- request/response de config
- CRC mas fuerte
- ACK selectivo
