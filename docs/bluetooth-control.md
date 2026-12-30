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
ID 0 porque no se puede identificar un comando completo. El mantenimiento de
firmware usa los comandos autenticados descritos abajo.

| Operacion | Campos adicionales | Efecto |
| --- | --- | --- |
| `auth` | `pin` cadena numerica | autentica esta conexion |
| `get` | ninguno | consulta configuracion y estado sin alterarlos |
| `status` | ninguno | telemetria ligera de ambos bandos, sin credenciales |
| `select_army` | `army`: `USA` o `ESP` | prepara formulario de coordenadas; no inicia descarga |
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

`config` contiene los siguientes campos. `admin_pin` es opcional;
`mission.army_names` tambien es opcional para leer configuraciones anteriores,
que recuperan los nombres USOCOM/MOE por defecto.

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
    "army_names": ["USOCOM", "MOE"],
    "points": [
      {"coordinates": "101", "password": "1111"},
      {"coordinates": "202", "password": "2222"},
      {"coordinates": "303", "password": "3333"}
    ]
  }
}
```

Modos: 1 ESC, 2 CONQ, 3 KOTH, 4 RUSH, 5 DATA y
6 Conquista encadenada (IDs 1 y 2, `active_nodes:2`). `conquest_start` requiere
autenticacion y el modo 6 activo. Campos: `match_id` entero positivo,
`match_key` con 64 cifras hex minusculas e `interval_ms` en 100..86400000.
Repetir exactamente la configuracion conserva la partida. Enviar otro ID abre
una nueva. En este modo, `reset` devuelve `CONQUEST_USE_NEW_MATCH`.
Las respuestas de estado muestran el ID e intervalo guardados, ambos contadores,
relevo requerido y ganador. Los codigos quedan en la LCD y la clave queda
fuera de las respuestas. [Configuracion y prueba](conquista-encadenada.md).
Tiempos positivos: 100..86400000 ms; warning: 0..superiority_ms. Tokens y tickets:
1..65535; drenado: 1..255; nodos/umbral: 1..8. Puntos: 1..8, coordenadas numericas
unicas de 1..20 cifras y claves de 1..12, conservando ceros. Codigo admin: 6..16 cifras.
No se aceptan cadenas en lugar de numeros ni conversiones con overflow.

En `set`, `base_revision` debe coincidir con la revision obtenida por `get`.
La revision aumenta una vez y se guarda junto con la configuracion; sobrevive
al reset. La respuesta de `get`/`set` no incluye `admin_pin`. Incluye `revision`,
`node_id`, `persisted`, `config`, `experimental_modes:[]` y `status`.
Desde firmware 1.5, `config` incluye `hill_hold_ms` y `rush_duration_ms`.
Los modos territoriales añaden `winner` y `capture_enabled`. Rey de la colina
publica `blue_hold_ms` y `red_hold_ms`. Rush publica `rush_remaining_ms`
y `rush_sectors_taken`. Ambos indican `mode_running`.

Ejemplo de estado DATA:

```json
{
  "radio_ready": true,
  "locked": false,
  "capture_state": "NTRL",
  "army": "USA",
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
`army` identifica `USA` (azul) o `ESP` (rojo), seleccionado desde el teclado.
`completed`, `active_point` y `points` corresponden a ese ejercito; al cambiar
el bando se consulta su progreso separado en RAM. El comando `pause` conserva
el avance. La app puede preparar el ejercito mediante `select_army`; las credenciales se
introducen en el teclado del maletin y la app no inicia descargas.
El campo de estado `army` es aditivo en v1; NVS y configuracion conservan su esquema.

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

## Telemetria y nombres operativos (`scripted-live-2`)

Las respuestas autenticadas de estado incluyen `firmware:"scripted-live-2"`,
`mission_ui:2` y `status.mode` real (independiente del modo que se esta editando).
`status` se consulta cada 500 ms en primer plano, sin reenviar credenciales ni NVS.
Incluye `sample_ms` (uptime del muestreo), `display_ready`, `radio_ready`,
`input_stage` (0 resumen, 1 ejercito, 2 coordenadas, 3 clave), `army`, `army_name`,
`duration_ms`, `active_point` y `completed`. La lectura actualiza el reloj de la
mision antes de muestrear. No bloquea LCD/LoRa ni escribe flash.

En esta operacion `status.armies` contiene dos grupos, cada uno con `army`, `name`
y `points`: estado, `remaining_ms` y `percent` por posicion. `get`/`set` mantienen
`status.points` del bando seleccionado por compatibilidad y para limitar el frame.
Ambos formatos caben en 4096 bytes con ocho posiciones y longitudes maximas.
Los comandos de estado necesitan autenticacion igual que `get`.

`select_army` exige DATA, sin descarga activa, controles sueltos, selector cerrado
y sin bloqueo de organizador. No escribe NVS, no cambia la revision y no borra
progreso. Deja LCD en coordenadas del bando elegido. Se rechaza con BUSY si hay
una descarga; usar pausa antes. No existe un comando remoto para iniciar descarga.

`mission.army_names` es un array [nombre USA/azul, nombre ESP/rojo]. Cada nombre
usa 1..16 caracteres ASCII: primer caracter alfanumerico y despues letras,
cifras, espacio, punto, guion, guion bajo o barra. Se guarda en NVS con `set`.
Cambiar nombres no cambia colores, credenciales, topologia ni payload LoRa.

La app marca telemetria sin actualizar tras dos segundos sin muestras validas y
deshabilita seleccion/pausa con datos antiguos. Desconectar conserva la ultima
lectura como historica y detiene el directo. Un firmware sin `mission_ui:2`
muestra aviso de actualizacion y no ofrece seleccion remota como disponible.

## Nombres de posiciones (extension aditiva `mission_ui:3`)

`config.mission.points[i].name` es opcional en clientes/NVS anteriores y usa
P1/P2/etc si falta. Cuando se proporciona debe tener 1..16 caracteres ASCII,
primer caracter alfanumerico, seguido de letras/cifras/espacios/punto/guiones/barra.
Los nombres se validan antes de guardar y no sustituyen coordenadas ni claves.

Las respuestas ligeras (`status`, `select_army`, `pause`, `reset`) incluyen
`status.point_names`: nombres comunes a los dos bandos, en el mismo orden que
sus puntos. `get`/`set` ya incluyen esos nombres en `config.mission.points` y no
los duplican en `status`. La app resuelve cada formato desde la misma respuesta.
No usa el borrador de configuracion para etiquetar progreso recibido.

Los frames mantienen version 1 y limite de 4096 bytes; estan probados con ocho
posiciones, nombres de 16 caracteres, coordenadas de 20 y claves de 12. La app
anterior puede seguir leyendo campos conocidos; la edicion de nombres en la app
nueva se habilita al recibir `mission_ui>=3`. NVS conserva el esquema version 1.
El firmware que incorpora esta extension anuncia `scripted-live-3`.

## Conexion Android con pantalla bloqueada (app 1.1.0)

La app aloja RFCOMM y la autenticacion en `BluetoothSessionService`, servicio
Android `connectedDevice` no exportado y con notificacion. `MainActivity` solo
se vincula mientras esta visible; `onStop` deja de consultar y retira su observador
sin cerrar Bluetooth. Al volver, reutiliza la sesion y vuelve a leer el nodo.

El servicio no almacena PIN en disco ni en Intents, no escribe NVS por su cuenta
y no repite comandos al morir/reiniciar el proceso (`START_NOT_STICKY`). La
notificacion permite abrir la app o desconectar explicitamente. Perder la conexion
o desconectar libera el servicio. No cambia firmware, protocolo ni permisos LoRa.

## Firmware por Bluetooth con Dominion Control 1.2

Cada equipo necesita una primera carga por USB de su mismo perfil con soporte
OTA. En un punto ya provisionado `field_dominion`, basta actualizar la aplicacion
ESP32 conservando NVS y la tabla de particiones. Para las siguientes cargas,
guardar el archivo firmado `.iopota` en el telefono. Emparejar el nodo, conectar
con el PIN y pulsar **Actualizar firmware del maletín**. Elegir el archivo,
confirmar y mantener la alimentacion hasta que el nodo reinicie. Reconectar y
comprobar la identidad y la version. El reinicio descarta el progreso en RAM.
El perfil USB de pruebas y los perfiles que arrancan en autotest no ofrecen OTA.

Para preparar la siguiente version, compilar el perfil que anuncia el equipo y
firmar su imagen de aplicacion. Ejemplo para los puntos de campo:

```powershell
pio run -e field_dominion
python tools/ota_package.py .pio/build/field_dominion/firmware.bin field_dominion.iopota
```

El empaquetador usa Python con `cryptography`, lee el perfil incrustado al
compilar y acepta `--key ruta.pem`. La clave privada local de esta instalacion
esta en `.ota-keys/release.pem`, excluida de Git. Conservar una copia privada
para poder firmar futuras versiones. El firmware verifica con la clave publica
de `include/config/ota_public_key.h`. Para recuperar un equipo sin la clave
privada se puede instalar por USB una version con una nueva clave publica.

`get.ota_profile` anuncia la capacidad y el perfil exacto. El paquete contiene
una linea JSON ASCII (maximo 512 caracteres), LF y exactamente `size` bytes de
imagen. La cabecera lleva `profile`, `size`, `sha256` hexadecimal en minusculas
y `sig` (ECDSA P-256 DER en base64). Se firma con SHA-256 el texto ASCII
`IOP-OTA-1\n<profile>\n<size decimal>\n<sha256>\n`, con LF real.

1. `ota_begin` recibe la cabecera y comprueba acceso, disponibilidad, perfil,
   espacio y firma antes de abrir la particion inactiva.
2. `ota_write` recibe `offset` absoluto en bytes y `data` base64, con un maximo
   de 1536 bytes de imagen por bloque. El movil espera el acuse de cada bloque.
3. `ota_finish` compara longitud y SHA-256 y valida la imagen ESP32 antes de
   cambiar la particion de arranque. Un acuse positivo anuncia el reinicio.
4. `ota_abort`, desconexion o 30 segundos sin bloques descartan una transferencia
   incompleta. Reintentar desde el principio. Si el enlace se pierde durante el
   ultimo acuse, reconectar para consultar la version antes de repetir.

El receptor usa las reglas de bloqueo de edicion en cada operacion de escritura.
Una transferencia interrumpida antes de activar la imagen conserva el arranque
anterior. La recuperacion de una imagen firmada que arranca con fallos funcionales
puede requerir USB. La app conserva el envio en el servicio de conexion mientras
la pantalla esta cerrada.

### Prueba de bancada del 2026-12-26

En el nodo 2 con perfil `field_dominion` se comprobo la tabla de particiones,
se guardo una copia de flash y se hizo la primera carga USB de la aplicacion en
`0x10000`. El arranque anuncio `dominion-ota-1` e `IOP-Dominion-2 READY`.
Un cliente SPP de bancada verifico el rechazo de una firma alterada, corto una
transferencia tras el primer bloque y volvio a conectar. El siguiente envio de
1 238 432 bytes recibio confirmacion de `ota_finish`. Tras el reinicio se
comprobaron por Bluetooth el ID 2, el perfil, la revision 1 y todos los ajustes
devueltos por `get`. Registro local en `.pio/ota-bench-result.log`.
