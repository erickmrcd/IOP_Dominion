# UI Layout

## Restriccion de pantalla

- 128x64
- monocroma
- 16 columnas x 8 filas en `U8x8`

## Pantallas activas

### Arranque y diagnostico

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

### Selector local de modo

- modo actual
- nodos activos
- `node_id` local como referencia
- confirmacion simple
- apertura por autostart o manteniendo ambos botones en `NEUTRAL_IDLE`
- navegacion:
  - azul cambia valor
  - rojo avanza
  - en confirmacion, azul guarda

## Resumen remoto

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

## Servicio BLE

La LCD conserva sus pantallas. El self-test añade paso `13` con BLE INIT y OK/FAIL/DISABLED; no hay menú BLE ni UI de pairing. El selector físico existente representa CONFIG_MODE para la API BLE. Una configuración BLE aceptada sincroniza su copia de trabajo para evitar que una confirmación posterior restaure valores anteriores. El nombre administrativo BLE no sustituye automáticamente etiquetas del LCD; el advertising sigue derivando del node_id.

El selector muestrea botones y consume sus edges en el mismo tick de 80 ms; los ticks de entrada intermedios ya no borran una pulsación antes de que llegue al selector. Esta corrección está cubierta por tests de App real con HAL simulada y requiere repetir la prueba de botones/LCD en bancada.
