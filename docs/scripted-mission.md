# Mision guionizada del maletin

## Configuracion de campo vigente

Defaults de `kFieldMission`, con 15 minutos por ubicacion y sin marca DEMO:

| Lugar | Coordenadas | Clave | USA fijo, sin Bluetooth |
| --- | --- | --- | --- |
| Oficina | 40825557 | 7971 | `40825557#7971#` |
| Bunker | 40835556 | 3782 | `40835556#3782#` |
| C. Mando. | 40885555 | 7219 | `40885555#7219#` |

En perfiles con selector de bando, anteponer `1#` para USA o `2#` para ESP.
Una NVS valida conserva prioridad. `kDemoMission` mantiene los datos cortos de
bancada de las secciones DEMO y las pruebas; ya no es el default de los nodos.

La luz del bando activo parpadea 350 ms encendida / 350 ms apagada mientras
descarga. Al completar cada ubicacion queda fija. Al iniciar otra vuelve a
parpadear; al pausarla se apaga, aunque una ubicacion anterior este completada.
Formularios y servicio apagan la luz. Al cerrar un formulario sin iniciar otra
descarga puede volver la indicacion fija de la ultima finalizacion del bando.
Reiniciar borra progreso e indicacion fija. El zumbador permanece apagado.

`DATA_DOWNLOAD` (`DATA` en el selector) simula una descarga de 15 minutos en cada
una de las ubicaciones del plano (tres DEMO, configurables de 1 a 8). Se elige
el ejercito antes de introducir coordenadas numericas y clave. Solo una descarga
avanza a la vez. Cada pareja ejercito/posicion conserva su propio estado y tiempo
en RAM. La pantalla muestra los puntos del ejercito seleccionado.

## Perfil de firmware

`node1_mission` es el entorno por defecto de `platformio.ini` y arranca en la
mision si no hay configuracion guardada. Un modo guardado en NVS prevalece.
Para el segundo maletin usar `node2_mission`: mismo flujo, ID 2 / BRAVO y
Bluetooth `IOP-Dominion-2`. [Instalacion y prueba](second-case.md).
`node1`, `node2` y `node3` tienen default `ESCALATION`; tambien
pueden seleccionar `DATA` desde el selector local de servicio.

```bash
pio run -e node1_mission
pio run -e node1_mission -t upload --upload-port COM9
pio device monitor --port COM9 --baud 115200
```

El pinout no cambia. Las luces arrancan apagadas y solo parpadea la del bando
que descarga: USA/azul o ESP/rojo; al completar cada ubicacion queda fija. Al
pausar, abrir formulario o entrar en servicio se apaga; reanudar devuelve el parpadeo. El zumbador permanece
apagado. Las salidas controlan MOSFET/driver externo, no alimentan lamparas.
La polaridad y alimentacion real de cada driver requieren validacion de bancada.

## Credenciales DEMO (fixture de pruebas, no defaults de campo)

El perfil `node2_mission_usb` es una variante de prueba: Bluetooth desactivado,
USA/azul fijo y entrada directa de coordenadas desde boot. En ese perfil usar
`101#1111#`, sin el prefijo de bando de la tabla siguiente. Pausa y reanudacion
conservan el bando fijo. Fuerza DATA en RAM sin reescribir modo ni credenciales
de NVS. El perfil normal sigue ofreciendo ambos bandos y configuracion Android.

Estos valores sirven exclusivamente para probar el flujo; no son las coordenadas
ni las claves definitivas del evento. La cabecera de pantalla muestra `DEMO`.

| Punto | Coordenadas | Clave | USA desde el resumen | ESP desde el resumen |
| --- | --- | --- | --- | --- |
| P1 Oficina | 101 | 1111 | `1#101#1111#` | `2#101#1111#` |
| P2 Bunker | 202 | 2222 | `1#202#2222#` | `2#202#2222#` |
| P3 Centro de mando | 303 | 3333 | `1#303#3333#` | `2#303#3333#` |

Estos nombres son defaults de compilacion. Una configuracion NVS previa conserva
sus nombres, coordenadas y claves; no se sobrescribe al cargar firmware. La LCD
abrevia nombres en el resumen y los muestra completos al descargar o pedir clave.

