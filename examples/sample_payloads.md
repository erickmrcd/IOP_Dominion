# Sample Payloads

Payload binario base definido en `include/core/protocol.h`:

```text
protocol_version : 1 byte
message_type     : 1 byte
node_id          : 1 byte
node_role        : 1 byte
owner_state      : 1 byte
control_state    : 1 byte
active_team      : 1 byte
capture_progress : 1 byte
token_count      : 2 bytes
logical_tick     : 4 bytes
uptime_ms        : 4 bytes
flags            : 1 byte
checksum         : 1 byte
```

Ejemplo conceptual de `STATE_SNAPSHOT`:

```text
protocol_version = 1
message_type     = STATE_SNAPSHOT
node_id          = 2
node_role        = Point
owner_state      = Blue
control_state    = BLUE_OWNED
active_team      = None
capture_progress = 100
token_count      = 87
logical_tick     = 42
uptime_ms        = 123456
flags            = display_ready | lora_ready
checksum         = xor(bytes[0..18])
```

Ejemplo conceptual de `SELF_TEST_PING`:

```text
message_type     = SELF_TEST_PING
node_id          = 1
control_state    = NEUTRAL_IDLE
flags            = lora_ready | self_test_active
```
