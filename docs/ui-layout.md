# UI Layout

## Restriccion de pantalla

- 128x64
- monocroma
- texto sobrio
- 16 columnas x 8 filas en modo `U8x8`

## Reparto de filas

- fila 0: nodo y estado corto
- fila 1: owner y equipo activo
- fila 2: tokens y salud display/LoRa
- fila 3: barra de progreso
- fila 4: mensaje principal del modo actual
- filas 5-7: resumen de nodos remotos

## Pantallas previstas

### Arranque

- nombre del sistema
- nombre del nodo
- fase actual de bring-up o self-test

### Principal

- estado local compacto
- owner
- tokens
- salud de subsistemas

### Captura/progreso

- barra horizontal ASCII
- mensaje contextual: `READY`, `BLUE 037%`, `RED CONTROLS`, `DEGRADED MODE`

### Resumen remoto

- hasta 3 nodos visibles
- estado corto por fila
- indicacion de `SELFTEST` u `OFFLINE`

## Prioridades visuales

1. estado local
2. progreso o error actual
3. estado remoto resumido

## Degradacion

Si falta espacio:

- priorizar texto corto sobre detalle
- truncar nombres visibles
- no usar graficos ni bitmap grandes
