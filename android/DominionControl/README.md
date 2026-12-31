# Dominion Control para Android

Desde la version 1.2.0, **Actualizar firmware del maletín** permite elegir
un archivo firmado `.iopota` desde Descargas y enviarlo al nodo conectado.
La primera carga del receptor se hace por USB. El procedimiento, la preparacion
de paquetes y la recuperacion se describen en la
[guia de mantenimiento Bluetooth](../../docs/bluetooth-control.md#firmware-por-bluetooth-con-dominion-control-12).

App nativa en Kotlin para configurar un nodo de campo por Bluetooth clasico SPP.
El proyecto se abre directamente en Android Studio; no necesita Flutter ni un
servidor. Una vez instalada la app y cargado el firmware, la configuracion se hace
desde el movil sin ordenador, Wi-Fi ni Internet.

## Abrir y cargar en el telefono

1. En Android Studio, elegir **Open** y abrir esta carpeta `android/DominionControl`.
2. Sincronizar Gradle. Usar Gradle JDK 17 o 21 en los ajustes del IDE; el proyecto
   fija AGP 8.9.2, Kotlin 2.1.20 y Gradle 8.11.1. Java 8 no sirve para compilarlo.
3. Instalar Android SDK Platform 35 y Build Tools 35.0.0 si el IDE los solicita.
4. Conectar un telefono Android 8.0 o posterior por USB, activar depuracion USB,
   seleccionarlo como destino y pulsar **Run**.

Tambien se genera un APK de pruebas instalable en
`app/build/outputs/apk/debug/app-debug.apk`. No es un APK firmado para publicar en
Play Store. El wrapper completo esta incluido, con verificacion SHA-256 de Gradle.
`local.properties` y los directorios de compilacion se excluyen del repositorio.

```powershell
.\gradlew.bat :app:assembleDebug :app:testDebugUnitTest :app:lintDebug
```

La compilacion inicial requiere Internet para descargar dependencias. La app en
el telefono no pide permiso de Internet ni localizacion. Android 12+ solicita
Dispositivos cercanos; el permiso de scan se usa para cancelar descubrimientos
antes de conectar, sin realizar una busqueda propia.

## Primera conexion

1. Cargar el perfil de firmware `node1_mission`. Sigue siendo el predeterminado.
2. En ajustes Bluetooth del telefono, emparejar **IOP-Dominion-1**. El sufijo es
   el ID fisico del nodo (`-2`, `-3` para los otros perfiles).
3. Abrir Dominion Control e introducir el codigo de administracion de este nodo
   (valor inicial ya rellenado; si lo cambiaste, escribir el nuevo antes de conectar).
4. Pulsar **Conectar a un equipo emparejado**, permitir Dispositivos cercanos y
   seleccionar el nodo. La app autentica y lee sus ajustes automaticamente.
   Es el codigo del servicio de configuracion; el dialogo de emparejamiento de
   Android se gestiona aparte mediante SSP.

El codigo inicial se define en `include/config/bluetooth_config.h`. Puede cambiarse
desde la app, escribiendo entre 6 y 16 cifras en **Nuevo codigo de administracion**
y guardando. El nuevo codigo queda en el ESP32 y se pide en conexiones futuras;
la app no lo guarda en el telefono ni el firmware lo devuelve en consultas.

## Configurar

- **Guionizada** aparece primero y es el modo principal del perfil del maletin.
- Elegir modo y editar sus parametros. Los tiempos del formulario se expresan en
  segundos y aceptan hasta tres decimales; 900 segundos son 15 minutos.
- En guionizada, editar duracion, coordenadas y claves de 1..8 destinos. Las
  coordenadas son cadenas de 1..20 cifras y las claves de 1..12; se conservan ceros
  iniciales. Desmarcar DEMO cuando se definan los datos reales.
- El ejercito se elige en el teclado del maletin antes de cada intento: `1#` USA
  azul o `2#` ESP rojo, seguido de coordenadas y clave. El pulsador rival pausa
  conservando el avance; cada ejercito y posicion tiene progreso separado.
  La pantalla alterna cuenta atras/barra simulada cada cuatro segundos.
- En modos territoriales, editar captura, neutralizacion, tokens, nodos activos,
  umbral/hold/aviso de escalada, tickets y drenado. Los campos comunes se conservan
  al cambiar de modo, aunque algunas reglas solo aplican a ESC o CONQ.
- **Guardar en ESP32 y reiniciar sesion** confirma el cambio, guarda en NVS y
  reinicia el progreso. Primero pausar cualquier descarga y soltar los controles.
- **Leer configuracion** reemplaza los campos con lo que tiene el nodo; si hay
  cambios sin guardar pide confirmacion para descartarlos.
- **Pausar descarga** no borra progreso; reanudar requiere coordenadas/clave desde
  el teclado del maletin. La app de servicio no inicia descargas de los jugadores.
- **Reiniciar sesion** borra progreso/captura conservando ajustes; pide confirmacion
  y exige descarga pausada. No reinicia el microcontrolador ni borra NVS.

Con firmware 1.5 o posterior, Dominion Control permite configurar el objetivo
de tiempo de Rey de la colina y el límite de ataque de Rush. El estado muestra
la puntuación acumulada o los sectores tomados, el tiempo restante y el ganador.
Las partidas de Conquista encadenada se preparan desde la consola Windows o
mediante el [configurador Bluetooth](../../docs/conquista-encadenada.md).

## Estado y desconexion

Con firmware `scripted-live-2`, se consulta telemetria cada medio segundo. En guionizada muestra tiempo y estado
por destino para el ejercito seleccionado (USA/ESP); en territorial, estado de captura. LoRa disponible indica que arranco
su driver, no recepcion comprobada de otro nodo.

Desde la version Android 1.1.0, bloquear el telefono o pasar la app al fondo
conserva Bluetooth mediante un servicio de dispositivo conectado en primer plano.
La pantalla detiene sus consultas mientras esta oculta; al volver lee estado
fresco y conserva la autenticacion y los cambios del formulario que sigue abierto.
Desconectar desde la app o notificacion cierra el enlace sin pausar ni borrar el
juego. Una nueva conexion requiere autenticar otra vez. Editar no escribe en el
nodo hasta guardar. Un fallo de guardado mantiene ajustes anteriores. Ante un
timeout despues de guardar, reconectar y leer antes de repetir: puede haberse
aplicado el cambio aunque se haya perdido la respuesta.

DATA y los modos de radio conservan el progreso en RAM. Conquista encadenada
restaura sus puntos y relevos desde NVS. Cada nodo se configura individualmente.

## Publicar el APK

El workflow [Publicar IOP Dominion](../../.github/workflows/desktop-release.yml)
comprueba Gradle, las pruebas y lint. Al publicar un tag `desktop-vX.Y.Z`,
adjunta el APK firmado a la misma release que el ZIP de Windows. Ve a
**Settings → Secrets and variables → Actions** para configurar los secretos.

- `ANDROID_KEYSTORE_BASE64` contiene el almacén de claves de distribución en Base64.
- `ANDROID_KEYSTORE_PASSWORD` contiene la contraseña del almacén.
- `ANDROID_KEY_ALIAS` identifica la clave de firma.
- `ANDROID_KEY_PASSWORD` contiene la contraseña de esa clave.

El almacén debe mantenerse fuera de Git. Conserva una copia segura y usa la
misma clave en las siguientes versiones para que Android pueda actualizarlas
sobre la instalación existente. Si el APK ya instalado se firmó con otra clave
de pruebas, habrá que desinstalarlo antes de instalar el APK de distribución.
Al actualizar Android, incrementa `versionCode` en `app/build.gradle.kts`.

Sin los secretos de Android, el flujo publica el ZIP de Windows y deja el APK
de pruebas en **Artifacts**. La ejecución manual se limita a generar artefactos
de prueba.

## Codigo y pruebas

- `MainActivity.kt`: formulario, permisos, seleccion de equipo y confirmaciones.
- `BluetoothClient.kt`: conexion RFCOMM en hilos de trabajo, respuestas por ID y timeout.
- `BluetoothSessionService.kt`: propietario del enlace y autenticacion, servicio
  `connectedDevice`, notificacion persistente, abrir app/desconectar y observadores de UI.
- `Protocol.kt`: contrato v1, validacion y frames NDJSON limitados a 4096 bytes.
- `ProtocolTest.kt`: tiempos exactos, ceros iniciales, configuracion, fragmentacion,
  respuestas truncadas y validación de los tiempos de Rey de la colina y Rush.

Contrato y limites del firmware: [docs/bluetooth-control.md](../../docs/bluetooth-control.md).
Validacion local del 2026-10-11: APK debug generado, seis tests JUnit aprobados y
lint sin errores ni avisos. Log de Gradle en `.pio/android-validation.log` del repo.
Validar emparejamiento, cambios, NVS, desconexion y LoRa simultaneo en telefono/ESP32
reales; compilar APK y tests de PC no sustituye esa prueba.

## Referencias oficiales

- [Android: conexion Bluetooth](https://developer.android.com/develop/connectivity/bluetooth/connect-bluetooth-devices)
- [Android: permisos Bluetooth](https://developer.android.com/develop/connectivity/bluetooth/bt-permissions)
- [Compatibilidad de AGP 8.9](https://developer.android.com/build/releases/agp-8-9-0-release-notes)
- [Checksums de Gradle](https://gradle.org/release-checksums/)
- [Espressif: Bluetooth en Arduino ESP32](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/bluetooth.html)

## Seleccion y telemetria en directo

En **Estado en directo**, **Seleccionar USA - azul** / **Seleccionar ESP - rojo**
preparan el ejercito en el ESP32. Despues se introducen coordenadas y clave en el
teclado del maletin. Pausar primero si hay una descarga; la app conserva el avance.
Los controles se muestran antes de la lista de puntos para facilitar la seleccion.

En **Modo y parametros**, editar los nombres operativos de USA y ESP (USOCOM/MOE
por defecto), maximo 16 caracteres ASCII. Guardar los conserva en NVS y reinicia
la sesion. La LCD activa muestra nombre, pais, porcentaje, punto y barra/tiempo.

La telemetria muestra ambos bandos con estado, tiempo y barra por punto, firmware,
uptime, LCD y LoRa. Las muestras llegan cada 500 ms mientras la app esta visible;
dos segundos sin muestras se marcan como datos sin actualizar. No se estima ni
inventa progreso al perder conexion y no se reemplazan campos que estes editando.
La deteccion usa el modo realmente recibido, no el borrador del selector de modo.
Actualizar tambien el firmware: una app nueva no cambia por si sola el ESP32.

## Nombres de lugares

Con firmware `scripted-live-3`, cada bloque de posicion incorpora **Nombre del
lugar**: por ejemplo Oficina, Iglesia o Centro de mando (max. 16 caracteres,
sin acentos). Editarlo, pausar cualquier descarga y guardar en ESP32. Un campo
vacio vuelve a P1/P2/etc. Los nombres quedan en NVS junto con coordenadas/clave.

La telemetria y el encabezado activo muestran el nombre completo para ambos
bandos. La LCD muestra el lugar completo durante la descarga y al pedir clave;
el resumen lo abrevia para dejar sitio al reloj. Las credenciales y el progreso
por posicion/bando no se relacionan con el nombre visible. No es una busqueda
por texto: el teclado del maletin sigue esperando coordenadas numericas.

## Cajon de aplicaciones y pantalla bloqueada (Android 1.1.0)

Dominion Control se instala como app normal con nombre e icono propios en el
cajon de aplicaciones. No depende del ordenador para abrirse. La actualizacion
conserva el mismo paquete `es.iop.dominion.control`; no genera un segundo icono.

Al conectar desde la app se inicia un servicio en primer plano de tipo
`connectedDevice`, con notificacion silenciosa. Permitir notificaciones facilita
ver el estado, abrir la app y desconectar desde la barra. Negarlas no cancela la
conexion; Android sigue mostrando la actividad de primer plano en sus controles.
El servicio se inicia solo por una conexion pedida desde la app visible.

Bloquear, cambiar de app o recrear la pantalla no cierra el socket ni autentica de
nuevo. La clave de administracion se usa solo en RAM para autenticar y no va en
notificaciones, Intents ni preferencias. Las consultas de telemetria se suspenden
con la pantalla de la app oculta y se reanudan al volver con una lectura real.
No se solicita permiso de Internet, arranque automatico ni bloqueo de CPU.

Desconectar explicitamente o perder el enlace detiene el servicio/notificacion.
Un cierre forzado de Android, apagar Bluetooth/telefono o perder radio puede cerrar
la sesion; no se repiten comandos ni guardados automaticamente tras esos eventos.

Prueba fisica: conectar, verificar notificacion, bloquear al menos 30 segundos,
desbloquear y abrir desde el cajon/notificacion. Debe volver al directo sin volver
a conectar ni introducir codigo. Comprobar tambien Desconectar desde notificacion.
El diagnostico `dumpsys activity service .../.BluetoothSessionService` muestra
estado, autenticacion y numero de observadores sin revelar codigo ni credenciales.

Referencias: servicio de [dispositivo conectado](https://developer.android.com/develop/background-work/services/fgs/service-types#connected-device)
y [conexiones Bluetooth en segundo plano](https://developer.android.com/develop/connectivity/bluetooth/ble/background).

Validacion del 2026-10-15 para Android 1.1.0: APK compilado e instalado,
11/11 pruebas JUnit y lint sin incidencias. Android resuelve el icono LAUNCHER
con el mismo paquete instalado, visible y habilitado. En telefono real se verifica
servicio `connectedDevice` (`types=0x10`), `isForeground=true`, notificacion
persistente y sesion autenticada. Registro en `.pio/background-bluetooth-android.log`
y `.pio/background-session-before.log` / `.pio/background-session-watch.log`.

La prueba completa de 30 segundos bloqueado queda pendiente: durante la prueba
el PC dejo de detectar por USB tanto telefono como ESP32 y el enlace se perdio.
No se asume que el ESP32 siguiera alimentado ni se da por validada la continuidad
con pantalla bloqueada hasta comprobarla con alimentacion confirmada del maletin.
No se ha modificado ni recargado el firmware para este cambio de Android.
