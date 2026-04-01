# Match Configuration

## Objetivo

`MatchConfig` sigue siendo el modelo comun de partida. En esta rama se usa como base del organizador y como fuente de compatibilidad con los nodos de campo.

## Campos principales

- `game_mode`
- `active_node_count`
- `active_node_ids`
- `topology`
- `topology_preset`
- `initial_team_tickets`
- `current_blue_tickets`
- `current_red_tickets`
- `superiority_drain_step`
- `superiority_drain_interval_ms`
- `local_token_count`
- `local_token_duration_ms`
- `preparation_time_seconds`
- `round_time_limit_seconds`
- `reset_grace_seconds`
- `observer_only_mode`
- `organizer_control_enabled`
- `config_push_enabled`
- `allow_match_control`
- `config_revision`

## Capas de la configuracion

### Config activa

- la usa `distributed_state`
- la usa `game_mode_engine`
- se anuncia por `MATCH_CONFIG_ANNOUNCE`

### Config draft

- vive en `control_session`
- se edita desde la HMI
- no afecta a la red hasta aplicarla localmente

## Revisionado

- `config_revision` se incrementa al aplicar el draft local
- sirve para detectar mismatch de configuracion entre nodos

## Presets de topologia

- `Linear`
- `HubAndSpoke`
- `Triangle`
- `Custom`

## Estado real

Implementado:

- draft local
- aplicacion local
- revisionado
- serializacion parcial a `OrganizerControlPacket`

Pendiente:

- editor tactil completo por campo
- persistencia si finalmente se decide necesaria
