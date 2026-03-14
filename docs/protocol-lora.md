# Protocolo LoRa propuesto

## Objetivo

Mantener una sincronización simple y extensible entre nodos de punto, permitiendo más adelante un nodo de organización.

## Estrategia general

- cada nodo es autoritativo sobre su propio estado local
- cada nodo emite snapshots periódicos y también al detectar cambios relevantes
- los demás nodos almacenan el último snapshot válido por `node_id`
- la resolución de vigencia se apoya en `logical_tick` y en tiempo local de recepción

## Mensajes base

### `STATE_SNAPSHOT`

Snapshot completo del nodo emisor.

Campos:

- `protocol_version`
- `node_id`
- `role`
- `message_type`
- `owner_state`
- `control_state`
- `active_team`
- `capture_progress`
- `token_count`
- `logical_tick`
- `uptime_ms`
- `checksum`

### `HEARTBEAT`

Puede reutilizar el mismo payload que `STATE_SNAPSHOT` con distinto `message_type`, para simplificar parser y evolución.

### Futuro

- `ACK`
- `PING`
- `CONFIG_SYNC`
- `ADMIN_COMMAND`

## Ejemplo de payload lógico

```text
protocol_version: 1
node_id: 2
role: POINT
message_type: STATE_SNAPSHOT
owner_state: BLUE
control_state: BLUE_OWNED
active_team: NONE
capture_progress: 100
token_count: 73
logical_tick: 41
uptime_ms: 182340
checksum: 0x7A
```

## Checksum

La base implementa un checksum XOR simple sobre todos los bytes del paquete excepto el propio campo `checksum`.

No sustituye a una estrategia robusta de integridad, pero sirve como defensa ligera adicional y es fácil de depurar.

## Sincronización entre nodos

Estrategia inicial:

1. emitir snapshot periódico cada intervalo fijo
2. emitir snapshot inmediato al cambiar de estado o variar tokens
3. aceptar el último paquete válido por nodo
4. marcar un nodo como `offline` si supera el timeout de recepción

## Nodo de organización futuro

Se reserva `node_id = 4` y `role = ADMIN` para:

- monitorización del estado global
- recogida de telemetría
- inyección futura de configuración o comandos

La base actual no lo hace autoritativo sobre los nodos de punto.

## TODO tecnico

- decidir si `STATE_SNAPSHOT` y `HEARTBEAT` seguiran compartiendo payload o si se separaran
- definir ACK y reintentos cuando se mida la calidad real del enlace
- concretar politica de deduplicacion y orden de paquetes usando `logical_tick`
- valorar firma o CRC mas robusto si el entorno RF resulta ruidoso
