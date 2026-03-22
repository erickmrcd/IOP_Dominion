# AGENTS.md

## Hardware base fijo

- Mantener como hardware objetivo el ESP32 DevKit clasico con CP2102, la LCD12864-06D ST7565R SPI y el RA-02 SX1278 a 433 MHz.
- No proponer sustituciones de hardware salvo como mejora futura no implementada y claramente separada.
- Asumir un unico bus SPI compartido entre display y LoRa.

## Reglas de arquitectura

- Preservar la separacion entre `app/`, `board/`, `core/`, `hal/`, `ui/`, `include/config/` y `docs/`.
- No mezclar logica de juego local con llamadas directas a hardware.
- No incrustar logica de modos globales dentro de `state_machine`.
- Mantener la configuracion por nodo en `include/config/node_config.h`.
- Mantener el protocolo LoRa en `include/core/protocol.h` y el transporte radio en `src/hal/lora_manager.*`.
- Mantener el arbitraje del SPI compartido en `src/hal/spi_bus.*`.
- Mantener la capa distribuida incremental: `distributed_state` replica nodos; `game_mode_engine` deriva estado global.

## Cambios que obligan documentacion

- Si cambia el pinout, actualizar `docs/pinout.md`, `docs/wiring-bench.md` y `docs/wiring-final.md`.
- Si cambia bring-up o self-test, actualizar `docs/bringup-plan.md` y `docs/troubleshooting.md`.
- Si cambia la maquina de estados local o tiempos fisicos, actualizar `docs/state-machine.md`.
- Si cambia la UI 128x64 o el selector local, actualizar `docs/ui-layout.md`.
- Si cambia protocolo o payload LoRa, actualizar `docs/lora-protocol.md` y `examples/sample_payloads.md`.
- Si cambia `MatchConfig`, modos o topologia, actualizar `docs/game-modes.md`, `docs/match-configuration.md` y `docs/topology.md`.

## Criterios tecnicos

- Priorizar PlatformIO y compatibilidad realista con ESP32.
- Evitar `String` dinamico salvo necesidad justificada.
- Mantener la HAL sobria y encapsulada.
- No asumir que el ESP32 movera cargas de potencia directamente.
- Documentar cualquier salida de campo como controlada por MOSFET o driver externo.
- Mantener la arquitectura escalable a mas nodos sin hardcodear siempre `3`.

## Validacion fisica

- Tratar el pinout actual como provisional hasta bancada.
- No fijar como definitivo el perfil del LCD sin prueba fisica del modulo concreto.
- Considerar sensibles los pines de strapping del ESP32 si se reutilizan como reservas de salida.
- Marcar como provisional cualquier comportamiento de sincronizacion de configuracion no validado en radio real.
