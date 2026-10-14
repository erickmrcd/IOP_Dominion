# Dominion Control para Android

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
3. Abrir Dominion Control e introducir el codigo de administracion **246810**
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

Escalation y Conquest tienen implementacion operativa. KOTH y Rush son modos
experimentales con reglas parciales, identificados como tales en la app. No se
presentan como misiones completas.

## Estado y desconexion

Se consulta el estado cada dos segundos. En guionizada muestra tiempo y estado
por destino; en territorial, estado de captura. LoRa disponible indica que arranco
su driver, no recepcion comprobada de otro nodo.

La desconexion o pasar la app al fondo cierra el enlace sin pausar ni borrar el
juego. Volver a conectar requiere autenticar otra vez. Editar no escribe en el
nodo hasta guardar. Un fallo de guardado mantiene ajustes anteriores. Ante un
timeout despues de guardar, reconectar y leer antes de repetir: puede haberse
aplicado el cambio aunque se haya perdido la respuesta.

El progreso sigue en RAM, separado de la configuracion persistente. Apagar borra
los tiempos jugados y mantiene modo, parametros, credenciales y codigo guardados.
Cada nodo se configura individualmente; la app no replica ajustes por LoRa.

## Codigo y pruebas

- `MainActivity.kt`: formulario, permisos, seleccion de equipo y confirmaciones.
- `BluetoothClient.kt`: conexion RFCOMM en hilos de trabajo, respuestas por ID y timeout.
- `Protocol.kt`: contrato v1, validacion y frames NDJSON limitados a 4096 bytes.
- `ProtocolTest.kt`: tiempos exactos, ceros iniciales, configuracion, fragmentacion,
  respuestas truncadas y distincion de modos experimentales.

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
