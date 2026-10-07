# Tests

## Entornos

- `native_test`: pruebas del nucleo portable y de botones, teclado, luces, zumbadores y arbitraje SPI en PC. La HAL se compila contra dobles de Arduino/SPI en `test/support`, exclusivos de este entorno; no requiere placa ESP32.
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
- pinout fisico fijo y frecuencia de radio de 433 MHz
- botones GPIO32/2: estado inicial, antirrebote y flancos
- teclado: 12 teclas, presion/liberacion, rebotes, rollover del reloj y reinicializacion
- filas de teclado solo como INPUT y columnas en alta impedancia salvo una salida baja durante lectura
- dos grupos de luz y dos zumbadores: apagado, control individual y patrones temporizados
- un SPI compartido GPIO18/19/23 y CS independientes GPIO15/27
- self-test real con Serial/LCD/radio simulados: comandos completos, pulsos individuales de 150 ms, deadline cero tras rollover y apagado al salir

## Lo que no cubre `native_test`

- HAL real de LCD/LoRa, `board_init` y `src/app/*`
- continuidad electrica del SPI compartido, LCD `128x64`, LoRa ni timing real de ESP32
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

Despues, compilar los cuatro perfiles del cableado comun:

```bash
pio run -e node1 -e node2 -e node3 -e node1_selftest
```

Si Windows tiene dos instalaciones de PlatformIO, usar un unico Core para ambas
operaciones. En esta bancada esta instalado Core 6.2.0 en el entorno `penv`.
Para evitar interferencias con artefactos del IDE, la validacion puede usar:

```powershell
$env:PATH = (Join-Path $env:USERPROFILE '.platformio\penv\Scripts') + ';' + $env:PATH
$env:PLATFORMIO_BUILD_DIR = '.pio/build-wiring'
pio test -e native_test
pio run -e node1 -e node2 -e node3 -e node1_selftest
```

Estos ajustes afectan solo a la consola actual; los binarios quedan en
`.pio/build-wiring/<entorno>/firmware.bin`.

Validacion local del 2026-10-06 en `feature/game-nodes-core`, con Core 6.2.0:
primero `pio test -e native_test` (22/22 tests aprobados), despues
`pio run -e node1 -e node2 -e node3 -e node1_selftest` (los cuatro SUCCESS).
Logs completos en `.pio/wiring-native-validation.log` y
`.pio/wiring-build-validation.log`. Esta validacion no sustituye las pruebas
electricas, la confirmacion visual del perfil LCD ni la radio real en bancada.

Objetivo:

- validar reglas de estado, configuracion y serializacion sin depender de hardware
- reservar la validacion de bus SPI, LCD y LoRa real para bancada
- mantener una base rapida para endurecer `ESCALATION` sin tocar firmware de ESP32

## BLE portable

`test_native_ble` cubre codec/golden bytes, framing/versionado/longitudes, validación ASCII/timing/enums, mapping explícito a MatchConfig/NodeRuntimeConfig, reconstrucción de topología, revisión obsoleta, autorización de sesión física y security, rechazo en partida activa, aceptación en maintenance, flags, códigos de resultado, despacho a API y aplicación de tiempos a GameLogic. `test_native_selftest` añade comprobaciones BLE sin móvil y sin GPIO BLE. `native_test` fuerza IOP_ENABLE_BLE=0 y compila el manager sin NimBLE.

Ejecutar `pio test -e native_test`; no hace falta ESP32 ni móvil. Estas suites no prueban el host NimBLE/FreeRTOS ni radio real; ver `docs/ble-bringup.md` para esa validación.
