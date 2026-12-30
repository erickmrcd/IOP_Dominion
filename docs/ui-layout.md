# UI Layout

Los tres destinos de campo por defecto son Oficina, Bunker y C. Mando.
La LCD abrevia los nombres en el resumen; en descarga y clave se muestran
completos. La autenticacion sigue usando coordenadas numericas y clave.
La luz del bando activo parpadea al descargar y queda fija al completar cada
ubicacion. Pausa/formulario/servicio la apagan. Nombres guardados en NVS
prevalecen sobre defaults de compilacion. Datos actuales en [guia](scripted-mission.md).

## Variante de un solo bando

`node2_mission_usb` arranca con USA fijo en el formulario de coordenadas y sin
Bluetooth. Omite la pantalla de eleccion de ejercito en todos los intentos:
P1 DEMO se introduce como `101#1111#`. Tras iniciar o pausar vuelve al resumen
USA; una cifra abre coordenadas conservando esa primera cifra. `*` con
coordenadas vacias vuelve al resumen. La pantalla de descarga y la cancelacion
por rojo conservan su comportamiento. Los perfiles normales mantienen el selector
USA/ESP. No cambia el layout 128x64 ni la asignacion de teclas.

## Restriccion de pantalla

- 128x64
- monocroma
- 16 columnas x 8 filas en `U8x8`

## Pantallas activas

La UI Android de servicio presenta conexion/autenticacion, modo (guionizada primero),
parametros comunes, ubicaciones/clave y duracion, estado consultado cada 2 segundos,
y acciones leer/guardar/pausar/reset. El refresco de estado conserva el formulario
en edicion; leer de nuevo confirma su descarte. Guardar/reset confirma la perdida
de progreso. Las claves se enmascaran en sus campos.

El selector LCD permanece disponible. Muestra el numero de destinos realmente
configurado desde el movil; confirmar modo/nodos fisicamente cambia solo RAM.
La app muestra `persisted=false` hasta guardar. No se introducen pantallas de HMI
central. Ver [Dominion Control](../android/DominionControl/README.md).

### Arranque y diagnostico

- con BUZZER_2 sin pin asignado, el comando de self-test `10` muestra `BUZZER 2` / `DISABLED` y no genera pulso; GPIO33 se usa para R2
- arranque: `IOP DOMINION`, `NODE <id>`, `DISPLAY OK` (confirmar visualmente; LCD no tiene respuesta de lectura)
- `node1_selftest`: el elemento seleccionado por Serial, estado de boton y ultima tecla
- comandos `1..12` y `0` descritos en `bringup-plan.md`; los pulsos individuales duran 150 ms

### Runtime principal

En `field_dominion` se conserva este layout: muestra `CONQ`, identidad
provisionada y remotos `ON/ST/OFF/UNK`. Sin provision valida aparece
`SIN IDENTIDAD / USAR INSTALADOR / LORA SIN TX` y no se entra al runtime.
El selector admite hasta 7 puntos, omitiendo ID 4 al generar la topologia.
Las tres filas remotas existentes no muestran simultaneamente siete nodos;
el monitor Serial del [instalador](windows-flasher.md) registra todos los activos.

- fila 0: nodo, nombre corto, estado local y marca de degradacion
- fila 1: owner local y equipo activo
- fila 2: modo actual y resumen global sobrio
- fila 3: barra de progreso
- fila 4: mensaje local, warning/deshabilitacion, victoria, tickets o degradacion global segun contexto
- filas 5-7: resumen remoto

Rey de la colina muestra los segundos acumulados de azul y rojo en la fila 2.
En la fila 4 aparece el objetivo en la colina o el estado del observador.
Rush muestra sectores tomados, total y segundos restantes en la fila 2, y en
la fila 4 indica sector abierto, tomado o espera de red. Tras la victoria,
la fila 4 anuncia al ganador y se ilumina su grupo de salida.

Controles de captura: mantener `*` para azul o `#` para rojo, con los mismos tiempos que BUTTON_1/BUTTON_2. Soltar antes de completar cancela la accion. El runtime escanea el teclado; las otras diez teclas no tienen funcion de juego.

### Selector local de modo

- modo actual
- nodos activos
- `node_id` local como referencia
- confirmacion simple
- apertura por autostart o manteniendo ambos controles (`*` y `#`, o los
  botones equivalentes) durante `1500 ms` si el nodo está neutral o bloqueado
  por el modo. Suelta ambos antes de navegar.
- navegacion:
  - azul o `*` cambia valor
  - rojo o `#` avanza
  - en confirmacion, azul o `*` guarda; rojo o `#` cancela

## Mision `DATA_DOWNLOAD`

Al seleccionar `DATA`, la pantalla de mision sustituye la de captura:

