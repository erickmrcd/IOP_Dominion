# Segundo maletin: instalacion y prueba

Unidad ID 2 / BRAVO, ESP32 DevKit/CP2102, LCD12864-06D/ST7565R y RA-02/SX1278
a 433 MHz. Comparte codigo y pinout con el primero; la identidad se selecciona
al compilar en los perfiles legacy, o al provisionar `field_dominion` con el
instalador. No editar GPIO ni `node_config.h` para cargar esta unidad.

## Placa de reemplazo: carga autonoma en Windows

Para el ESP32 nuevo, el [instalador multinodo Windows](windows-flasher.md)
prepara ahora Dominio con tickets: **2 puntos e ID 2**. El primer nodo debe
recibir el mismo paquete con **2 puntos e ID 1**. Sustituye NVS, ajustes, PIN
y emparejamientos; conserva el esquema fisico. Incluye arranque completo y
monitor de RX/RSSI/SNR para comprobar ambos sentidos. No requiere acceso remoto
ni herramientas de desarrollo. Comprobar controlador USB, entradas, LCD,
Bluetooth y radio en la placa nueva. `node2_mission` sigue disponible para DATA.

## Perfiles y carga

| Perfil | Uso | Bluetooth |
| --- | --- | --- |
| `node2_selftest` | Diagnostico manual al arrancar | No inicia, tampoco al salir con `0` |
| `node2_mission` | Mision DATA sin configuracion NVS | `IOP-Dominion-2` |
| `node2_mission_usb` | DATA y USA fijo, coordenadas directamente | Desactivado |
| `node2` | Captura ESC sin configuracion NVS | `IOP-Dominion-2` |

Los destinos de campo se llaman P1 Oficina, P2 Bunker y P3 C. Mando.. Conservan
coordenadas/clave `40825557/7971`, `40835556/3782`, `40885555/7219`. NVS valida tiene prioridad
sobre estos nombres de compilacion.

Abrir el repositorio en VS Code con PlatformIO IDE y usar **PlatformIO: Open Core
CLI**. La primera compilacion necesita Internet para dependencias; no hace falta
instalar bibliotecas manualmente. Si `pio` no existe en una consola normal,
usar esa terminal. Conectar solo el segundo maletin facilita identificarlo.
Si no aparece puerto, comprobar cable USB de datos y controlador CP2102 en el
Administrador de dispositivos.

En PowerShell, asignar el puerto real (COM7 es solo ejemplo):

```powershell
pio device list
$nodePort = 'COM7'
pio run -e node2_selftest
pio run -e node2_selftest -t upload --upload-port $nodePort
pio device monitor --port $nodePort --baud 115200 --echo --eol LF
```

Pulsar EN/RESET con el monitor abierto para ver el arranque. Enviar comandos
desde el PC, solo el numero y Enter; el teclado del maletin son entradas de
prueba, no comandos Serial. Cerrar monitor con Ctrl+C antes de otra carga.
Compilar por si solo no instala firmware. El default sigue siendo `node1_mission`:
elegir el entorno 2 en Project Tasks o usar siempre `-e` por terminal.

## Mision con un bando y Bluetooth desactivado

Para la prueba de reinicios usar `node2_mission_usb`. Mantiene display, LoRa,
pinout y detector de brownout; desactiva la inicializacion y el servicio Bluetooth.
No aparecera `IOP-Dominion-2` en el telefono mientras este instalado.

```powershell
pio run -e node2_mission_usb -t upload --upload-port $nodePort
pio device monitor --port $nodePort --baud 115200
```

Arranca en DATA con USA/azul y formulario de coordenadas, sin selector de bando.
Introducir `40825557#7971#` para P1 Oficina, `40835556#3782#` para P2 o `40885555#7219#` para P3.
No anteponer `1#`. Rojo pausa, azul no interrumpe y `*` pausa desde el resumen.
Reintroducir coordenadas/clave conserva el progreso USA pausado. `*` con
coordenadas vacias vuelve al resumen; el siguiente formulario tampoco pide bando.

