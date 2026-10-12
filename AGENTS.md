# AGENTS.md

## Alcance de la rama

- `feature/game-nodes-core` representa la linea de trabajo de nodos de campo.
- Tratar la rama como firmware de captura local, red distribuida y UI de punto.
- No recentrar la rama en la HMI del nodo de organizacion ni en el plano central de control.
- Mantener compatibilidad con el nodo de organizacion mediante protocolo, configuracion y topologia compartidos.

## Hardware base fijo

- Mantener como hardware objetivo el `ESP32 DevKit` clasico con `CP2102`, la `LCD12864-06D` con `ST7565R` y el `RA-02` con `SX1278` a `433 MHz`.
- Mantener un unico bus SPI compartido entre display y LoRa.
- El pinout de `include/config/pinout_config.h` refleja el cableado fisico actual de los tres nodos de campo. No cambiarlo sin una decision explicita de hardware.
- Todo cambio futuro de cableado requiere actualizar `include/config/pinout_config.h`, `docs/pinout.md` y `docs/wiring-final.md`.
- No proponer sustituciones de hardware salvo como mejora futura no implementada y claramente separada.

## Reglas de arquitectura

- Preservar la separacion entre `app/`, `board/`, `core/`, `hal/`, `ui/`, `include/config/` y `docs/`.
- No mezclar logica de juego local con llamadas directas a hardware.
- La HAL es la unica capa que interactua directamente con GPIO y perifericos; la logica de juego no puede contener GPIO hardcodeados.
- No incrustar logica de modos globales dentro de `state_machine`.
- Mantener la configuracion por nodo en `include/config/node_config.h`.
- Mantener el protocolo LoRa en `include/core/protocol.h` y el transporte radio en `src/hal/lora_manager.*`.
- Mantener el arbitraje del SPI compartido en `src/hal/spi_bus.*`.
- Mantener la capa distribuida incremental: `distributed_state` replica nodos y `game_mode_engine` deriva estado global.
- Mantener el selector local como interfaz embarcada de servicio y configuracion de campo.

## Cambios que obligan documentacion

- Si cambia el pinout, actualizar `docs/pinout.md`, `docs/wiring-bench.md` y `docs/wiring-final.md`.
- Si cambia bring-up o self-test, actualizar `docs/bringup-plan.md` y `docs/troubleshooting.md`.
- Si cambia la maquina de estados local o tiempos fisicos, actualizar `docs/state-machine.md`.
- Si cambia la UI `128x64` o el selector local, actualizar `docs/ui-layout.md`.
- Si cambia protocolo o payload LoRa, actualizar `docs/lora-protocol.md` y `examples/sample_payloads.md`.
- Si cambia `MatchConfig`, modos o topologia, actualizar `docs/game-modes.md`, `docs/match-configuration.md` y `docs/topology.md`.
- Si cambia la relacion funcional con el nodo de organizacion, actualizar `README.md` y `AGENTS.md` de esta rama.

## Criterios tecnicos

- Priorizar PlatformIO y compatibilidad realista con ESP32.
- Evitar `String` dinamico. Priorizar buffers y estructuras estaticas.
- Mantener la HAL sobria y encapsulada.
- No asumir que el ESP32 mueve cargas de potencia directamente.
- Documentar cualquier salida de campo como controlada por `MOSFET` o driver externo.
- Mantener la arquitectura escalable a mas nodos sin hardcodear siempre `3`.

## Validacion fisica

- Prueba de bancada del 2026-10-10: por decision del usuario R2 pasa a GPIO33 y C3 permanece en GPIO32. BUZZER_2 queda deshabilitado y sin pin asignado para evitar interferencias; desconectar su driver de GPIO33. GPIO2 queda sin uso de campo. C3 usa pull-up interno; R2 no lleva resistencia adicional. Quedan pendientes la validacion de las doce teclas y el recableado de los otros nodos.
- El cableado actual es la referencia fisica; quedan pendientes sus comprobaciones electricas en bancada.
- No fijar como definitivo el perfil del LCD sin prueba fisica del modulo concreto.
- Considerar sensibles GPIO5/LCD_RESET y GPIO15/LCD_CS durante boot.
- GPIO34/35 (columnas C1/C2) y GPIO36/39 (pulsadores) son solo entrada y requieren pull-ups externos de 10 kohm a 3.3 V. GPIO32/C3 usa pull-up interno; el teclado escanea filas GPIO13/33/21/22.
- Tratar como pendiente de validacion cualquier sincronizacion de configuracion no probada en radio real.