La primera cifra o `#` abre el selector de ejercito. Elegir `1` para `USA`
(azul) o `2` para `ESP` (Espana, rojo) y confirmar con `#`. Se puede corregir
la eleccion antes de confirmar. Despues, `#` confirma coordenadas y clave.
La clave se muestra como asteriscos y no se imprime por Serial. Los designadores
son etiquetas de bando para el juego; no se deduce el ejercito de las coordenadas.

En el resumen, la cabecera identifica el ejercito cuyos puntos se muestran. Cada cuatro segundos
alternan la cuenta atras `MM:SS` y una barra simulada de seis celdas basada en el
tiempo acumulado de ese ejercito y posicion. La barra no representa datos reales
ni usa progreso de otra coordenada. Un punto pausado mantiene su barra. Con mas
de tres posiciones, cada pagina permanece ocho segundos para mostrar ambas vistas.

## Interrumpir y volver

- Descarga de **USA/azul**: una pulsacion de **rojo/ESP** la deja pausada.
- Descarga de **ESP/rojo**: una pulsacion de **azul/USA** la deja pausada.
- El boton propio no interrumpe ni abre formularios. Sin descarga activa los
  pulsadores individuales no cambian el formulario ni el ejercito.
- Mantener el boton propio no bloquea al rival. Presionar ambos tambien pausa;
  mantenerlos 1,5 segundos permite el gesto de servicio descrito mas abajo.
- La cancelacion rival conserva el tiempo exacto; no reinicia ni borra otros puntos.
- En el resumen, `*` pausa como control local de servicio.
- Abrir otro formulario con `#` o una cifra tambien pausa inmediatamente.
- En el formulario, `*` borra una cifra. Con el campo vacio vuelve al paso anterior:
  clave, coordenadas, ejercito, resumen. En la eleccion de ejercito vuelve al resumen.
- Para reanudar, seleccionar el mismo ejercito e introducir las coordenadas y clave.
- Cambiar de ejercito muestra su propio progreso; no hereda el del rival. La clave
  de cada posicion es comun a ambos bandos.
- Un punto completado mantiene `LIST 00:00` / `LIST [======]` para ese ejercito.
- Al completar todos los puntos del ejercito seleccionado aparece `MISION COMPLETA`.
- Si el plazo ya se ha cumplido al procesar la pulsacion rival, prevalece completar.

Azul/rojo son los nombres logicos de BUTTON_1/BUTTON_2; comprobar su correspondencia
con los colores fisicos tras el recableado. El teclado permite probar el flujo,
pero la cancelacion rival exige el pulsador fisico del color correspondiente.

Mantener ambos botones fisicos durante 1,5 segundos abre el selector y pausa la
descarga, si el servicio esta permitido y no hay organizador presente. Soltar
ambos antes de navegar. En `DATA`, mantener `*` y `#` juntos no abre servicio.
Dentro del selector mantienen sus funciones habituales de navegacion. Cambiar
de modo conserva el progreso pausado en RAM.

## Configuracion para el evento

Usar [Dominion Control](../android/DominionControl/README.md): conectar al ESP32,
leer configuracion, seleccionar Guionizada, editar puntos/clave y duracion,
desactivar datos DEMO y guardar. Si hay una descarga activa, pausarla primero.
El guardado reinicia el progreso y conserva los ajustes en NVS para futuros
arranques. No requiere recompilar ni un ordenador durante la configuracion.

`include/config/mission_config.h` conserva los defaults DEMO de compilacion y
`include/config/node_config.h` selecciona los de cada nodo. Si se editan defaults
en codigo, recompilar/cargar; una configuracion NVS valida sigue teniendo prioridad.

- Coordenadas: entre 1 y 20 cifras, distintas para cada punto.
- Clave: entre 1 y 12 cifras.
- Los ceros iniciales cuentan; `00101` es distinto de `101`.
- Acordar el formato del plano como secuencia de cifras sin separadores.
- Duracion: `900000 ms` por ubicacion; el valor es configurable.
- Capacidad: 1..8 ubicaciones, independiente del numero de nodos de radio.
  Con mas de tres se paginan grupos de tres cada ocho segundos (cuatro de cuenta
  atras y cuatro de barra).

Una configuracion vacia, duplicada o no numerica muestra `CONFIG INVALIDA`.
Los buffers son fijos; no se utiliza `String` dinamico.

## Tiempo y radio

