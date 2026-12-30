# Sample Payloads

## Telemetria de campo por USB Serial

Ejemplo de `field_dominion`; no es un payload LoRa nuevo:

```text
[FIELD] {"node":1,"peer":2,"mode":2,"nodes":2,"revision":1,"radio":1,"tx":10,"tx_fail":0,"rx":8,"rejected":0,"seen":1,"health":"ON","age":120,"rssi":-70,"snr":8.0,"owner":"B","blue_tickets":100,"red_tickets":99}
```

Para probar ambos sentidos hace falta tambien la linea de node 2 / peer 1.
Los valores son ilustrativos, no mediciones de campo. Se mantienen los mensajes
LoRa existentes y sus 27 bytes. [Procedimiento](../docs/windows-flasher.md).

## Servicio local Bluetooth

Mensajes JSON terminados en LF, independientes del payload LoRa:

```json
{"v":1,"id":1,"op":"auth","pin":"246810"}
{"v":1,"id":1,"ok":true,"op":"auth"}
{"v":1,"id":2,"op":"get"}
{"v":1,"id":3,"op":"pause"}
{"v":1,"id":4,"op":"reset"}
```

`set` exige `base_revision` actual y `config` completo. Ejemplo completo de ajustes,
snapshot y limites en [bluetooth-control.md](../docs/bluetooth-control.md).
Las coordenadas/claves son cadenas numericas para conservar ceros iniciales.

## Radio LoRa

Payload binario base definido en `include/core/protocol.h`:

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

Ejemplo conceptual de `HEARTBEAT`:

```text
message_type       = HEARTBEAT
node_id            = 1
node_role          = Point
sequence           = 18
owner_state        = None
control_state      = NEUTRAL_IDLE
capture_progress   = 0
token_count        = 100
logical_tick       = 7
uptime_ms          = 53210
flags              = display_ready | lora_ready
match_game_mode    = ESCALATION
match_active_nodes = 3
match_config_rev   = 1
match_flags        = local_selection_enabled | local_node_active | local_node_enabled
```

Ejemplo conceptual de `MATCH_CONFIG_ANNOUNCE`:

```text
message_type       = MATCH_CONFIG_ANNOUNCE
node_id            = 2
node_role          = Point
sequence           = 31
control_state      = NEUTRAL_IDLE
match_game_mode    = CONQUEST_SUPERIORITY
match_active_nodes = 3
match_config_rev   = 2
match_flags        = local_selection_enabled | local_node_active | local_node_enabled
```

Ejemplo conceptual de `CAPTURE_STARTED`:

```text
message_type       = CAPTURE_STARTED
node_id            = 3
sequence           = 44
owner_state        = None
control_state      = BLUE_CAPTURING
active_team        = Blue
capture_progress   = 0
match_game_mode    = ESCALATION
```

Ejemplo de `MODE_PROGRESS` en Rush, con dos de tres sectores tomados:

```text
protocol_version   = 1
message_type       = MODE_PROGRESS (21)
node_id            = 1 (primer punto activo)
node_role          = Point
sequence           = 75
owner_state        = 0 (pendiente)
control_state      = 1 (en marcha)
active_team        = 0 (bits 24–31 del segundo contador)
capture_progress   = 0 (bits 16–23 del segundo contador)
token_count        = 2 (sectores tomados, bits 0–15)
logical_tick       = 42000 (milisegundos restantes)
match_game_mode    = RUSH_OR_SECTOR (4)
match_active_nodes = 3
match_config_rev   = 205
```

En un informe de Rey de la colina, `logical_tick` representa el tiempo
acumulado por azul y el segundo contador representa el de rojo.
El paquete lleva uptime, flags y checksum como el heartbeat.

Ejemplo conceptual de heartbeat del maletin, aun durante descarga de P1:

```text
protocol_version   = 1
message_type       = HEARTBEAT
node_id            = 1
node_role          = Point
owner_state        = None
control_state      = NEUTRAL_IDLE
active_team        = None
capture_progress   = 0
flags              = display_ready | lora_ready
match_game_mode    = DATA_DOWNLOAD (5)
match_active_nodes = 3 (nodos de red, no ubicaciones de mision)
match_config_rev   = 1
match_flags        = local_selection_enabled | local_node_active
```

Los campos `sequence`, `logical_tick`, `uptime_ms`, `token_count` y checksum siguen
presentes: el paquete completo mide 27 bytes. El anuncio inicial usa ese resumen
con `message_type=MATCH_CONFIG_ANNOUNCE`. No incluye credenciales, ejercito de
descarga ni tiempo restante. USA/ESP y su progreso por ubicacion son locales;
`active_team=None` se mantiene durante ambas descargas.

Por Bluetooth, el estado de la mision incluye el ejercito seleccionado:

```json
{"army":"ESP","completed":0,"active_point":0,"points":[{"state":1,"remaining_ms":895000}]}
```

Es un fragmento de `status`, no una trama LoRa. Los puntos y completados de esta
consulta pertenecen solo a ESP; seleccionar USA recupera su progreso separado.

Mensajes reservados para extensiones futuras del juego territorial:

- `SUPERIORITY_STARTED`
- `SUPERIORITY_LOST`
- `OBJECTIVE_WARNING`
- `OBJECTIVE_DISABLED`
- `MATCH_WON`

Hoy quedan preparados en el enum de protocolo, pero el `StatePacket` actual no lleva aun el estado global derivado serializado.

## Servicio Bluetooth: preparacion y telemetria ligera

```json
{"v":1,"id":4,"op":"select_army","army":"ESP"}
{"v":1,"id":5,"op":"status"}
```

Despues de autenticar, `status` devuelve `status.armies` con los dos bandos y
sus puntos (`state`, `remaining_ms`, `percent`), sin claves ni configuracion.
El nombre operativo seleccionado aparece en `status.army_name`; los nombres
editables estan en `config.mission.army_names:["USOCOM","MOE"]` de `get`/`set`.
`sample_ms` indica cuando muestreo el ESP32. La respuesta declara
`firmware:"scripted-live-2"` y `mission_ui:2`. No son mensajes LoRa.

## Nombre de posicion

Fragmento de `config.mission.points` en el servicio Bluetooth:

```json
[{"name":"Oficina","coordinates":"101","password":"1111"},
 {"name":"Iglesia","coordinates":"202","password":"2222"},
 {"name":"Centro de mando","coordinates":"303","password":"3333"}]
```

Las consultas ligeras incluyen `status.point_names:["Oficina","Iglesia",
"Centro de mando"]`, compartidos por ambos progresos. `get`/`set` no duplican
esta lista porque ya contienen `config.mission.points[].name`. No cambia LoRa.
