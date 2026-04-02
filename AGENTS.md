# AGENTS.md

## Alcance de la rama

- `master` representa la vision global del repositorio.
- Tratar `master` como rama de referencia documental y coherencia transversal.
- No documentar `master` como firmware exclusivo de nodos de campo ni como firmware exclusivo del nodo de organizacion.

## Modelo del sistema

- El sistema se compone de nodos de campo y nodo de organizacion.
- Los nodos de campo concentran captura local, salidas de campo y UI de punto.
- El nodo de organizacion concentra configuracion de partida, supervision global y control HMI.
- Mantener compatibilidad entre ramas mediante `StatePacket`, `MatchConfig`, topologia, `distributed_state` y `game_mode_engine`.

## Reglas de arquitectura

- Preservar la separacion entre `app/`, `board/`, `core/`, `hal/`, `ui/`, `include/config/` y `docs/`.
- No mezclar logica local de juego con llamadas directas a hardware.
- No incrustar logica de modos globales dentro de `state_machine`.
- Mantener la configuracion por nodo en `include/config/node_config.h`.
- Mantener el protocolo LoRa en `include/core/protocol.h` y el transporte radio en `src/hal/lora_manager.*`.
- Mantener el arbitraje del SPI compartido en `src/hal/spi_bus.*` para los nodos de campo.
- Mantener la capa distribuida incremental: `distributed_state` replica nodos y `game_mode_engine` deriva estado global.

## Reglas de documentacion

- `README.md` de `master` describe el sistema completo y la separacion entre ramas.
- Si cambia el reparto de responsabilidades entre ramas, actualizar `README.md` y `AGENTS.md` en cada rama afectada.
- Si cambia el pinout de nodos de campo, actualizar `docs/pinout.md`, `docs/wiring-bench.md` y `docs/wiring-final.md`.
- Si cambia bring-up o self-test, actualizar `docs/bringup-plan.md` y `docs/troubleshooting.md`.
- Si cambia protocolo o payload LoRa, actualizar `docs/lora-protocol.md` y `examples/sample_payloads.md`.
- Si cambia `MatchConfig`, modos o topologia, actualizar `docs/game-modes.md`, `docs/match-configuration.md` y `docs/topology.md`.

## Criterios tecnicos

- Priorizar PlatformIO y compatibilidad realista con ESP32.
- Evitar `String` dinamico. Priorizar buffers y estructuras estaticas.
- Mantener la HAL sobria y encapsulada.
- No asumir que el ESP32 mueve cargas de potencia directamente.
- Documentar cualquier salida de campo como controlada por `MOSFET` o driver externo.
- Mantener la arquitectura escalable a mas nodos sin hardcodear siempre `3`.

## Validacion fisica

- Tratar el pinout de campo como pendiente de validacion en bancada.
- No fijar como definitivo el perfil del LCD sin prueba fisica del modulo concreto.
- Considerar sensibles los pines de strapping del ESP32 si se reutilizan como reservas de salida.
- Tratar el hardware y la HMI del nodo de organizacion como elementos en validacion fisica.
