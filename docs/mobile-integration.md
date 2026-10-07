# Contrato de integración móvil (Flutter)

IOP BLE v1 administra un nodo local. Identidad `node_id`/rol, no MAC ni ID del periférico del teléfono. El cliente debe validar versión antes de interpretar datos o permitir escrituras.

## Servicios y características

Añadir a cada prefijo `-7b3a-4b6e-9f20-494f50444f4d`:

| Servicio UUID prefix | Característica UUID prefix | Properties | Payload |
| --- | --- | --- | --- |
| d0101000 | d0101001 Identity | READ | 11-byte header + firmware/hardware/name |
| d0102000 | d0102001 Status | READ, NOTIFY | 20 bytes |
| d0102000 | d0102002 Remotes | READ, NOTIFY | version/count + pares node_id/health |
| d0103000 | d0103001 Config | READ, WRITE | READ 35 bytes; WRITE SET_CONFIG 39 |
| d0104000 | d0104001 Diagnostics | READ, NOTIFY | 20 bytes, servicio opcional |
| d0105000 | d0105001 Command | WRITE | command header 4 bytes + payload opcional |
| d0105000 | d0105002 Response | READ, NOTIFY | 5 bytes (vacío antes de primer comando) |

Los campos, offsets, enums v1 y códigos de error completos están en [ble-protocol.md](ble-protocol.md), parte normativa de este contrato. Todo multibyte es Little-endian (`ByteData.getUint16/getUint32(..., Endian.little)` en Dart). Config es `[version,id,role,mode,count,revision:u16,hold:u32,capture:u32,neutralize:u32,name:16]`. Command es `[1,opcode,id:u16,payload]`; Response `[1,opcode,id:u16,result]`. Status offsets 3/4/5/6 son state/owner/availability/mode; 12 acceso, 13 self-test, 14 errors:u16, 16 revision:u16. Diagnostics uptime offset4; checks:u16 offset11.

Enums: Team 0 none/1 blue/2 red; Mode 0 unknown/1 escalation/2 conquest/3 hill/4 rush; Health 0 unknown/1 fresh/2 stale/3 offline; Access 0 monitor/1 config/2 maintenance; Self-test 0 not run/1 running/2 completed. Enums adicionales state, availability, quality y superiority están en la tabla normativa enlazada. No traducir un valor desconocido a un enum válido por defecto.

Resultados: 0 success, 1 rejected, 2 invalid_argument, 3 forbidden_state, 4 unsupported, 5 internal_error. Opcodes soportados: 1 GET_STATUS, 2 GET_CONFIG, 3 SET_CONFIG, 4 GET_DIAGNOSTICS, 5 RUN_SELF_TEST, 6 REQUEST_SNAPSHOT, 9 CLEAR_ERRORS. 7/8 enter/exit maintenance y 10 restart están reservados/unsupported.

## Conexión y monitorización

1. Solicitar permisos Bluetooth de la plataforma y escanear UUID principal completo `d0101000-7b3a-4b6e-9f20-494f50444f4d`. Nombre IOP-NODE-xx puede estar sólo en scan response; no filtrar únicamente por nombre.
2. Conectar una central, descubrir servicios reales y comprobar flags/capacidades por presencia/properties. Leer Identity y validar versión BLE y node_id. Identity puede superar un paquete ATT; usar read completo proporcionado por el plugin, verificar long read en ambos sistemas.
3. Negociar MTU 64 donde la plataforma lo permita. Para configurar confirmar capacidad de al menos 39 bytes por escritura con respuesta (MTU >=42). Si no se obtiene, permitir monitorización y explicar que configuración requiere mayor capacidad; no dividir frames en escrituras independientes.
4. Suscribirse CCCD a Response primero y luego Status/Remotes/Diagnostics presentes. Leer los snapshots iniciales. Notifications de dominio caben en MTU 23.
5. Mantener en UI estado por node_id, owner, disponibilidad, modo, calidad global, LoRa, remotos, errores y self-test. Estado global es derivado localmente, no autoridad de organizador. KOTH/RUSH siguen parciales.
6. Usar notifications para cambios. No exigir mensajes periódicos si nada cambia; Diagnostics no notifica por uptime aislado. Una lectura ocasional o REQUEST_SNAPSHOT permite reconciliar. Reconectar y repetir discovery/subscriptions/lecturas tras pérdida de enlace.

