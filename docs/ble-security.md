# Autorización y seguridad BLE

La política central `canExecuteBleCommand` separa monitorización de acciones sensibles. La autorización se revisa en runtime; el éxito ATT no autoriza el dominio.

| Situación | READ/NOTIFY | SET_CONFIG | RUN_SELF_TEST / CLEAR_ERRORS |
| --- | --- | --- | --- |
| Runtime normal, incluido punto neutral | Sí | forbidden_state | forbidden_state |
| Selector abierto físicamente, Config | Sí | Permitido con flags, revisión y sin lock/organizador | Permitido |
| Self-test de boot, Maintenance | Sí | forbidden_state (runtime no inicializado) | RUN rejected si ya activo; CLEAR permitido |
| Self-test iniciado desde selector físico | Sí | forbidden_state hasta salir del test | RUN rejected si activo; CLEAR permitido |
| Config locked u organizador presente | Sí | forbidden_state | forbidden_state |
| Security enabled, sin autenticación | Sí | rejected o error ATT previo | rejected o error ATT previo |

Una partida activa es el runtime normal desde su inicio, hasta entrar físicamente en servicio. No se deduce del owner neutral. La sesión Config se abre con ambos botones durante 1500 ms en NEUTRAL_IDLE mediante el selector existente; también puede abrirse por `IOP_LOCAL_MODE_SELECTOR_AUTOSTART=1`, que es una decisión de firmware de servicio. BLE no puede abrir el selector ni sustituir un desbloqueo físico. El cierre del selector reactiva el bloqueo, incluso al cancelar. Esto es autorización local de campo, no un protocolo global start/stop.

RUN_SELF_TEST inicia el autotest interactivo sin disparar pulsos automáticamente. Serial `0` sale y vuelve al selector si el test nació allí, conservando configuración y runtime. El self-test de boot entra al runtime normal al salir. ENTER/EXIT_MAINTENANCE y RESTART_SUBSYSTEM quedan reservados y devuelven unsupported.

## Flags centrales

En `include/config/ble_config.h` (se sobreescriben mediante build flags):

| Macro | Default | Efecto |
| --- | --- | --- |
| IOP_ENABLE_BLE | 1 | Inicializar servidor ESP32; native_test lo fuerza a 0 |
| IOP_ENABLE_BLE_CONFIG_WRITES | 1 | Admitir SET_CONFIG sólo con sesión física autorizada |
| IOP_ENABLE_BLE_DIAGNOSTICS | 1 | Servicio Diagnostics y ejecución de self-test |
| IOP_ENABLE_BLE_SECURITY | 0 | Bonding, MITM, LE secure connections, passkey |
| IOP_ENABLE_BLE_VERBOSE_LOGGING | 0 | Log de opcode/id/resultado en runtime, sin secretos |

Con seguridad 0 se permite monitorización abierta y escrituras únicamente en el estado físico permitido. Durante la sesión de servicio, cualquier central conectado puede intentar configurar; el estado de servicio no identifica al operador. Es una política inicial configurada, no autenticación criptográfica. Para despliegues donde esa ventana no sea aceptable, activar security y provisionar credenciales únicas por dispositivo.

## Pairing opcional

`IOP_ENABLE_BLE_SECURITY=1` exige `IOP_BLE_PASSKEY` provisionado (0..999999). Si falta o es inválido la compilación falla; no hay passkey universal embebido. NimBLE configura bonding/MITM/secure connections y ATT WRITE_ENC/WRITE_AUTHEN. Capacidad display-only permite entrada del passkey en el móvil; el operador debe conocer el código provisionado por un canal de servicio externo. La LCD no muestra ni gestiona claves. La aplicación conserva además la comprobación de conexión cifrada/autenticada al aceptar y procesar eventos.

GATT READ/NOTIFY siguen abiertos para monitorización. Command también queda protegido en el nivel ATT, incluidos GET_* por ese endpoint; una app sin pairing usa lecturas directas. Pairing/bonding requieren pruebas reales Android/iOS. El almacenamiento de bonds es gestionado por el stack; provisión, revocación, borrado autorizado de bonds y UX definitiva de claves siguen pendientes. No hay comando BLE para revelar claves, borrar bonds, reiniciar equipo o activar GPIO.

La configuración administrativa no se persiste en NVS en v1; los bonds opcionales sí pueden persistir. El nombre administrativo no reemplaza node_id. No usar MAC/identificador del sistema móvil como identidad IOP.
