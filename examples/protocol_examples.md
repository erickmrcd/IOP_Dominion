# Ejemplos de protocolo

## Snapshot de punto neutral

```text
node_id=1
message_type=STATE_SNAPSHOT
owner_state=NONE
control_state=NEUTRAL_IDLE
active_team=NONE
capture_progress=0
token_count=100
logical_tick=1
```

## Snapshot durante captura azul

```text
node_id=1
message_type=STATE_SNAPSHOT
owner_state=NONE
control_state=BLUE_CAPTURING
active_team=BLUE
capture_progress=54
token_count=100
logical_tick=8
```

## Snapshot de punto dominado por rojo

```text
node_id=3
message_type=STATE_SNAPSHOT
owner_state=RED
control_state=RED_OWNED
active_team=NONE
capture_progress=100
token_count=61
logical_tick=25
```

