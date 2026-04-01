# Troubleshooting

## La HMI no muestra nada

- comprobar que `IOP_ENABLE_ORGANIZATION_NODE_UI=1`
- comprobar que `IOP_ENABLE_DISPLAY=1`
- recordar que el backend actual es `hmi_stub`
- si no hay panel real aun, validar por logs serie

## No hay eventos tactiles

- el tactil actual es un stub de arquitectura
- falta integrar el controlador fisico concreto
- verificar que `IOP_ENABLE_TOUCH_UI=1`

## No aparecen nodos remotos

- comprobar frecuencia, sync word y pinout LoRa
- revisar que los nodos de campo siguen emitiendo `StatePacket`
- revisar timeout/stale threshold en `node_config.h`

## El estado global sale degradado

- revisar `distributed_state`
- revisar freshness de nodos activos
- confirmar que la topologia y `active_node_ids` coinciden con la partida real

## Hay mismatch de configuracion

- comparar `config_revision`
- comparar `game_mode`
- comparar `active_node_count`
- revisar si el organizador aplico draft local pero los nodos remotos siguen con revision anterior

## `CONFIG_PUSH` no cambia nada en remotos

- comportamiento esperado por ahora
- en esta rama el push esta modelado y serializado, pero sigue siendo placeholder