| Fila | Contenido |
| --- | --- |
| 0 | `DEMO` o `DATA`, ejercito `USA`/`ESP`, completados/total y `RF+`/`RF-` |
| 1-3 | Puntos del ejercito seleccionado, `PEND/DESC/PAUS/LIST`, tiempo o barra simulada |
| 4 | aviso de inicio, pausa, error o `MISION COMPLETA` |
| 5-6 | eleccion de ejercito, coordenadas, clave enmascarada o controles |
| 7 | gesto de ambos botones fisicos para servicio |

Los puntos se agrupan de tres en tres. Cada pagina dura ocho segundos: cuatro
con cuenta atras y cuatro con barra simulada de seis celdas (`[===...]`). Cada
barra depende solo del tiempo de ese ejercito y posicion. El tiempo se redondea
hacia arriba al segundo; terminado muestra `00:00` o `[======]`. Hasta ocho puntos.

`#` abre el formulario: elegir `1 USA` (azul) o `2 ESP` (rojo), confirmar con `#`,
introducir coordenadas y clave. Cada paso se confirma con `#`. `*` borra y retrocede;
en resumen pausa. Abrir el formulario pausa la descarga existente. Los estados,
completados y barras corresponden al ejercito indicado en la cabecera.

Durante una descarga USA, `ROJO CANCELA`; durante una ESP, `AZUL CANCELA`.
La pulsacion rival conserva el tiempo y muestra `RIVAL: EN PAUSA`. El boton propio
no actua. Ambos botones fisicos durante 1500 ms abren servicio, sujeto al bloqueo
por organizador. El boton propio mantenido no bloquea la interrupcion rival;
presionar ambos a la vez tambien pausa, antes de completar el gesto de servicio.
En el selector, `DATA` muestra `PUNTOS` y omite editar cantidad de nodos.
Ver [guia](scripted-mission.md).

## Resumen remoto de captura

- solo 3 nodos visibles a la vez por limitacion de pantalla
- un nodo fuera de partida local se muestra como `INACTIVE`
- un objetivo deshabilitado por reglas globales se muestra como `DISABLED`
- un objetivo en warning previo puede mostrarse como `WARNING`
- conectividad:
  - `ON`
  - `ST`
  - `OFF`
  - `UNKNOWN`

## Prioridades visuales

1. estado local del punto
2. modo y estado global resumido
3. degradacion de red o config mismatch
4. resumen remoto

## Notas de implementacion actual

- la UI ya muestra `ESCALATION` con resumen de superioridad y hold
- la pantalla de captura refleja si el objetivo local esta `ACTIVE`, `WARNING_DISABLE` o `DISABLED`
- tambien mantiene superioridad resumida en los modos que la usan
- tambien muestra `CFG MISMATCH` y `MODE LOCKED`
- la victoria se muestra como mensaje explicito en la fila 4
- no existe aun un menu grande ni navegacion profunda

### Pantalla dedicada de descarga (`scripted-live-2`)

Mientras descarga y el formulario esta cerrado, se prioriza el intento activo:
fila 0 nombre operativo editable (USOCOM/MOE por defecto), fila 1 `DESCARGA DATOS`,
fila 2 pais/punto/porcentaje/radio, fila 3 barra simulada de 14 celdas o restante,
fila 4 nombre completo de la posicion, filas 5..7 pausa/cancelacion/servicio.
La barra se ve desde el inicio y alterna con el tiempo cada cuatro segundos de
avance acumulado. El resumen de tres puntos por pagina vuelve al pausar.

En la eleccion de bando, tras pulsar 1 o 2 se muestra tambien su nombre operativo.
Desde la app, `select_army` prepara directamente el paso de coordenadas.

### Nombres de posiciones (desde `scripted-live-3`)

La LCD activa muestra nombre operativo en fila 0 y nombre del lugar en fila 4,
ambos hasta 16 caracteres. Al pedir clave, la fila 5 identifica el lugar y la fila
6 enmascara la clave. Los errores de credenciales siguen visibles en fila 4.
En el resumen, las etiquetas personalizadas se abrevian a siete caracteres y
usan P/H/L para pendiente/pausada/lista junto al tiempo. En cuentas de cuatro
cifras de minutos el prefijo se reduce a seis para conservar MM:SS completo.
La barra de cada ubicacion conserva su propio progreso. Las etiquetas por defecto
P1/P2/P3 conservan el formato anterior. La app muestra nombres completos.

### Conquista encadenada

La LCD muestra ID, dueno y puntos BLUE/RED en las primeras tres filas. Abajo
aparecen tramo, captura, relevo pendiente o victoria. Con el punto controlado,
`0` abre el menu, `1` permite consultar los codigos alcanzados y `2` introducir
el que se solicita. `#` confirma y `*` borra o sale. Fuera del menu se conservan
los controles de equipo. Ver [guia de partida](conquista-encadenada.md).
