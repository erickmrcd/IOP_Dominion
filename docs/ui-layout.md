# UI Layout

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

- fila 0: nodo, nombre corto, estado local y marca de degradacion
- fila 1: owner local y equipo activo
- fila 2: modo actual y resumen global sobrio
- fila 3: barra de progreso
- fila 4: mensaje local, warning/deshabilitacion, victoria, tickets o degradacion global segun contexto
- filas 5-7: resumen remoto

Controles de captura: mantener `*` para azul o `#` para rojo, con los mismos tiempos que BUTTON_1/BUTTON_2. Soltar antes de completar cancela la accion. El runtime escanea el teclado; las otras diez teclas no tienen funcion de juego.

### Selector local de modo

- modo actual
- nodos activos
- `node_id` local como referencia
- confirmacion simple
- apertura por autostart o manteniendo ambos controles (`*` y `#`, o los botones equivalentes) durante `1500 ms` en `NEUTRAL_IDLE`; soltar ambos antes de navegar
- navegacion:
  - azul o `*` cambia valor
  - rojo o `#` avanza
  - en confirmacion, azul o `*` guarda; rojo o `#` cancela

## Mision `DATA_DOWNLOAD`

Al seleccionar `DATA`, la pantalla de mision sustituye la de captura:

| Fila | Contenido |
| --- | --- |
| 0 | `DEMO` o `DATOS`, completados/total y `RF+`/`RF-` |
| 1-3 | P1/P2/P3, `PEND/DESC/PAUS/LIST`, restante `MM:SS` |
| 4 | aviso de inicio, pausa, error o `MISION COMPLETA` |
| 5-6 | coordenadas, clave enmascarada o controles del resumen |
| 7 | gesto de ambos botones fisicos para servicio |

Los tres estados permanecen visibles al introducir datos. Con mas de tres puntos
se paginan grupos de tres cada cuatro segundos. El tiempo restante se redondea
hacia arriba al segundo; terminado muestra `00:00`.

`#` abre y confirma; las cifras tambien abren el formulario. `*` borra y retrocede
con campo vacio; en el resumen pausa. Azul abre y rojo pausa/cancela. Abrir el
formulario pausa la descarga existente. Ambos botones fisicos durante 1500 ms
abren servicio, sujeto al bloqueo por organizador. En el selector, `DATA` muestra
`PUNTOS` y omite editar cantidad de nodos. Ver [guia](scripted-mission.md).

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