El progreso de ambos ejercitos reside en RAM y se borra al apagar o reiniciar.
El tiempo pausado no cuenta y no se requieren otros nodos para avanzar una descarga autorizada. La
aplicacion continua escaneando entradas, refrescando LCD y atendiendo LoRa.

La llegada a la posicion se valida por las credenciales que entrega la organizacion;
este hardware no comprueba GPS ni presencia fisica. LoRa mantiene anuncios de
configuracion y heartbeat; no transfiere archivos, coordenadas, claves ni progreso
de las ubicaciones. `RF+` indica que el driver arranco, no una respuesta remota.

El modo de radio es `5`, conservando `StatePacket` de 27 bytes y protocolo version 1.
Los receptores antiguos que solo aceptan modos 1..4 rechazaran esos paquetes;
recompilar los participantes con el encabezado comun actualizado antes de probar
integracion. No cambia el papel del organizador ni se implementa su HMI.

## Prueba de bancada

1. Confirmar `DEMO USA`, P1/P2/P3 `PEND 15:00` y entradas sueltas al arrancar.
2. Introducir `1#101#1111#`: solo P1/USA debe mostrar `DESC` y descontar tiempo.
3. Verificar alternancia a `P1 DESC [......]` y avance de su barra con el tiempo.
4. Pulsar azul: sigue descargando. Pulsar rojo: aparece `RIVAL: EN PAUSA` y se
   conserva el tiempo de P1/USA aunque transcurran varios minutos.
5. Introducir `2#101#1111#`: P1/ESP empieza desde 15 minutos. Rojo no interrumpe;
   azul pausa. Volver con `1#101#1111#`: USA continua con su tiempo conservado.
6. Pausar con `*` y descargar otra posicion del mismo ejercito: cada tiempo y barra
   debe permanecer independiente. Probar clave incorrecta sin iniciar descarga.
7. Desde Android, configurar hasta ocho posiciones y guardar con controles sueltos
   y descarga pausada. Comprobar P4..P8 y las dos vistas en cada pagina.
8. Validar 15 minutos reales hasta `LIST 00:00` / barra llena. Completar todos los
   puntos para USA: ESP debe conservar sus propios pendientes/pausados.
9. Mantener ambos botones 1,5 segundos: abre servicio y pausa sin borrar progreso.
10. Reiniciar: ambos ejercitos vuelven a pendientes; configuracion NVS se conserva.

Las pruebas nativas usan un reloj simulado para validar duracion, cancelacion
bilateral, reanudacion, independencia por ejercito/posicion, ocho puntos, ambas
vistas y rollover de `millis()`. La duracion real, los colores fisicos de botones,
legibilidad de pantalla y radio compartiendo SPI necesitan la prueba de bancada.

## Validacion de software del 2026-10-15

- 57/57 pruebas nativas aprobadas (`pio test -e native_test`).
- Compilados `node1_mission`, `node1`, `node2`, `node3` y `node1_selftest`.
- APK Android debug generado, seis tests JUnit aprobados y lint sin incidencias.
- Registros locales: `.pio/scripted-final-native.log`,
  `.pio/scripted-final-build.log` y `.pio/scripted-final-android.log`.

Esta validacion no carga el firmware en el dispositivo ni sustituye las pruebas
fisicas anteriores. Configuracion NVS y `StatePacket` LoRa conservan su formato.

## Seleccion desde Android y pantalla de descarga

Con firmware `scripted-live-2`, la app ofrece **Seleccionar USA - azul** y
**Seleccionar ESP - rojo**. Preparan el bando y abren coordenadas en la LCD;
introducir `101#1111#` para P1 DEMO (sin repetir `1#`/`2#`). Si ya descarga,
pausar primero. Los botones no guardan configuracion ni inician la descarga.
El flujo local `1#101#1111#` / `2#101#1111#` sigue disponible.

Editar **Nombre operativo USA/ESP** desde la configuracion de la app y guardar.
Defaults de simulacion: `USOCOM` y `MOE`. Hasta 16 caracteres visibles en la LCD,
sin acentos; no son codigos de pais ni cambian el color. Los nombres sobreviven
al apagado. Guardar ajustes reinicia el progreso, como los demas parametros.

Una descarga activa muestra una pantalla dedicada:

```text
USOCOM
DESCARGA DATOS
USA P1  50% RF+
[=======.......]
Centro de mando
# OTRO * PAUSA
ROJO CANCELA
AMBOS 1.5s MENU
```

