# AGENTS.md

## Alcance de la rama

- `feature/hmi-control-node` representa la linea de trabajo del nodo de organizacion.
- Tratar la rama como firmware de supervision global, configuracion de partida y control HMI.
- No recentrar la rama en captura fisica local ni en la `state_machine` de un punto de campo.
- Mantener compatibilidad estructural con `feature/game-nodes-core`.

## Rol del organizador

- El nodo de organizacion forma parte del sistema Dominion.
- El organizador concentra configuracion de partida, supervision de red y operacion HMI.
- El organizador consume y extiende el mismo modelo comun que utilizan los nodos de campo.
- Los cambios de esta rama deben preservar `StatePacket`, `MatchConfig`, topologia y protocolo compartidos.

## Hardware objetivo de la rama

- Objetivo principal: `ESP32-S3`.
- Interfaz principal: HMI tactil de formato grande.
- Radio: modulo LoRa integrado en el mismo dominio del sistema.
- Operacion local sin dependencia de WiFi.
- Tratar pinout, panel tactil, controlador tactil y backend visual como elementos en validacion fisica.

## Reglas de arquitectura

- Preservar la separacion entre `app/`, `board/`, `core/`, `hal/`, `ui/`, `include/config/` y `docs/`.
- Mantener `distributed_state` como replica incremental de red.
- Mantener `game_mode_engine` como derivador del estado global compartido.
- Mantener `MatchConfig`, tipos, topologia y mensajes base en las capas comunes.
- Mantener la sesion de organizacion en `control_session`.
- Mantener el monitor de nodos en `node_registry`.
- Mantener separadas UI, modelo, protocolo y sesion de control.
- No mezclar la logica HMI con llamadas directas a LoRa.

## Reglas de protocolo

- Mantener `StatePacket` compatible con la rama de nodos de campo.
- Mantener las ampliaciones de control documentadas en `include/core/protocol.h`, `docs/control-protocol.md`, `docs/lora-protocol.md` y `examples/sample_payloads.md`.
- Integrar los mensajes de organizacion como extension del protocolo comun del sistema.
- Mantener coherencia entre configuracion central, vista global y red distribuida.

## Cambios que obligan documentacion

- Si cambia pinout o cableado del organizador, actualizar `docs/pinout.md`, `docs/wiring-bench.md` y `docs/wiring-final.md`.
- Si cambia bring-up del organizador o la integracion tactil/HMI, actualizar `docs/bringup-plan.md` y `docs/troubleshooting.md`.
- Si cambia `MatchConfig`, modos o topologia, actualizar `docs/match-configuration.md`, `docs/game-modes.md` y `docs/topology.md`.
- Si cambia UI o flujo HMI, actualizar `docs/ui-flow.md`, `docs/screen-map.md` y `docs/ui-layout.md`.
- Si cambia protocolo o payload LoRa, actualizar `docs/control-protocol.md`, `docs/lora-protocol.md`, `docs/lora-integration.md` y `examples/sample_payloads.md`.
- Si cambia la separacion funcional entre organizador y nodos de campo, actualizar `README.md` y `AGENTS.md` de esta rama.

## Criterios tecnicos

- Priorizar PlatformIO y compatibilidad realista con ESP32-S3.
- Evitar `String` dinamico. Priorizar buffers y estructuras estaticas.
- Mantener la HAL sobria y encapsulada.
- Mantener la arquitectura HMI separada del modelo comun de partida.
- Mantener la arquitectura escalable a mas nodos sin hardcodear siempre `3`.

## Validacion fisica

- El pinout del organizador permanece en validacion.
- El panel y el controlador tactil permanecen en validacion.
- El backend visual definitivo permanece en integracion.
- Los mensajes de control del organizador requieren validacion en radio real.
