# LoRa Protocol

## Paquetes de estado

`StatePacket` sigue siendo el paquete base interoperable del sistema.

Mensajes relevantes en esta rama:

- `HEARTBEAT`
- `STATE_SNAPSHOT`
- `MATCH_CONFIG_ANNOUNCE`
- `ORGANIZER_HEARTBEAT`
- `ORGANIZER_STATUS`

## Paquetes de control

`OrganizerControlPacket` es la nueva estructura opcional para:

- `CONFIG_PUSH`
- `CONFIG_ACK`
- `MATCH_START`
- `MATCH_STOP`
- `MATCH_RESET`
- `ORGANIZER_PING`

## Compatibilidad

- `StatePacket` mantiene tamano estable
- los nodos de campo actuales pueden seguir ignorando el paquete de control
- la red no depende del organizador

## Estado real

- estado compartido: operativo
- control organizador: modelado, no cerrado
