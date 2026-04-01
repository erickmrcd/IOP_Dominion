# Topology

## Objetivo

Mantener una topologia comun de partida compartida por nodos de juego y organizador.

## Presets implementados

- `Linear`
- `HubAndSpoke`
- `Triangle`
- `Custom`

## Datos de topologia

- `active_node_count`
- `active_node_ids`
- `NodeDescriptor`
- dependencias
- enlaces
- contribucion a superioridad

## Uso en esta rama

- la HMI muestra y edita el preset
- `match_topology` reconstruye los `NodeDescriptor`
- `game_mode_engine` sigue usando la topologia comun

## Estado real

- presets base implementados
- custom abierto para endurecimiento futuro