El arranque muestra `[MISSION] BANDO FIJO USA` y `[BT] DISABLED`. Fuerza DATA
en RAM aunque NVS conserve otro modo, sin guardar ese cambio. Conserva los
destinos, nombres y duracion de NVS; sin ajustes guardados usa los tres destinos de campo de
15 minutos. Para editar con Android volver a cargar `node2_mission` con Bluetooth.
`IOP_MISSION_FIXED_ARMY` se configura por nodo: 0=selector, 1=USA, 2=ESP.

Validacion del 2026-10-16: 66/66 tests nativos aprobados y compilacion SUCCESS
de `node2_mission` y `node2_mission_usb`. Este ultimo se instalo en COM9 con hash
verificado. La captura de 30 segundos registro un solo `[FW] scripted-live-3`,
`BANDO FIJO USA`, `[BT] DISABLED` y cero brownouts. Es el perfil que queda cargado.
El monitor se cerro al terminar; la prueba no confirma LCD, teclado ni una
descarga fisica completa. Logs locales: `.pio/node2-usb-native.log`,
`.pio/node2-usb-build.log`, `.pio/node2-usb-upload.log` y `.pio/node2-usb-boot.log`.

## Comprobar el montaje antes de alimentar

- Comparar [pinout](pinout.md) y [cableado final](wiring-final.md). R2=GPIO33,
  C3=GPIO32, GPIO2 libre. Desconectar el driver de BUZZER_2 de GPIO33.
- C1/C2=GPIO34/35 y botones=GPIO36/39 llevan cada uno pull-up externo de 10 kohm
  a 3.3 V. C3 lleva pull-up interno. Las filas son GPIO13/33/21/22.
- Los contactos NO de los pulsadores unen su GPIO a GND del ESP32 al pulsar;
  la iluminacion es un circuito independiente. No usar los bornes de lampara
  como contacto. Medir unos 3.3 V suelto y 0 V pulsado respecto a GND del ESP32.
- Empezar por USB con bateria/cargas desconectadas. Las cargas requieren MOSFET
  o driver externo y alimentacion adecuada; USB no valida esas cargas.
- Conectar antena al RA-02 antes del runtime, que transmite automaticamente.
  LCD y LoRa comparten SPI con CS distintos. GPIO5 y GPIO15 son sensibles al boot.

El segundo montaje necesita su propia validacion electrica y visual.

## Diagnostico manual

El self-test no ejecuta una secuencia automatica de cargas. Las salidas se
prueban individualmente; `10` no activa GPIO33.

| Comando Serial | Accion | Criterio de prueba |
| --- | --- | --- |
| `1`, `2` | ESP32 y SPI local | Mensajes OK; no demuestra recepcion remota |
| `3` | LCD | Texto legible; luz de fondo sola no basta |
| `4` | BUTTON_1, azul logico | Una pareja BUTTON1 PRESSED/RELEASED por accion |
| `5` | BUTTON_2, rojo logico | Una pareja BUTTON2 PRESSED/RELEASED por accion |
| `6` | Teclado 4x3 | Una pareja KEY=x PRESSED/RELEASED por tecla, sin otras |
| `7`, `8` | Pulso de 150 ms LIGHT1/LIGHT2 | Medir GPIO16/17; probar carga con driver preparado |
| `9` | Pulso de 150 ms BUZZER1 | Medir GPIO25; comprobar sonido con su driver/alimentacion |
| `10` | BUZZER2 | DISABLED, sin pulso |
| `11` | SX1278 | OK confirma respuesta del chip, no enlace entre maletines |
| `12` | Escucha LoRa | Con primero en runtime y antenas: LORA RX NODE=1 |

Probar las doce teclas una a una, soltando entre ellas:
`1 2 3 / 4 5 6 / 7 8 9 / * 0 #`. Confirmar colores fisicos frente a
BUTTON1/BUTTON2. Con controles sueltos no deben aparecer entradas espontaneas.
Los pulsos de salida requieren observar o medir el resultado; el log no lo confirma.

El perfil conserva TX manual deshabilitado; `t` informa de ello. No hace falta
habilitarlo para recibir al primero en runtime. `0` sale al runtime, que puede
transmitir y aplicar salidas del modo guardado. Para continuar con mision, cerrar
monitor y cargar `node2_mission`. Reiniciar self-test vuelve al diagnostico.