La cuarta fila comienza con una barra de 14 celdas y alterna cada cuatro segundos
de descarga acumulada con `RESTA MM:SS`. El nombre, pais, punto y porcentaje
permanecen visibles. ESP muestra su nombre operativo y `AZUL CANCELA`.
Al pausar vuelve el resumen paginado del bando seleccionado.

La app consulta telemetria cada 500 ms y muestra barras/tiempos de ambos bandos,
nombre del que descarga, punto activo, tiempo encendido y salud de LCD/LoRa.
Tras dos segundos sin datos marca la muestra antigua; no simula avance local.
LoRa disponible sigue indicando driver inicializado, no recepcion confirmada.

Si falta la eleccion de bando o la barra, comprobar el firmware del ESP32, no solo
la version de la app: compilar no carga el dispositivo. El arranque por Serial
muestra `[FW] scripted-live-2` y la app muestra el mismo identificador.

## Validacion del firmware instalado `scripted-live-2` (2026-10-15)

- 62/62 pruebas nativas aprobadas; nueve tests JUnit Android aprobados y lint sin incidencias.
- `node1_mission` compilado y cargado en COM9; escritura/hash verificados por esptool.
- Arranque real: `[FW] scripted-live-2`, tres posiciones, `CONFIG=NVS`, Bluetooth READY.
- APK actualizado instalado en el telefono; el usuario confirma EN DIRECTO,
  identificador correcto y puntos de USA/ESP recibidos.
- El usuario confirma seleccion de bando y LCD con nombre, descarga y barra/tiempo.
- La cancelacion rival y los tiempos exactos estan cubiertos por pruebas nativas;
  no se repite ni se da por realizada una descarga fisica completa de 15 minutos.

Registros: `.pio/live-native-validation.log`, `.pio/live-android-validation.log`,
`.pio/live-firmware-validation.log`, `.pio/live-upload-validation.log` y
`.pio/live-boot-validation.log`. El esquema NVS anterior migra los nombres que
faltan sin cambiar coordenadas/clave. LoRa conserva version y tamano de paquete.

## Nombres editables de posiciones (`scripted-live-3`)

Cada posicion tiene un campo **Nombre del lugar** en la app: Oficina, Iglesia,
Centro de mando, etc. Maximo 16 caracteres ASCII, primer caracter alfanumerico;
se admiten letras, cifras, espacios, punto, guion, guion bajo y barra. Un nombre
vacio en el formulario recupera P1/P2/etc. Los nombres pueden repetirse: las
coordenadas numericas siguen siendo la identidad unica de cada posicion.

Guardar conserva los nombres en NVS y reinicia la sesion; pausar primero. El
firmware migra configuraciones anteriores sin perder coordenadas, claves ni
nombres operativos. Las posiciones sin nombre conservan su etiqueta P1/P2/etc.
El nombre es compartido por USA y ESP; el progreso sigue separado por bando.

Durante la descarga, la fila 4 de la LCD muestra el nombre completo del lugar,
en lugar de repetir coordenadas. Tambien se ve al introducir la clave. En el
resumen, los nombres personalizados se abrevian a siete caracteres (seis con
cuentas de mas de 999 minutos); P pendiente, H pausada, L lista. La vista de barra
conserva el prefijo del lugar. La app muestra el nombre completo en la telemetria
y en el encabezado del intento activo, sin depender de los cambios aun sin guardar.

El acceso sigue siendo ejercito + coordenadas numericas + clave. No se puede
iniciar un intento escribiendo Oficina en lugar de las coordenadas. El pinout,
el bus SPI y el protocolo LoRa no cambian.

Validacion de nombres del 2026-10-15: 64/64 pruebas nativas y 11/11 JUnit Android,
lint sin incidencias, APK actualizado instalado y firmware `scripted-live-3`
cargado en COM9 con hash verificado. Arranque real con tres posiciones,
credenciales configuradas, `CONFIG=NVS` y Bluetooth READY. Registros locales:
`.pio/position-names-native.log`, `.pio/position-names-android.log`,
`.pio/position-names-firmware.log`, `.pio/position-names-upload.log` y
`.pio/position-names-boot.log`. La edicion/visualizacion de un nombre personalizado
se verifica en bancada siguiendo los pasos anteriores; no se guardan ejemplos
sobre la configuracion del evento automaticamente.
