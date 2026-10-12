# Configuracion local por Bluetooth

El ESP32 clasico ofrece un servidor Bluetooth SPP con nombre `IOP-Dominion-<id>`.
`android/DominionControl` es la app Kotlin para Android 8+ que se conecta mediante
RFCOMM al servicio UUID `00001101-0000-1000-8000-00805f9b34fb`.
Es un servicio local de mantenimiento del nodo de campo. No convierte la rama en
HMI del organizador, no cambia GPIO ni usa el SPI compartido para Bluetooth.

## Arquitectura

- `hal/bluetooth_manager`: radio Bluetooth, callbacks solo de transporte, buffers
  RX/TX fijos, ring RX de 8192 bytes y lectura limitada a 256 bytes por loop.
- `core/line_framer`: fragmentacion, CR/LF y descarte completo de frames invalidos.
- `core/bluetooth_protocol`: codec JSON v1, validacion atomica y respuestas.
- `core/runtime_settings`: configuracion editable y traduccion a `MatchConfig`.
- `core/bluetooth_access`: autenticacion y politica de cambios.
- `hal/settings_storage`: namespace NVS `iop-settings`, clave `config`, documento
  versionado guardado mediante Preferences. No guarda progreso.
- `app`: aplica comandos en el loop principal, coordina sesiones y anuncia cambios
  con el transporte LoRa existente; callbacks no tocan juego, LCD ni LoRa.

ArduinoJson 6.21.5 usa documentos estaticos y buffers fijos. La unica conversion
`String` del transporte es la que exige `BluetoothSerial.begin` en Arduino 2.0.17;
no se introduce `String` en configuracion ni logica de juego. No se usa `flush`
bloqueante ni espera de conexion en el loop de juego; TX sale en bloques de 128
bytes a la cola de BluetoothSerial. El SDK gestiona sus propias colas y memoria.

## Contrato v1

Una linea JSON UTF-8 terminada en LF por comando/respuesta, maximo 4096 bytes sin LF.
CR se ignora. Una linea vacia no es comando. Una linea demasiado larga, con NUL o
incompleta durante 5 segundos se descarta hasta el siguiente LF. Las conexiones
nuevas descartan el estado de framing y requieren autenticar nuevamente.

Todos los comandos incluyen `v:1`, `id` entero positivo y `op`. La respuesta
incluye el mismo ID, `op`, `ok` y, ante fallo, `error`. Un error de framing tiene
ID 0 porque no se puede identificar un comando completo. No hay comandos GPIO,
actualizacion OTA ni ejecucion de codigo por Bluetooth.

| Operacion | Campos adicionales | Efecto |
| --- | --- | --- |
| `auth` | `pin` cadena numerica | autentica esta conexion |
| `get` | ninguno | consulta configuracion y estado sin alterarlos |
| `set` | `base_revision`, `config` completo | valida, guarda NVS y reinicia sesion |
| `pause` | ninguno | pausa/cancela formulario de guionizada, conserva tiempo |
| `reset` | ninguno | reinicia progreso/captura con la misma configuracion |

Ejemplos:

```json
{"v":1,"id":1,"op":"auth","pin":"246810"}
{"v":1,"id":2,"op":"get"}
{"v":1,"id":3,"op":"pause"}
```

El codigo inicial de administracion es 246810; se cambia con `config.admin_pin`
en un guardado autorizado. SSP gestiona el emparejamiento Android por separado.
Tras cinco codigos incorrectos se bloquean intentos durante 30 segundos; desconectar
no elimina ese contador. El codigo no se devuelve en `get` ni se registra por Serial.
Las credenciales de mision se entregan solo a conexiones autenticadas para editarlas.

## Configuracion completa

`config` contiene todos los siguientes campos; solo `admin_pin` es opcional:

```json
{
  "mode": 5,
  "active_nodes": 3,
  "small_map": 3,
  "capture_ms": 8000,
  "neutralize_ms": 8000,
  "token_ms": 9000,
  "tokens": 100,
  "superiority_ms": 30000,
  "warning_ms": 5000,
  "tickets": 100,
  "drain_step": 1,
  "drain_ms": 5000,
  "mission": {
    "duration_ms": 900000,
    "demo": true,
    "points": [
      {"coordinates": "101", "password": "1111"},
      {"coordinates": "202", "password": "2222"},
      {"coordinates": "303", "password": "3333"}
    ]
  }
}
```