## Instalar y probar la mision

```powershell
pio run -e node2_mission
pio run -e node2_mission -t upload --upload-port $nodePort
pio device monitor --port $nodePort --baud 115200
```

Tras reset, comprobar `[FW] scripted-live-3`, botones sueltos (`BLUE=0 RED=0`)
y `[BT] IOP-Dominion-2 READY`. `CONFIG=DEFAULT` usa tres destinos de campo de
900000 ms; `CONFIG=NVS` usa ajustes guardados. Cargar firmware no borra NVS ni
copia configuracion del primero. Si no aparece DATA o no coinciden credenciales,
leer ajustes con Android antes de cambiarlos.

| Punto | Coordenadas | Clave |
| --- | --- | --- |
| P1 Oficina | 40825557 | 7971 |
| P2 Bunker | 40835556 | 3782 |
| P3 C. Mando. | 40885555 | 7219 |

1. Con DATA introducir `1#40825557#7971#` en el teclado. Debe empezar P1/USA,
   mostrar nombre operativo/lugar y alternar barra/tiempo cada cuatro segundos.
   Los demas puntos no avanzan.
2. Pulsar azul: continua. Pulsar rojo: pausa conservando tiempo. Esperar y
   comprobar que el tiempo pausado no cambia. Repetir la secuencia reanuda.
3. Pausar con `*`. Introducir `2#40825557#7971#`: ESP empieza su P1 desde 15 minutos.
   Rojo no interrumpe; azul pausa. Volver a USA conserva su avance.
4. Probar P2 con `1#40835556#9999#`: debe rechazar la clave. Corregir con `3782#`
   para iniciar P2. `#` confirma campos; `*` borra dentro del formulario.
5. Dejar completar una descarga real de 15 minutos y comprobar fin/00:00.
   Se puede acortar desde Android para una prueba rapida, guardando con descarga
   pausada; restaurar 900 segundos antes de validar la duracion del evento.
6. Reiniciar: progreso pendiente para ambos bandos, configuracion conservada.

En DATA la luz del bando que descarga parpadea y queda fija al completar cada
ubicacion. Pausa, formulario y servicio la apagan; la siguiente descarga vuelve
a parpadear. El buzzer permanece apagado.
Las teclas de mision no aparecen por Serial para no exponer claves. Los logs
`[MISSION]` muestran cambios de estado. [Flujo completo](scripted-mission.md).

## Prueba de luz durante descarga

Comportamiento actual: parpadeo de 350 ms encendida / 350 ms apagada durante
descarga y luz fija al completar cada ubicacion. Los datos de campo son
Oficina `40825557#7971#`, Bunker `40835556#3782#` y C. Mando. `40885555#7219#`.
La pausa de una nueva descarga apaga su luz aunque otro destino ya este completo.
Al cerrar un formulario sin iniciar otra puede volver la indicacion fija anterior.

Con el perfil USB y USA fijo, introducir `40825557#7971#`: debe aparecer Oficina y
parpadear la luz azul (350 ms encendida / 350 ms apagada). Pulsar rojo: descarga pausada y luz apagada. Repetir la
secuencia: continua el tiempo y vuelve el parpadeo. `#` para otro formulario tambien
pausa y apaga; al completar cada ubicacion queda fija. Repetir para Bunker (`40835556#3782#`) y
C. Mando. (`40885555#7219#`). En el perfil normal, ESP usa la luz roja y azul pausa.

GPIO16/17 controlan los grupos azul/rojo mediante el driver existente. Cualquier
carga conectada al mismo grupo seguira esa salida; no hay salida independiente
para cada lampara de pulsador. Usar su tension nominal identificada y alimentar
reles/driver segun el montaje, con masa comun donde corresponda. No alimentar
lamparas o bobinas desde GPIO ni asumir que USB alimenta las cargas del maletin.
La polaridad configurada es ActiveHigh; medir la salida y comprobar el driver
real antes de cambiar esa configuracion. No cambia el pinout.

