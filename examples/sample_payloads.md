# Sample Payloads

## `StatePacket`

Payload binario base interoperable del sistema:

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

### Ejemplo conceptual `ORGANIZER_HEARTBEAT`

```text
message_type       = ORGANIZER_HEARTBEAT
node_id            = 4
node_role          = Organizer
sequence           = 18
owner_state        = None
control_state      = NEUTRAL_IDLE
capture_progress   = 0
token_count        = 0
logical_tick       = 7
uptime_ms          = 53210
flags              = display_ready | lora_ready
match_game_mode    = CONQUEST_SUPERIORITY
match_active_nodes = 3
match_config_rev   = 2
match_flags        = organizer_present | observer_only?0 | organizer_control_enabled
```

### Ejemplo conceptual `MATCH_CONFIG_ANNOUNCE`

```text
message_type       = MATCH_CONFIG_ANNOUNCE
node_id            = 4
node_role          = Organizer
sequence           = 31
control_state      = NEUTRAL_IDLE
match_game_mode    = KING_OF_THE_HILL
match_active_nodes = 4
match_config_rev   = 3
match_flags        = organizer_present | organizer_control_enabled | config_push_enabled
```

## `OrganizerControlPacket`

Payload placeholder de control organizador:

```text
protocol_version                : 1 byte
message_type                    : 1 byte
source_node_id                  : 1 byte
source_role                     : 1 byte
sequence                        : 2 bytes
config_revision                 : 2 bytes
game_mode                       : 1 byte
lifecycle_state                 : 1 byte
topology_preset                 : 1 byte
active_node_count               : 1 byte
active_node_mask                : 2 bytes
initial_team_tickets            : 2 bytes
round_time_limit_seconds        : 2 bytes
superiority_drain_step          : 1 byte
superiority_drain_interval_sec  : 2 bytes
control_flags                   : 1 byte
checksum                        : 1 byte
```

### Ejemplo conceptual `CONFIG_PUSH`

```text
message_type                   = CONFIG_PUSH
source_node_id                 = 4
source_role                    = Organizer
sequence                       = 9
config_revision                = 4
game_mode                      = RUSH_OR_SECTOR
lifecycle_state                = Ready
topology_preset                = HubAndSpoke
active_node_count              = 4
active_node_mask               = 0b00001111
initial_team_tickets           = 200
round_time_limit_seconds       = 900
superiority_drain_step         = 5
superiority_drain_interval_sec = 5
control_flags                  = apply_local | config_push_enabled | allow_match_control
```

### Estado real

- `StatePacket`: operativo y compatible
- `OrganizerControlPacket`: modelado y serializado, aun no endurecido en recepcion/ACK