## Solicitudes

Un comando pendiente por conexión, IDs correlacionados y timeout propio (p. ej. 3 s inicialmente, ajustar con bancada). WRITE con respuesta ATT no implica success. Esperar Response con opcode/id coincidentes; descartar responses antiguas. Leer característica de dominio después de success. Si se pierde notification, READ Response recupera el último resultado de la sesión; reconciliar Config por revisión. Una conexión nueva no debe confiar en un Response anterior almacenado antes de su conexión.

No reintentar ciegamente SET_CONFIG o RUN_SELF_TEST después de timeout/desconexión. Leer revision/config/phase antes de decidir. El servidor descarta comandos pendientes de sesiones desconectadas, pero una operación ya ejecutada puede haber tenido éxito aunque se pierda el ACK. Cola llena devuelve rejected para el último rechazo observado y marca error; flooding puede perder respuestas anteriores. No saturar la cola para implementar polling.

## Configuración y mantenimiento

1. En Monitor ofrecer consulta; un punto neutral sigue siendo runtime de partida. SET_CONFIG está bloqueado.
2. Pedir al operador abrir **físicamente** el selector con ambos botones 1500 ms en neutral. Status access=Config; no hay desbloqueo remoto. Bloqueo/organizador impiden edición aunque el estado parezca de servicio.
3. Leer Config y editar únicamente modo, count, hold, captura, neutralización y nombre ASCII. Mantener identidad, rol y revisión leída. Tiempos 100..3600000 ms, count 1..8 actual, nombre 1..16 caracteres imprimibles con padding cero.
4. Serializar SET_CONFIG completo a Config o Command. Esperar success, releer Config; revisión se incrementa. rejected por revisión obsoleta exige releer y revisión por el operador antes de otra escritura. forbidden_state exige recuperar sesión física. unsupported requiere deshabilitar esa función en UI.
5. Confirmar/cancelar selector físicamente para volver a Monitor. Escrituras aceptadas son locales, volátiles e inmediatas; cancelar el selector no las deshace. Persistencia de NVS y distribución completa por LoRa no están implementadas.
6. En selector RUN_SELF_TEST inicia Maintenance interactivo; la app observa Running/checks. No activa cargas eléctricas por BLE. El operador usa Serial y hardware según bring-up. Serial `0` termina y vuelve al selector; cierre físico del selector retorna a partida. Config durante self-test se rechaza. Completed significa salida, no prueba eléctrica completada.
7. CLEAR_ERRORS limpia únicamente queue overflow, bajo autorización de servicio. Errores de salud siguen visibles si la causa persiste.

Si security está habilitada, realizar pairing con passkey provisionado conocido por operador antes de cualquier WRITE; bonding/cifrado no reemplazan el estado físico permitido. READ/NOTIFY están abiertos. No poner passkeys comunes en la aplicación. Ver [ble-security.md](ble-security.md).

## Telemetría futura y validación

RSSI/SNR, RX/TX counters, batería y tensión no tienen dato válido en v1. Los bytes reservados cero no son lecturas de cero voltios. Cambios requieren negociar versión/contrato, nunca inferir nuevos campos por tamaño de struct.

Antes de desarrollar UX definitiva verificar [ble-bringup.md](ble-bringup.md) con Android, iOS y ESP32 real: discovery, long read, MTU, notifications, reconexión, seguridad y convivencia LoRa/LCD. No se añade todavía app Flutter ni dependencia de un plugin móvil específico.
