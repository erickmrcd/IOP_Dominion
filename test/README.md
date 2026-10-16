# Tests

Carga del nodo 1 del 2026-10-16: `node1_mission` compilado e instalado en COM9
con hash verificado, usando `.pio/build-node1-blink` para aislar el directorio de
compilacion. Arranque con cuatro ubicaciones NVS, Bluetooth READY y sin brownouts
durante 15 segundos. Usa la logica de luces ya cubierta por los 70 casos nativos;
el usuario confirma visualmente el parpadeo durante descarga en esta unidad.
La finalizacion fisica de 15 minutos sigue pendiente de observacion.
Logs: `.pio/node1-blink-isolated-upload.log` y `.pio/node1-blink-boot.log`.

Actualizacion de parpadeo y credenciales del 2026-10-16: 70/70 casos aprobados.
Se prueban las dos fases de HAL, luz fija al completar cada ubicacion, pausa del
siguiente destino sin heredar la luz fija, indicacion por bando y rollover.
Los defaults de campo usan las nuevas coordenadas/claves y C. Mando.; los tests
del contrato de persistencia conservan una fixture DEMO explicita. Compilaron los
perfiles normal y USB y el USB se cargo en COM9 con hash verificado. Arranque
con datos de campo, USA fijo, Bluetooth desactivado y 15 s sin brownout. La
finalizacion fisica de 15 minutos no se da por realizada.
Logs: `.pio/node2-blink-*.log`.

Validacion de nombres y luces del 2026-10-16: 68/68 tests nativos aprobados.
La prueba integra el motor de descarga, formulario y HAL GPIO simulada para
ambos bandos: credenciales incorrectas, descarga, boton propio, pausa rival,
reanudar, abrir formulario, cancelar, completar y reset. Tambien comprueba
Oficina/Bunker/Centro de mando en LCD manteniendo autenticacion numerica.
Ambos perfiles de mision compilaron y el perfil USB se instalo en COM9 con hash
verificado, nombres correctos y 15 segundos sin brownout. El usuario confirmo
la luz azul encendida en descarga de Oficina y apagada al pausar; Serial registro
la descarga, boton propio sin interrupcion y pausa rival con tiempo conservado.
La finalizacion fisica de 15 minutos y el grupo rojo siguen pendientes.
Logs: `.pio/node2-lights-*.log`.

Validacion de bando fijo del 2026-10-16: 66/66 casos nativos aprobados,
`node2_mission` y `node2_mission_usb` compilados. El perfil USB se cargo en COM9
con hash verificado: un solo arranque y cero brownouts durante 30 segundos,
Bluetooth desactivado y USA fijo. No valida entradas ni descarga fisica completa.
Logs: `.pio/node2-usb-native.log`, `.pio/node2-usb-build.log`,
`.pio/node2-usb-upload.log` y `.pio/node2-usb-boot.log`.

## Entornos

La app dispone ademas de seis tests JUnit del contrato y validacion en
`android/DominionControl/app/src/test`. Compilacion APK, tests y lint:
`gradlew.bat :app:assembleDebug :app:testDebugUnitTest :app:lintDebug` desde su raiz.

- `native_test`: pruebas del nucleo portable y de botones, teclado, luces, zumbadores y arbitraje SPI en PC. La HAL se compila contra dobles de Arduino/SPI en `test/support`, exclusivos de este entorno; no requiere placa ESP32.
- `node1_selftest`: prueba embebida de bring-up para bancada con hardware real.
- `node2_selftest`: mismo diagnostico con ID 2 / BRAVO para el segundo maletin.
- `node2_mission`: perfil DATA del segundo maletin; [instalacion y prueba](../docs/second-case.md).
- `node2_mission_usb`: DATA con USA fijo y Bluetooth desactivado. Los tests de
  mision verifican entrada directa, ambos valores de bando fijo, rechazo del
  bando contrario, pausa/reanudacion, backspace, clave incorrecta y vuelta al selector normal.
- `node1_mission`: perfil del maletin, arranque directo en `DATA` con datos DEMO; prueba fisica en [scripted-mission.md](../docs/scripted-mission.md).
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
- botones GPIO36/39: estado inicial, antirrebote y flancos
- teclado: 12 teclas, presion/liberacion, rebotes, rollover del reloj y reinicializacion
- `test_native_inputs`: escaneo real de HAL simulada integrado con `game_logic`; `*`/`#` para captura, cancelacion, neutralizacion y recaptura, relevo entre tecla/boton sin reiniciar hold, ambos controles para selector, pulsaciones breves retenidas, boton activo al arrancar y rollover de hold
- columnas de teclado solo como entrada (C3 con pull-up interno) y filas en alta impedancia salvo una salida baja durante lectura; pulsadores independientes del teclado
- dos grupos de luz y BUZZER_1: apagado, control individual y patrones temporizados; BUZZER_2 sin pin no configura ni escribe GPIO33/R2
- un SPI compartido GPIO18/19/23 y CS independientes GPIO15/27
- self-test real con Serial/LCD/radio simulados: comandos completos, pulsos individuales de 150 ms, deadline cero tras rollover y apagado al salir

