# LoRa Protocol

## Capa

El protocolo de estado vive en `include/core/protocol.h`. `src/hal/lora_manager.*` solo se encarga del transporte sobre SX1278.

## Tipos de mensaje

- `HELLO`: anuncio basico de presencia
- `HEARTBEAT`: presencia periodica sin cambio funcional relevante
- `STATE_SNAPSHOT`: snapshot completo del estado local
- `SELF_TEST_PING`: trama minima usada en bring-up/self-test
- `ADMIN_COMMAND`: reservado

## Payload base

Campos actuales:

- version de protocolo
- tipo de mensaje
- `node_id`
- `node_role`
- `owner_state`
- `control_state`
- `active_team`
- progreso de captura
- `token_count`
- `logical_tick`
- `uptime_ms`
- `flags`
- `checksum`

## Flags

- `degraded_mode`
- `display_ready`
- `lora_ready`
- `self_test_active`

## Validacion

- checksum XOR simple sobre el payload
- version de protocolo fija
- hooks claros para evolucionar a CRC mas fuerte o ACK si hace falta

## Sincronizacion basica

- cada nodo incrementa `logical_tick` cuando cambia su estado local relevante
- el receptor descarta snapshots mas antiguos del mismo nodo
- los nodos remotos expiran por timeout local si dejan de recibirse heartbeats/snapshots

## Parametros radio

Base actual:

- 433 MHz
- `sync word` comun
- potencia TX configurable por nodo
- bandwidth, spreading factor y coding rate fijados en `hardware_config.h`

## Futuro no implementado aun

- ACK/reintentos
- antireplay mas fuerte
- compresion de payloads
- mensajes dedicados para organizacion
