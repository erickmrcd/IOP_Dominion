# Control Protocol

## Objetivo

Esta rama anade una capa de mensajes de organizacion sin romper `StatePacket`.

## Dos familias de mensajes

### Estado compartido

- transporte: `StatePacket`
- ya compatible con la rama principal
- incluye `HEARTBEAT`, `STATE_SNAPSHOT`, `MATCH_CONFIG_ANNOUNCE`, `ORGANIZER_HEARTBEAT`, `ORGANIZER_STATUS`

### Control de organizacion

- transporte: `OrganizerControlPacket`
- extensible y opcional
- no obligatorio para que la red funcione

## Mensajes modelados

- `CONFIG_PUSH`
- `CONFIG_ACK`
- `ORGANIZER_HEARTBEAT`
- `MATCH_START`
- `MATCH_STOP`
- `MATCH_RESET`
- `ORGANIZER_PING`
- `ORGANIZER_STATUS`

## `OrganizerControlPacket`

Campos principales:

- version
- tipo de mensaje
- nodo origen
- rol origen
- secuencia
- revision de config
- modo
- lifecycle
- topology preset
- `active_node_count`
- `active_node_mask`
- tickets iniciales
- `round_time_limit_seconds`
- `superiority_drain_step`
- `superiority_drain_interval_seconds`
- flags de control

## Compatibilidad

- `StatePacket` conserva tamano estable
- los nodos de campo pueden seguir funcionando aunque no entiendan `OrganizerControlPacket`
- el control activo sigue siendo opcional

## Estado real

Implementado:

- tipos y serializacion
- checksum
- cola de mensajes en `control_session`
- envio placeholder desde `lora_manager`

Pendiente:

- recepcion
- ACK real
- reintentos
- aplicacion remota efectiva
