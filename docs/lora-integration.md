# LoRa Integration

## Lo que se mantiene

- `distributed_state` sigue recibiendo snapshots de nodos
- `game_mode_engine` sigue trabajando desde estado replicado
- `MATCH_CONFIG_ANNOUNCE` sigue siendo el puente compatible con la red actual

## Lo que se anade

- `ORGANIZER_HEARTBEAT` como estado periodico del organizador
- `OrganizerControlPacket` para control futuro

## Flujo actual

1. nodos de campo emiten `StatePacket`
2. organizador replica por `distributed_state`
3. organizador deriva estado global
4. organizador puede aplicar draft local
5. organizador anuncia `MATCH_CONFIG_ANNOUNCE`
6. opcionalmente prepara `CONFIG_PUSH`

## Nota de compatibilidad

El sistema sigue pudiendo funcionar sin nodo organizador.

## Estado real

- recepcion de `StatePacket`: implementada
- emision de `MATCH_CONFIG_ANNOUNCE`: implementada
- emision de `OrganizerControlPacket`: placeholder
- recepcion de `OrganizerControlPacket`: no implementada
