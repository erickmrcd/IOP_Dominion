# AGENTS.md

## Reglas de trabajo para este repositorio

- Preservar la arquitectura modular: `app/`, `core/`, `hal/`, `ui/`, `include/config/` y `docs/`.
- Priorizar PlatformIO para build, configuración y dependencias. No introducir flujo principal para Arduino IDE clásico.
- No mezclar lógica de juego con acceso hardware directo en la misma clase.
- Cualquier cambio grande de arquitectura debe quedar reflejado en `README.md` y en la documentación de `docs/`.
- Cualquier cambio en el protocolo LoRa o en la máquina de estados debe documentarse en `docs/protocol-lora.md` y `docs/state-machine.md`.
- Evitar dependencias nuevas salvo justificación clara de mantenimiento o necesidad técnica.
- Mantener las dudas eléctricas, pinout provisional y compatibilidad 5V/12V explícitamente documentadas; no convertir supuestos en hechos sin validación.

