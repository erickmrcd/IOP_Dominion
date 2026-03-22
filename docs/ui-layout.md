# UI Layout

## Restriccion de pantalla

- 128x64
- monocroma
- 16 columnas x 8 filas en `U8x8`

## Pantallas activas

### Runtime principal

- fila 0: nodo, nombre corto, estado local y marca de degradacion
- fila 1: owner local y equipo activo
- fila 2: modo actual, nodos activos y superioridad resumida
- fila 3: barra de progreso
- fila 4: mensaje local, tickets o degradacion global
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

- la UI ya muestra modo, nodos activos y superioridad
- tambien muestra `CFG MISMATCH` y `MODE LOCKED`
- no existe aun un menu grande ni navegacion profunda
