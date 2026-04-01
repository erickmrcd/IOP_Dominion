# AGENTS.md

## Rama objetivo

- Esta rama representa un nodo de organizacion del sistema Dominion.
- No tratarla como rama principal de nodos de captura fisica.
- Mantener compatibilidad conceptual con la rama principal de nodos de juego.
- No romper el protocolo compartido ni el modelo comun de partida.

## Hardware objetivo de esta rama

- Objetivo principal: `ESP32-S3`.
- Interfaz principal: pantalla HMI tactil grande.
- Radio: modulo LoRa externo compatible con el ecosistema Dominion.
- No asumir dependencia obligatoria de WiFi.
- Tratar pinout, panel tactil y backend visual como provisionales hasta validacion fisica.

## Reglas de arquitectura

- Preservar la separacion entre `app/`, `board/`, `core/`, `hal/`, `ui/`, `include/config/` y `docs/`.
- Mantener `distributed_state` como replica incremental de red.
- Mantener `game_mode_engine` como derivador del estado global compartido.
- Mantener `MatchConfig`, tipos, topologia y mensajes base en las capas comunes.
- Mantener la sesion de organizacion en `control_session`.
- Mantener el monitor de nodos en `node_registry`.
- Mantener separadas UI, modelo, protocolo y sesion de control.
- No mezclar la logica HMI con llamadas directas a LoRa.
- No recentrar la rama en `state_machine` ni en logica fisica de captura local.

## Reglas de protocolo

- Mantener `StatePacket` compatible con la rama principal.
- Cualquier ampliacion de control debe documentarse en `include/core/protocol.h`, `docs/control-protocol.md`, `docs/lora-protocol.md` y `examples/sample_payloads.md`.
- Los mensajes de organizacion deben ser extensibles y opcionales.
- No convertir al organizador en dependencia obligatoria del ecosistema.

## Cambios que obligan documentacion

- Si cambia pinout o cableado provisional, actualizar `docs/pinout.md`, `docs/wiring-bench.md` y `docs/wiring-final.md`.
- Si cambia bring-up del organizador o tactil/HMI, actualizar `docs/bringup-plan.md` y `docs/troubleshooting.md`.
- Si cambia `MatchConfig`, modos o topologia, actualizar `docs/match-configuration.md`, `docs/game-modes.md` y `docs/topology.md`.
- Si cambia UI o flujo HMI, actualizar `docs/ui-flow.md`, `docs/screen-map.md` y `docs/ui-layout.md`.
- Si cambia protocolo o payload LoRa, actualizar `docs/control-protocol.md`, `docs/lora-protocol.md`, `docs/lora-integration.md` y `examples/sample_payloads.md`.

## Criterios tecnicos

- Priorizar PlatformIO y compatibilidad realista con ESP32-S3.
- Evitar `String` dinamico salvo necesidad justificada.
- Mantener HAL sobria y encapsulada.
- Tratar el backend HMI actual como placeholder honesto.
- Marcar como provisionales todas las piezas no validadas en radio real o hardware real.
- Mantener la arquitectura escalable a mas nodos sin hardcodear siempre `3`.

## Validacion fisica

- El pinout actual del organizador es provisional.
- El backend visual real sigue pendiente de panel concreto.
- El tactil actual es un stub de arquitectura, no un driver fisico validado.
- Los mensajes de control del organizador siguen en placeholder hasta validacion de radio real.
