# Contrato binario BLE v1

Codec: `src/ble/ble_protocol.*`. Todos los enteros sin signo salvo que una extensión documente lo contrario. **Little-endian**, offsets desde cero, tamaños en bytes. Ningún struct C++ se transmite por memcpy/reinterpret_cast. Booleanos 0/1. Paquetes de longitud o versión incorrectas no se aplican; extensión incompatible requiere nueva versión.

## Command / Response

Command: `[version:u8, opcode:u8, request_id:u16, payload]`. Sólo SET_CONFIG tiene payload, exactamente Config de 35 bytes; resto exactamente 4 bytes. `request_id` lo asigna el móvil y vuelve en la respuesta.

Response: `[version:u8, opcode:u8, request_id:u16, result:u8]`, 5 bytes. No incluye payload de dominio: después de success leer la característica correspondiente, cuyo snapshot ya fue actualizado antes de responder. `REQUEST_SNAPSHOT` fuerza además notifications de estado/remotos/diagnóstico. El ACK ATT no equivale a success del comando.

| Opcode | Comando | Estado v1 |
| --- | --- | --- |
| 1 | GET_STATUS | Soportado; publica snapshot y respuesta |
| 2 | GET_CONFIG | Soportado; publica configuración y respuesta |
| 3 | SET_CONFIG | Soportado sujeto a autorización y revisión |
| 4 | GET_DIAGNOSTICS | Soportado con flag diagnostics |
| 5 | RUN_SELF_TEST | Soportado en sesión física de servicio; inicia self-test interactivo existente |
| 6 | REQUEST_SNAPSHOT | Soportado; snapshot BLE, sin TX LoRa directo |
| 7 | ENTER_MAINTENANCE_MODE | Reservado, unsupported; entrada física |
| 8 | EXIT_MAINTENANCE_MODE | Reservado, unsupported; salida física/Serial |
| 9 | CLEAR_ERRORS | Soportado; limpia latch de saturación de cola |
| 10 | RESTART_SUBSYSTEM | Reservado, unsupported |

| Result | Nombre | Semántica |
| --- | --- | --- |
| 0 | success | Operación aceptada; RUN_SELF_TEST inicia y no certifica el hardware |
| 1 | rejected | Revisión obsoleta, autenticación ausente, self-test ya activo o cola llena |
| 2 | invalid_argument | Longitud, enum, timing, nombre o endpoint inválido |
| 3 | forbidden_state | Partida activa, sin desbloqueo físico, organizador/lock, configuración durante self-test |
| 4 | unsupported | Versión/opcode desconocido, función deshabilitada, cambio de identidad/rol o comando reservado |
| 5 | internal_error | Fallo del módulo de aplicación; conservado por el dispatcher |

Precedencia: validación de frame/endpoint; política central; codec y mapping; aplicación. Un SET_CONFIG sin permiso devuelve forbidden_state antes de validar campos del payload. Si seguridad ATT rechaza la escritura, puede no existir Response de aplicación.

Ejemplos: GET_STATUS id `0x1234`: `01 01 34 12`. Respuesta success: `01 01 34 12 00`. SET_CONFIG id 1: `01 03 01 00` + Config completo leído/modificado. Los dos endpoints admiten SET_CONFIG; Config rechaza cualquier otro opcode con invalid_argument.

## Config, 35 bytes

| Offset | Tamaño | Campo |
| --- | --- | --- |
| 0 | 1 | version=1 |
| 1 | 1 | node_id, inmutable en v1 |
| 2 | 1 | NodeRole, inmutable en v1 |
| 3 | 1 | GameModeType |
| 4 | 1 | active_node_count, 1..kMaxNetworkNodes (8 actualmente) |
| 5 | 2 | config_revision, revisión esperada en SET_CONFIG |
| 7 | 4 | superiority_hold_ms |
| 11 | 4 | capture_hold_ms |
| 15 | 4 | neutralize_hold_ms |
| 19 | 16 | nombre administrativo ASCII imprimible, padding cero |

Nombre no vacío, caracteres 32..126; si aparece NUL todos los bytes restantes deben ser cero. Un nombre de 16 caracteres no requiere NUL en el wire. Tiempos 100..3600000 ms. SET_CONFIG es atómico; no realiza clamps silenciosos. La revisión debe coincidir con MatchConfig actual; se incrementa mediante `bumpMatchConfigRevision` al aceptar (65535 pasa a 1). Repetir el mismo frame después del éxito devuelve rejected por revisión obsoleta.

MatchConfig gobierna modo, topología, número de nodos y hold. NodeRuntimeConfig gobierna captura, neutralización y nombre almacenado por App. No se expone escritura genérica de feature flags, pines, frecuencia radio, identidad ni tickets. Los cambios son **volátiles**, efectivos localmente al aceptar, se pierden al reiniciar. El selector se sincroniza con la configuración aceptada; cancelarlo no revierte una escritura BLE ya aceptada.

## Status, 20 bytes

