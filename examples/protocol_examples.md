# Ejemplos de protocolo

## Snapshot neutral

```text
protocol_version=1
message_type=STATE_SNAPSHOT
node_id=1
node_role=POINT
owner_state=NONE
control_state=NEUTRAL_IDLE
active_team=NONE
capture_progress=0
token_count=100
logical_tick=1
uptime_ms=1000
flags=0b00000110
checksum=<xor>
```

## Snapshot durante captura azul

```text
protocol_version=1
message_type=STATE_SNAPSHOT
node_id=1
node_role=POINT
owner_state=NONE
control_state=BLUE_CAPTURING
active_team=BLUE
capture_progress=54
token_count=100
logical_tick=8
uptime_ms=81234
flags=0b00000110
checksum=<xor>
```

## Snapshot dominado por rojo

```text
protocol_version=1
message_type=STATE_SNAPSHOT
node_id=3
node_role=POINT
owner_state=RED
control_state=RED_OWNED
active_team=NONE
capture_progress=100
token_count=61
logical_tick=25
uptime_ms=182340
flags=0b00000110
checksum=<xor>
```
