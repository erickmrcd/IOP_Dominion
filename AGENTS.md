# AGENTS.md

## Reglas de trabajo

- Preservar la arquitectura modular: `app/`, `core/`, `hal/`, `ui/`, `include/config/` y `docs/`.
- No cambiar Arduino Nano, pantalla LCD12864 ST7565R SPI ni SX1278 salvo peticion explicita.
- No ignorar la restriccion 5V Nano frente a perifericos SPI a 3.3V. Si se toca este tema, documentarlo en `docs/level-shifting.md`.
- No proponer reles como solucion principal para las cargas a 12V. La base del proyecto asume MOSFETs o drivers equivalentes.
- Cualquier cambio en pinout, maquina de estados o protocolo LoRa debe reflejarse en `docs/wiring.md`, `docs/state-machine.md` o `docs/protocol-lora.md`.
- Priorizar PlatformIO, codigo sobrio, RAM contenida y compatibilidad realista con Nano.
- No mezclar logica de juego con acceso directo a hardware en la misma clase.