`test_native_mission` incorpora once casos: pausa/cambio/reanudacion con tiempo
exacto, rechazo de credenciales sin sustituir descarga, tres puntos completos y
reset RAM, rollover de reloj, configuracion invalida y ceros iniciales, formulario
con clave enmascarada y reintento, limites/backspace, paginacion de mas de tres
destinos, escaneo real de teclado en HAL simulada, avisos de fin de descarga y selector/topologia/protocolo
del modo `DATA`. Los otros 30 casos siguen cubriendo modos y hardware previos.

`test_native_settings` incorpora diez casos: persistencia/codec versionado, ajustes
atomicos invalidos, guardado completo y PIN opcional, rangos/tipos/duplicados,
version/operaciones, snapshot maximo sin codigo admin, framing fragmentado y
descarte, autenticacion/reconexion/rate limit, bloqueos de cambios y uso real de
tiempos configurados por `game_logic`. Total actual: 51 casos.

No simula el enlace RFCOMM, el almacenamiento Preferences fisico ni los callbacks
del stack Bluetooth de ESP32. Esas pruebas requieren telefono y bancada;
ver [bluetooth-control.md](../docs/bluetooth-control.md).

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

Despues, compilar los ocho perfiles del cableado comun:

```bash
pio run -e node1_mission -e node1 -e node2 -e node2_mission -e node2_mission_usb -e node2_selftest -e node3 -e node1_selftest
```

Si Windows tiene dos instalaciones de PlatformIO, usar un unico Core para ambas
operaciones. En esta bancada esta instalado Core 6.2.0 en el entorno `penv`.
Para evitar interferencias con artefactos del IDE, la validacion puede usar:

```powershell
$env:PATH = (Join-Path $env:USERPROFILE '.platformio\penv\Scripts') + ';' + $env:PATH
$env:PLATFORMIO_BUILD_DIR = '.pio/build-wiring'
pio test -e native_test
pio run -e node1_mission -e node1 -e node2 -e node2_mission -e node2_mission_usb -e node2_selftest -e node3 -e node1_selftest
```

Estos ajustes afectan solo a la consola actual; los binarios quedan en
`.pio/build-wiring/<entorno>/firmware.bin`.

Validacion local del 2026-10-06 en `feature/game-nodes-core`, con Core 6.2.0:
primero `pio test -e native_test` (22/22 tests aprobados), despues
`pio run -e node1 -e node2 -e node3 -e node1_selftest` (los cuatro SUCCESS).
Logs completos en `.pio/wiring-native-validation.log` y
`.pio/wiring-build-validation.log`. Esta validacion no sustituye las pruebas
electricas, la confirmacion visual del perfil LCD ni la radio real en bancada.

Validacion del pinout confirmado por esquema el 2026-10-09: `pio test -e native_test` aprobo 29/29 casos, incluida independencia entre pulsadores GPIO36/39 y teclado escaneado por filas. La validacion fisica de pulsaciones mantenidas sigue pendiente.

Prueba de bancada del 2026-10-10: el usuario intercambio C3/GPIO32 y R2/GPIO2. Se actualizo tambien la matriz fisica independiente del simulador y el pinout esperado: los 29 casos nativos pasaron. El simulador no representa cargas de la placa en GPIO2; validar las doce teclas y reset con teclas de R2 pulsadas y sueltas en hardware real.

Objetivo:

- validar reglas de estado, configuracion y serializacion sin depender de hardware
- reservar la validacion de bus SPI, LCD y LoRa real para bancada
- mantener una base rapida para endurecer `ESCALATION` sin tocar firmware de ESP32

Prueba R2/GPIO33 del 2026-10-10: matriz simulada con filas 13/33/21/22 y columnas 34/35/32. Pasaron los 30 casos nativos, incluido el comando 10 deshabilitado que conserva las teclas 4/5/6 y nunca activa R2 como salida de zumbador. Compilaron node1, node2, node3 y node1_selftest con Core 6.2.0. GPIO2 queda sin uso de campo. La simulacion no valida los niveles electricos reales.

Validacion de mision del 2026-10-11 con Core 6.2.0: `native_test` aprobo 41/41
casos (30 anteriores y 11 de mision). Compilaron `node1_mission`, `node1`, `node2`,
`node3` y `node1_selftest`. Logs en `.pio/mission-native-validation.log` y
`.pio/mission-build-validation.log`. La mision sigue pendiente de validacion
fisica completa, incluidos los 15 minutos y la legibilidad de las ocho filas.

`node1_mission` se cargo en COM9 y el arranque Serial confirmo tres puntos de
900000 ms con credenciales DEMO y ambos botones sueltos. Logs de carga/arranque:
`.pio/mission-upload-validation.log` y `.pio/mission-boot-validation.log`.

Validacion Bluetooth del 2026-10-11: 51/51 casos nativos aprobados (diez nuevos
de ajustes y acceso), cinco perfiles ESP32 compilados y `node1_mission` cargado
en COM9. El arranque confirmo `[BT] IOP-Dominion-1 READY CONFIG=DEFAULT`, tres
puntos DEMO de 900000 ms y botones sueltos. Logs en `.pio/bluetooth-*-validation.log`
y `.pio/bluetooth-build-final.log`.

Dominion Control genero `app-debug.apk`; los seis tests JUnit pasaron y lint
no reporto errores ni avisos. Log de Gradle en `.pio/android-validation.log`.
La validacion con telefono/enlace SPP, escritura NVS fisica
y funcionamiento simultaneo de radio/LCD/Bluetooth queda pendiente en bancada.