Validacion del 2026-10-16 de nombres y luces: 68/68 tests nativos aprobados,
incluida HAL GPIO simulada con luz azul/roja, pausa rival, reanudacion, formulario,
fin y reset. Compilaron `node2_mission` y `node2_mission_usb`. El perfil USB se
instalo en COM9 con hash verificado; el arranque mostro los tres nombres, USA fijo,
Bluetooth DISABLED y cero brownouts durante 15 segundos.
En la prueba posterior, el usuario confirma que la luz azul se enciende al
descargar Oficina y se apaga al pausar. Serial registro USA P1 DESCARGANDO en
t=60131, boton propio sin interrupcion y pausa por BUTTON_RED en t=77721,
con 882410 ms restantes. La captura termino sin nuevos reinicios y el monitor
quedo cerrado. Esto valida el ciclo fisico de inicio/pausa de la luz azul;
la luz roja, los otros destinos y la finalizacion real de 15 minutos requieren
sus pruebas si se quieren dar por validados fisicamente.
Logs: `.pio/node2-lights-native.log`, `.pio/node2-lights-build.log`,
`.pio/node2-lights-upload.log`, `.pio/node2-lights-boot.log` y
`.pio/node2-lights-field-test.log`.

## Android y los dos maletines

Actualizacion del 2026-10-16 de parpadeo y datos de campo: 70/70 pruebas nativas
aprobadas, incluidos ambos bandos, fases de parpadeo, fijo al completar cada
ubicacion, inicio/pausa del siguiente destino, independencia de indicacion por
bando y rollover del reloj. Compilaron los perfiles normal y USB; se instalo
`node2_mission_usb` en COM9 con hash verificado. El arranque de 15 segundos mostro
los tres nombres actuales, credenciales configuradas (sin NVS previa), USA fijo,
Bluetooth DISABLED y cero brownouts. El monitor quedo cerrado. El parpadeo y la
finalizacion tras 15 minutos reales necesitan su observacion fisica.
Logs: `.pio/node2-blink-native.log`, `.pio/node2-blink-build.log`,
`.pio/node2-blink-upload.log` y `.pio/node2-blink-boot.log`.

Usar [Dominion Control](../android/DominionControl/README.md), emparejar
**IOP-Dominion-2** y conectar con codigo **246810** si sigue siendo el inicial.
Comprobar firmware/telemetria del equipo conectado antes de guardar. Elegir
Guionizada y configurar nombres, coordenadas, claves y duracion para el evento.
Guardar reinicia sesion y persiste en NVS; primero pausar y soltar controles.
No se necesita modificar ni reinstalar la app por usar ID 2.

Los ajustes se guardan por unidad: repetirlos en el segundo aunque el primero
ya este configurado. Sus progresos DATA son independientes y no se sincronizan
por LoRa. Desconectar de un equipo antes de conectar al otro en la app.

Con primero en runtime y segundo en self-test `12`, ambos con antena, esperar
`LORA RX .... NODE=1`. Esto comprueba solo 1 -> 2. `RF+` en DATA indica driver
inicializado, no recepcion remota. Radio bidireccional, estabilidad durante TX
y sincronizacion de configuracion requieren su prueba en bancada.

## Fallos habituales

- Puerto ocupado: cerrar otros monitores y comprobar el puerto USB correcto.
- Connecting no avanza: mantener BOOT al iniciar carga y soltar al empezar
  escritura. Si falla a 921600, cambiar temporalmente `upload_speed = 921600`
  por `upload_speed = 115200` en `[esp32_common]` de `platformio.ini` y repetir
  el mismo comando de upload.
- SELFTEST sin Bluetooth: cargar mision; salir con `0` no habilita Bluetooth.
- Aparece IOP-Dominion-1: revisar el perfil cargado; elegir explicitamente entorno 2.
- Solo luz de fondo: comprobar LCD/CS/reset y perfil del modulo. El perfil actual
  fue legible en una unidad; falta validarlo en este segundo LCD.
- Teclas fantasma/botones activos en reposo: revisar contactos, pull-ups, masa y
  filas/columnas antes de probar juego. No cambiar GPIO para ocultar el problema.
