# Tests

## Entornos

- `native_test`: pruebas unitarias del nucleo puro en PC. Compila solo `src/core/*` seleccionados y no depende de HAL Arduino ni de placa ESP32.
- `node1_selftest`: prueba embebida de bring-up para bancada con hardware real.
- pruebas manuales de integracion siguiendo [bringup-plan.md](/c:/Users/erick/Documents/IOP_Dominion/docs/bringup-plan.md).

## Cobertura actual de `native_test`

- `state_machine`
- `protocol`
- `distributed_state`
- `match_config`
- `game_mode_engine`
- `local_mode_selector`
- `game_logic`
- `token_system`
- `scheduler`

## Limites de `native_test`

- no valida `src/hal/*`, `src/board/*` ni `src/app/*`
- no valida SPI compartido, LCD `128x64`, LoRa ni timing real de ESP32
- no sustituye la validacion de radio y cableado en bancada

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

- validar reglas de estado y serializacion sin depender de hardware
- reservar la validacion de bus SPI, LCD y LoRa real para bancada
- minimizar retrabajo cuando lleguen los componentes
