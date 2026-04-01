# Tests

## Estrategia prevista

- `native_test`: pruebas unitarias del nucleo puro y de la arquitectura del organizador
- validacion manual de integracion siguiendo [bringup-plan.md](/c:/Users/erick/Documents/IOP_Dominion/docs/bringup-plan.md)

## Cobertura prevista en `native_test`

- protocolo base `StatePacket`
- serializacion de `OrganizerControlPacket`
- `distributed_state`
- `game_mode_engine`
- `match_config`
- `control_session`
- `node_registry`
- `global_match_state`
- navegacion basica de `ui_manager`

## Estado real

En este entorno de trabajo no habia `pio` disponible para ejecutar la suite. La estructura y los tests quedaron preparados, pero la ejecucion automatica queda pendiente de un entorno con PlatformIO accesible.
