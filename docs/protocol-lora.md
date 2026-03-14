# Protocolo LoRa propuesto

## Objetivo

Difundir el estado de cada punto con un payload corto y estable, sin meter capas pesadas que no encajan bien con el Nano.

## Principios

- cada nodo es autoritativo sobre su propio estado
- el medio radio no aporta direccionamiento de aplicacion, asi que el payload incluye `node_id`
- se transmiten snapshots completos y no diffs
- el receptor conserva el ultimo snapshot valido por nodo

## Tipos de mensaje

- `HELLO`
- `HEARTBEAT`
- `STATE_SNAPSHOT`
- `ACK` reservado
- `ADMIN_COMMAND` reservado

En esta base se usan `HEARTBEAT` y `STATE_SNAPSHOT`.

## Payload base

Campos del paquete binario:

- `protocol_version`
- `message_type`
- `node_id`
- `node_role`
- `owner_state`
- `control_state`
- `active_team`
- `capture_progress`
- `token_count`
- `logical_tick`
- `uptime_ms`
- `flags`
- `checksum`

## Flags propuestos

Bits reservados:

- bit 0: `degraded_mode`
- bit 1: `display_ready`
- bit 2: `lora_ready`

## Ejemplo de snapshot

```text
protocol_version = 1
message_type     = STATE_SNAPSHOT
node_id          = 2
node_role        = POINT
owner_state      = BLUE
control_state    = BLUE_OWNED
active_team      = NONE
capture_progress = 100
token_count      = 73
logical_tick     = 41
uptime_ms        = 182340
flags            = 0b00000110
checksum         = 0x7A
```

## Sincronizacion

Estrategia base:

1. enviar `STATE_SNAPSHOT` al cambiar de estado o tokens
2. enviar `HEARTBEAT` periodico aunque no haya cambios
3. descartar paquetes con checksum invalido
4. descartar snapshots obsoletos si `logical_tick` es menor al ultimo conocido del mismo nodo
5. marcar un remoto como offline si supera timeout local de recepcion

## Manejo basico de conflicto

Esta base no intenta resolver conflictos distribuidos complejos:

- cada nodo manda solo sobre su propio punto
- no existe consenso global
- si llegan snapshots fuera de orden, gana el `logical_tick` mas reciente de ese `node_id`

## TODO tecnico

- decidir si `HELLO` y `HEARTBEAT` tendran tratamiento propio
- medir si hace falta bajar aun mas frecuencia SPI o parametros de radio
- anadir ACK y reintentos si las pruebas de campo lo justifican
