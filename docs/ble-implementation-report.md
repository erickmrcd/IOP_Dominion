# Implementación BLE v1 — game-nodes-ble

Fecha de validación de software: 2026-10-06. Rama `feature/game-nodes-ble`. Se conserva el hardware ESP32 DevKit/CP2102 + ST7565R + RA-02/SX1278 433 MHz, pinout y SPI compartido.

## Archivos creados

```text
include/config/ble_config.h
src/ble/ble_manager.h
src/ble/ble_manager.cpp
src/ble/ble_protocol.h
src/ble/ble_protocol.cpp
src/ble/ble_access_policy.h
src/ble/ble_access_policy.cpp
src/app/ble_application_api.h
src/app/ble_application_api.cpp
test/test_native_ble/test_main.cpp
test/test_native_ble/app_under_test.cpp
docs/ble-architecture.md
docs/ble-gatt-profile.md
docs/ble-protocol.md
docs/ble-security.md
docs/ble-bringup.md
docs/mobile-integration.md
docs/ble-implementation-report.md
```

## Archivos modificados

```text
README.md
AGENTS.md
platformio.ini
src/app/app.h
src/app/app.cpp
src/board/board_init.h
src/board/self_test.h
src/board/self_test.cpp
src/core/game_logic.h
src/core/game_logic.cpp
src/core/state_machine.h
src/core/state_machine.cpp
src/core/local_mode_selector.h
src/core/local_mode_selector.cpp
test/support/Arduino.h
test/test_native_selftest/test_main.cpp
test/README.md
docs/bringup-plan.md
docs/troubleshooting.md
docs/state-machine.md
docs/ui-layout.md
docs/game-modes.md
docs/match-configuration.md
docs/topology.md
```

Los logs/binarios y configuraciones temporales de validación se guardan bajo `.pio/`, ignorado por Git; no se cargó firmware al hardware ni se creó una app móvil.

## Árbol y flujo

```text
src/ble/
├── ble_manager.h/.cpp        NimBLE/GATT, cola estática y caché
├── ble_protocol.h/.cpp       codec, UUID, enums y DTO
└── ble_access_policy.h/.cpp  autorización central
src/app/ble_application_api.h/.cpp
```

Callback -> cola -> dispatcher/política -> Application API -> módulos existentes -> codec -> GATT/notification. NimBLE sólo reside en `ble_manager.cpp`. BLE no llama GPIO, LoRa, LCD ni state machine. App configura tiempos mediante GameLogic y usa los helpers de MatchConfig. El selector consume edges de botón en el mismo tick para impedir pérdida de pulsaciones; la configuración aceptada sincroniza su copia de trabajo.

## Perfil GATT y comandos

Sufijo UUID común: `-7b3a-4b6e-9f20-494f50444f4d`.

| Servicio | Característica | Properties |
| --- | --- | --- |
| d0101000 Device | d0101001 Identity | READ |
| d0102000 Status | d0102001 Status | READ / NOTIFY |
| d0102000 Status | d0102002 Remotes | READ / NOTIFY |
| d0103000 Configuration | d0103001 Config | READ / WRITE controlada |
| d0104000 Diagnostics | d0104001 Diagnostics | READ / NOTIFY |
| d0105000 Maintenance | d0105001 Command | WRITE |
| d0105000 Maintenance | d0105002 Response | READ / NOTIFY |

Definición completa y variaciones por flags: [ble-gatt-profile.md](ble-gatt-profile.md). Formatos Little-endian, offsets, enums y códigos 0 success / 1 rejected / 2 invalid_argument / 3 forbidden_state / 4 unsupported / 5 internal_error: [ble-protocol.md](ble-protocol.md).

Soportados: GET_STATUS, GET_CONFIG, SET_CONFIG, GET_DIAGNOSTICS, RUN_SELF_TEST, REQUEST_SNAPSHOT, CLEAR_ERRORS. ENTER/EXIT_MAINTENANCE_MODE y RESTART_SUBSYSTEM están reservados y devuelven unsupported. Configuración sensible exige sesión de selector abierta físicamente; owner neutral no desbloquea el runtime normal. No se permite configurar durante self-test. Seguridad opcional exige passkey provisionado.

## Validación de software