- LoRa FAIL o sin RX: revisar 3.3 V, SPI, NSS/reset/DIO0, antenas y emisor.
  Un receptor antiguo que no acepta modo 5 rechaza DATA.
- CFG MISMATCH: comparar modo/configuracion de ambas unidades; los ajustes
  nuevos de Android no se replican por radio.

Mas diagnostico en [troubleshooting](troubleshooting.md). Anotar puerto, perfil,
LCD, doce teclas, ambos botones, salidas y RX por unidad. Compilar no certifica montaje.

## Validacion de software del 2026-10-16

- `pio run -e node2_mission -e node2_selftest`: ambos SUCCESS, con PlatformIO
  Core 6.1.19. Binarios en `.pio/build/node2_mission/firmware.bin` y
  `.pio/build/node2_selftest/firmware.bin`.
- `pio test -e native_test`: 64/64 casos aprobados tras corregir la linea
  danada de `build_src_filter` en `platformio.ini`.
- Logs locales: `.pio/node2-build-validation.log` y `.pio/node2-native-validation.log`.

La compilacion y los tests anteriores no sustituyen la validacion fisica.

## Carga en el segundo maletin del 2026-10-16

`node2_mission` instalado en COM9 (USB-SERIAL CH340 detectado por Windows),
con escritura y hash verificados. Los dos primeros intentos no recibieron datos
del ESP32; el tercer intento termino SUCCESS tras solicitar entrada manual con
BOOT/EN. No se confirma que el usuario accionara esos botones.

El arranque Serial muestra `[FW] scripted-live-3` y tres puntos DEMO de 900000 ms,
pero se reinicia repetidamente con `Brownout detector was triggered`. No llego
el anuncio `[BT] IOP-Dominion-2 READY`; no se da por validado Bluetooth ni el
funcionamiento continuo. Tambien aparece `BOOT BUTTON_BLUE=1 BUTTON_RED=1`;
falta comprobar que estuvieran sueltos y revisar entradas si lo estaban.

Revisar alimentacion USB/3.3 V y cable antes de probar descarga. Empezar con USB
de datos conocido y conexion directa al PC, bateria/cargas desconectadas. No
desactivar el detector de brownout para ocultar el reinicio. No se ha medido el
rail ni identificado su causa concreta. Las pruebas de LCD, teclado, pulsadores
y radio siguen pendientes en esta unidad.

Logs: `.pio/node2-upload-manual.log` y `.pio/node2-boot-validation.log`.

Reinstalacion posterior del mismo dia: `node2_mission` cargado de nuevo en COM9,
SUCCESS y hash verificado. El nuevo arranque muestra ambos botones sueltos
(`BOOT BUTTON_BLUE=0 BUTTON_RED=0`) y firmware `scripted-live-3` con tres puntos
DEMO. Persisten los reinicios por brownout antes de Bluetooth READY. El monitor
se cerro tras la captura. Logs: `.pio/node2-reinstall-upload.log` y
`.pio/node2-reinstall-boot.log`. No se han cambiado GPIO ni deshabilitado el
detector de baja tension.

Comparacion posterior del 2026-10-16: se cargo temporalmente `node2_selftest`
con hash verificado. En una captura de 20 segundos se observo un solo menu de
arranque y cero brownouts; SPI y envio de inicializacion LCD indicaron OK, LoRa
init indico FAIL. No se confirmo visualmente la pantalla ni si la radio estaba
conectada durante esa prueba. El usuario desconecto el equipo y despues lo
reconecto para continuar.

Se restauro `node2_mission` en COM9 con hash verificado. La captura posterior
de 20 segundos registro 11 brownouts, 11 arranques de mision y ningun anuncio
Bluetooth READY. Los botones aparecieron sueltos. El firmware instalado queda
en mision; el monitor esta cerrado. La comparacion situa el fallo durante el
arranque del runtime, cerca del inicio de Bluetooth, pero no identifica por si
sola la causa electrica. Logs: `.pio/node2-brownout-selftest-upload.log`,
`.pio/node2-brownout-selftest-boot.log`, `.pio/node2-mission-restore-upload.log`
y `.pio/node2-mission-restore-boot.log`.
