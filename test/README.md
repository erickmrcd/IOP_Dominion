# Tests

## Entornos

- `native_test`: pruebas unitarias del nucleo puro en PC. Compila solo la parte portable del motor y no depende de HAL Arduino ni de placa ESP32.
- `node1_selftest`: prueba embebida de bring-up para bancada con hardware real.
- pruebas manuales de integracion siguiendo [bringup-plan.md](/c:/Users/erick/Documents/IOP_Dominion/docs/bringup-plan.md).

## Cobertura actual de `native_test`

- `state_machine`
- `protocol`
- `distributed_state`
- `match_config`
- `game_mode_engine`
- `local_mode_selector`
- `ESCALATION` en mapas pequenos y grandes
- pausa de escalada en estado degradado

## Lo que no cubre `native_test`

- `src/hal/*`, `src/board/*` ni `src/app/*`
- SPI compartido, LCD `128x64`, LoRa ni timing real de ESP32
- radio real, topologia en campo o integracion con el nodo organizador
- latencias y perdidas reales de la red LoRa

## Ejecucion

Instalar dependencias de desarrollo:

```bash
python -m pip install -r requirements-dev.txt
```

Ejecutar tests nativos:

```bash
pio test -e native_test
```

Objetivo:

- validar reglas de estado, configuracion y serializacion sin depender de hardware
- reservar la validacion de bus SPI, LCD y LoRa real para bancada
- mantener una base rapida para endurecer `ESCALATION` sin tocar firmware de ESP32