| Offset | Tamaño | Campo |
| --- | --- | --- |
| 0 | 1 | version |
| 1 | 1 | node_id |
| 2 | 1 | NodeRole |
| 3 | 1 | ControlState |
| 4 | 1 | Team owner |
| 5 | 1 | ObjectiveAvailability |
| 6 | 1 | GameModeType |
| 7 | 1 | MatchStateQuality |
| 8 | 1 | GlobalSuperiorityState |
| 9 | 1 | Team winner |
| 10 | 1 | LoRa initialized/available |
| 11 | 1 | distributed layer enabled |
| 12 | 1 | AccessMode |
| 13 | 1 | SelfTestState |
| 14 | 2 | error flags |
| 16 | 2 | config_revision |
| 18 | 1 | capture_progress_percent |
| 19 | 1 | flags: bit0 global degraded; bit1 config mismatch; bit2 organizer present; bit3 config locked |

## Remotes

`[version:u8, count:u8, {node_id:u8, NodeConnectivityState:u8} * count]`. Sólo entradas conocidas por la tabla (incluye Unknown no visto todavía), excluye nodo local. Orden de tabla por identidad. Máximo 8 entradas de capacidad, payload 18 bytes. No significa que existan 8 dispositivos físicos. La app reconstruye Fresh/Stale/Offline/Unknown por entrada; reconcilia con lecturas tras reconexión.

## Diagnostics, 20 bytes

| Offset | Tamaño | Campo |
| --- | --- | --- |
| 0 | 1 | version |
| 1 | 1 | LoRa initialized/available |
| 2 | 1 | BLE health: bit0 stack; bit1 advertising ahora; bit2 nombre verificado; bit3 GATT; bit4 conectado; bit5 advertising verificado en bring-up |
| 3 | 1 | SelfTestState |
| 4 | 4 | uptime_ms (wrap uint32) |
| 8 | 2 | error flags |
| 10 | 1 | reset reason ESP-IDF |
| 11 | 2 | self-test checks |
| 13 | 1 | telemetry validity=0 en v1 |
| 14 | 6 | reservado=0 |

Error flags: bit0 display unavailable, bit1 LoRa unavailable, bit2 config mismatch, bit3 BLE unavailable, bit4 queue overflow. Los primeros cuatro reflejan salud actual y no se pueden ocultar con CLEAR_ERRORS. Bits desconocidos deben conservarse/ignorarse según UX, no interpretarse como flags existentes.

Self-test checks: bit0 SPI, bit1 LCD init, bit2 LoRa init, bit3 BUTTON_1 visto, bit4 BUTTON_2 visto, bit5 keypad visto, bit6 stack BLE, bit7 advertising verificado, bit8 nombre BLE correcto, bit9 GATT creado, bit10 BLE comprobado. Fase Completed indica salida del test, no que todas las cargas físicas hayan pasado. Pulsos y teclas requieren interacción física/Serial; no hay comandos BLE de activación de salidas.

Reset reason usa `esp_reset_reason()` del framework: 0 unknown, 1 power-on, 2 external, 3 software, 4 panic, 5 interrupt watchdog, 6 task watchdog, 7 other watchdog, 8 deep sleep, 9 brownout, 10 SDIO; interpretar otros valores como desconocidos y no como errores de codec. RSSI/SNR, contadores RX/TX, batería, tensión y telemetría futura **no están disponibles**. Ceros reservados no equivalen a mediciones; una ampliación necesita contrato/versionado.

## Identity

`[version:u8, node_id:u8, role:u8, lora_protocol_version:u8, uptime_ms:u32, firmware_len:u8, hardware_len:u8, name_len:u8, firmware ASCII, hardware ASCII, name ASCII]`. Longitud exacta `11 + firmware_len + hardware_len + name_len`, actualmente máximo 74 bytes. Firmware `game-nodes-ble-1`, hardware `ESP32-CP2102/ST7565R/SX1278-433`; nombre hasta 16. Sin NUL/padding para las tres cadenas; long read estándar ATT. BLE version está en byte 0. El perfil de hardware es identificador del montaje objetivo y no una certificación física del LCD.

## Enums v1

| Enum | Valores |
| --- | --- |
| Team | 0 None, 1 Blue, 2 Red |
| NodeRole | 1 Point, 2 Organizer, 3 Observer |
| ControlState | 0 NEUTRAL_IDLE, 1 BLUE_CAPTURING, 2 RED_CAPTURING, 3 BLUE_OWNED, 4 RED_OWNED, 5 BLUE_NEUTRALIZING, 6 RED_NEUTRALIZING, 7 SIGNALING_CAPTURE_COMPLETE, 8 ERROR_OR_DEGRADED_MODE |
| GameModeType | 0 Unknown, 1 ESCALATION, 2 CONQUEST_SUPERIORITY, 3 KING_OF_THE_HILL, 4 RUSH_OR_SECTOR |
| ObjectiveAvailability | 0 Active, 1 WarningDisable, 2 Disabled |
| MatchStateQuality | 0 Unknown, 1 Complete, 2 Partial, 3 Degraded |
| GlobalSuperiorityState | 0 None, 1 Blue, 2 Red, 3 Contested, 4 Degraded |
| NodeConnectivityState | 0 Unknown, 1 Fresh, 2 Stale, 3 Offline |
| AccessMode | 0 Monitor, 1 Config, 2 Maintenance |
| SelfTestState | 0 NotRun, 1 Running, 2 Completed |

Los enums del dominio proceden de `include/core/types.h`; cambios numéricos incompatibles deben actualizar el contrato BLE. Calidad Unknown durante arranque no supone ausencia de servicio. La app no debe inferir autoridad global a partir de un snapshot local derivado.
