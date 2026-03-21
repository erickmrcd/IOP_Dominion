# Tests

Estrategia prevista:

- `native_test`: pruebas unitarias del nucleo puro (`state_machine`, `protocol`, `token_system`, `scheduler`) sin HAL Arduino.
- `node1_selftest`: prueba embebida de bring-up para bancada con el hardware real.
- pruebas manuales de integracion siguiendo [bringup-plan.md](/c:/Users/erick/Documents/IOP_Dominion/docs/bringup-plan.md).

Objetivo:

- validar reglas de estado y serializacion sin depender de hardware
- reservar la validacion de bus SPI, LCD y LoRa real para bancada
- minimizar retrabajo cuando lleguen los componentes