PlatformIO 6.2.0, Espressif32 6.13.0, Arduino ESP32 2.0.17, NimBLE-Arduino 2.3.6. Compilación sin advertencias del compilador observadas en los logs finales. Análisis de la capa portátil con `g++ -std=c++17 -Wall -Wextra -Werror -fsyntax-only`: PASS. `git diff --check`: PASS con normalización CRLF del repositorio.

| Comando | Resultado | RAM estática | Flash |
| --- | --- | --- | --- |
| pio test -e native_test | PASS, 38/38 casos, cuatro suites | — | — |
| pio run -e node1 | SUCCESS | 39628 bytes (12.1%) | 646345 bytes (49.3%) |
| pio run -e node2 | SUCCESS | 39628 bytes (12.1%) | 646361 bytes (49.3%) |
| pio run -e node3 | SUCCESS | 39628 bytes (12.1%) | 646361 bytes (49.3%) |
| pio run -e node1_selftest | SUCCESS | 39628 bytes (12.1%) | 646501 bytes (49.3%) |

RAM estática no mide heap runtime del stack BLE. Medir heap mínimo, latencia y alimentación sobre placa antes de confirmar margen operativo.

Tests BLE: codec/golden bytes, framing, versiones, validación de enums/ASCII/tiempos, mapping a modelos existentes, topología, revisión, política física/security/flags, rechazo durante partida, aceptación de maintenance, errores, API, tiempos de GameLogic y manager nativo sin stack. Los tests de App real usan únicamente stubs de board/LCD/LoRa y simulan botones para abrir/cerrar selector y ejecutar/salir del self-test sin perder configuración. La suite de self-test verifica BLE sin móvil.

Logs: `.pio/ble-native-validation.log`, `.pio/ble-build-validation.log`. Se usó `C:/Users/erick/.platformio/penv/Scripts/pio.exe` y `PLATFORMIO_BUILD_DIR=.pio/build-ble` para evitar conflicto con una instalación anterior 6.1.19 y builds automáticos del IDE. Los comandos equivalentes se ejecutaron secuencialmente; no se modificó la configuración del IDE.

Variantes adicionales de flags, ambas SUCCESS en `.pio/ble-options-validation.log`:

| Variante | Flags | RAM estática | Flash |
| --- | --- | --- | --- |
| ble_disabled_check | BLE=0 | 23664 bytes | 309777 bytes |
| ble_secure_check | Security=1, config writes=0, diagnostics=0, verbose logging=1 | 39628 bytes | 646789 bytes |

No se desplegó la variante de security y su clave de compilación es exclusivamente de prueba. Las variantes usan una configuración temporal bajo `.pio/`; los cinco entornos públicos de `platformio.ini` permanecen como antes.

## TODOs y validación física

- Persistencia autorizada de configuración administrativa en NVS, aún volátil.
- Provisión/revocación de claves/bonds y UX de seguridad definitiva; pairing configurado pero sin validación móvil real.
- Distribución/adopción completa de configuración por LoRa: sólo se usa el resumen existente; nombre/tiempos no se propagan.
- Métricas RSSI/SNR/RX/TX, batería/tensión y telemetría con contrato versionado.
- Aplicación Flutter y pruebas de interoperabilidad Android/iOS.
- Evaluar múltiples administradores sólo tras revisar sesiones, respuestas y permisos; v1 limita a uno.
- Mantener los modos KOTH/RUSH con el estado parcial heredado hasta completar sus reglas.

Con móvil y ESP32 real: verificar discovery/scan response, UUID y nombres de los tres nodos, long reads de Identity, MTU >=42 y SET_CONFIG de 39 bytes, CCCD y notifications por cambio, bloqueo de escrituras en runtime normal, apertura/cierre físico de selector, revisión/errores, self-test Serial 13/0, cambios de tiempos, reinicio a defaults, reconexión y descarte de sesiones antiguas, saturación de cola y recuperación, pairing/bonding cuando se habilite security, convivencia BLE/LoRa/LCD, heap mínimo, watchdog, consumo y estabilidad del rail de 3.3 V. Guía detallada: [ble-bringup.md](ble-bringup.md). **Todas estas comprobaciones físicas siguen pendientes.**