Modos: 1 ESC, 2 CONQ, 3 KOTH experimental, 4 RUSH experimental, 5 DATA principal.
Tiempos positivos: 100..86400000 ms; warning: 0..superiority_ms. Tokens y tickets:
1..65535; drenado: 1..255; nodos/umbral: 1..8. Puntos: 1..8, coordenadas numericas
unicas de 1..20 cifras y claves de 1..12, conservando ceros. Codigo admin: 6..16 cifras.
No se aceptan cadenas en lugar de numeros ni conversiones con overflow.

En `set`, `base_revision` debe coincidir con la revision obtenida por `get`.
La revision aumenta una vez y se guarda junto con la configuracion; sobrevive
al reset. La respuesta de `get`/`set` no incluye `admin_pin`. Incluye `revision`,
`node_id`, `persisted`, `config`, `experimental_modes:[3,4]` y `status`:

```json
{
  "radio_ready": true,
  "locked": false,
  "capture_state": "NTRL",
  "completed": 0,
  "active_point": 0,
  "points": [
    {"state": 1, "remaining_ms": 895000},
    {"state": 0, "remaining_ms": 900000},
    {"state": 0, "remaining_ms": 900000}
  ]
}
```

Estados de punto: 0 pendiente, 1 descargando, 2 pausado, 3 completo.
`active_point` es indice desde cero o -1 si ninguno esta descargando.

## Aplicacion y persistencia

Cambios/reset se rechazan si hay organizador presente, configuracion bloqueada,
selector local abierto, controles mantenidos, captura/neutralizacion en curso,
senal de captura completada o descarga activa. La app ofrece pausa y confirma la
perdida de progreso antes de guardar/reset. Un cambio invalido o fallo de NVS no
modifica la configuracion activa. La lectura/conexion nunca reinicia ni pausa.

Se escribe NVS solo en `set` confirmado; consultas y refrescos no desgastan flash.
Al arrancar se validan esquema y valores almacenados. Si no existen o son invalidos
se usan defaults de `node_config.h`. El perfil `node1_mission` arranca en DATA por
defecto; una seleccion guardada prevalece para respetar la configuracion del usuario.
El selector fisico cambia modo/cantidad en RAM y marca `persisted=false`; guardar
desde el movil consolida esos cambios. Un apagado antes de guardar recupera NVS.

No se guardan owner, tokens consumidos, tickets actuales ni progreso de descarga.
`StatePacket` LoRa sigue en version 1 y 27 bytes: se anuncia modo, numero de nodos
y revision, pero no tiempos, claves ni parametros nuevos. Configurar cada nodo
individualmente; no hay propagacion obligatoria ni consenso automatico.

## Diagnostico y prueba fisica

Serial a 115200 muestra `[BT] IOP-Dominion-1 READY CONFIG=DEFAULT` o `CONFIG=NVS`,
y resultado de operaciones sin imprimir codigos ni claves. Si Bluetooth no arranca,
el teclado y el juego siguen disponibles. `node1_selftest` no inicia el servidor.
En el primer arranque, Preferences puede registrar `nvs_open failed: NOT_FOUND`
porque aun no existe el namespace; se usan defaults y el primer guardado lo crea.

Validacion del 2026-10-11: 51/51 tests nativos y cinco perfiles ESP32 compilaron.
`node1_mission` se cargo en COM9; el reset confirmo `IOP-Dominion-1 READY
CONFIG=DEFAULT`, tres puntos DEMO de 900000 ms y ambos botones sueltos. Logs
en `.pio/bluetooth-native-validation.log`, `.pio/bluetooth-build-final.log`,
`.pio/bluetooth-upload-validation.log` y `.pio/bluetooth-boot-validation.log`.

1. Emparejar Android y ESP32, conectar/auth/get y verificar identidad y modo.
2. Descargar P1 por teclado, consultar tiempo y desconectar: debe seguir avanzando.
3. Pausar, editar coordenadas/duracion, guardar y comprobar reset de progreso.
4. Reiniciar ESP32, reconectar y comprobar ajustes/revision conservados y progreso
   limpio. Los datos reales de evento aun no estan definidos: defaults son DEMO.
5. Probar codigo incorrecto, parametros invalidos y conflicto de revision: sin cambio.
6. Seleccionar ESC/CONQ, verificar tiempos de captura modificados con botones/teclado.
7. Validar Bluetooth, LCD y LoRa a la vez, rail 3.3 V y consumo en el montaje real.

Estas pruebas de telefono, enlace SPP y NVS fisica quedan pendientes hasta ejecutarlas
en bancada. Los tests nativos y APK solo validan sus respectivas capas de software.
