# Mision guionizada del maletin

`DATA_DOWNLOAD` (`DATA` en el selector) simula una descarga de 15 minutos en cada
una de tres ubicaciones del plano. Se introducen coordenadas numericas y clave.
Solo una descarga avanza a la vez. Los tres estados y tiempos restantes permanecen
visibles durante la introduccion de datos.

## Perfil de firmware

`node1_mission` es el entorno por defecto de `platformio.ini` y arranca en la
mision si no hay configuracion guardada. Un modo guardado en NVS prevalece.
`node1`, `node2` y `node3` tienen default `ESCALATION`; tambien
pueden seleccionar `DATA` desde el selector local de servicio.

```bash
pio run -e node1_mission
pio run -e node1_mission -t upload --upload-port COM9
pio device monitor --port COM9 --baud 115200
```

El pinout no cambia. En mision las luces y el zumbador reciben orden logica de
apagado desde el arranque. La polaridad real de los drivers sigue pendiente de
validacion de bancada; no hay efectos de luz o sonido definidos para esta mision.

## Credenciales DEMO

Estos valores sirven exclusivamente para probar el flujo; no son las coordenadas
ni las claves definitivas del evento. La cabecera de pantalla muestra `DEMO`.

| Punto | Coordenadas | Clave | Secuencia desde el resumen |
| --- | --- | --- | --- |
| P1 | 101 | 1111 | `101#1111#` |
| P2 | 202 | 2222 | `202#2222#` |
| P3 | 303 | 3333 | `303#3333#` |

La primera cifra abre el formulario. Tambien se abre con `#` o el boton logico
azul. `#` confirma primero las coordenadas y despues la clave. La clave se muestra
como asteriscos y no se imprime por Serial.

## Interrumpir y volver

- En el resumen, `*` o el boton logico rojo pausa la descarga actual.
- Abrir un nuevo formulario con `#`, una cifra o azul tambien pausa inmediatamente.
- En el formulario, `*` borra una cifra. Con el campo vacio vuelve al paso anterior.
- El boton rojo cancela el formulario y vuelve al resumen.
- Para reanudar, introducir de nuevo las coordenadas y clave del punto pausado.
- Un punto completado mantiene `LIST 00:00` y no vuelve a empezar.
- Al completar todos los puntos aparece `MISION COMPLETA`.

Azul/rojo son los nombres logicos de BUTTON_1/BUTTON_2; comprobar su correspondencia
con los colores fisicos tras el recableado. El teclado basta para probar la mision.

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
  Con mas de tres se paginan grupos de tres cada cuatro segundos.

Una configuracion vacia, duplicada o no numerica muestra `CONFIG INVALIDA`.
Los buffers son fijos; no se utiliza `String` dinamico.

## Tiempo y radio

El progreso reside en RAM y se borra al apagar o reiniciar. El tiempo pausado no
cuenta y no se requieren otros nodos para avanzar una descarga autorizada. La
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

1. Confirmar `DEMO`, P1/P2/P3 `PEND 15:00` y entradas sueltas al arrancar.
2. Introducir `101#1111#`: solo P1 debe mostrar `DESC` y descontar tiempo.
3. Pulsar `*`: P1 debe mostrar `PAUS` y mantener su tiempo.
4. Introducir `202#2222#`: P2 avanza y P1 permanece pausado.
5. Pausar y volver con `101#1111#`: P1 continua desde el tiempo que quedaba.
6. Probar una clave incorrecta y corregirla; ninguna descarga debe arrancar.
7. Validar 15 minutos reales hasta `LIST 00:00`, completar los tres y reiniciar:
   todos deben volver a `PEND 15:00`.

Las pruebas nativas usan un reloj simulado para validar duracion y rollover de
`millis()`. La duracion real, legibilidad de la pantalla y radio compartiendo SPI
necesitan la prueba fisica anterior.
