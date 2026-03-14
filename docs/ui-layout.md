# Layout de UI para LCD12864

## Restriccion de partida

Solo existe una pantalla 128x64 monocroma. La UI debe ser sobria, funcional y contenida en RAM.

## Decision de implementacion

La base usa modo de texto `U8x8` sobre una rejilla de 16 columnas x 8 filas.

Motivos:

- cero framebuffer completo en RAM
- refresco simple
- bajo acoplamiento con el resto del firmware
- suficiente para estado, progreso, tokens y remotos

## Distribucion propuesta

```text
fila 0 -> cabecera: nodo + estado corto + degradado/ok
fila 1 -> propietario y equipo activo
fila 2 -> progreso + tokens
fila 3 -> barra textual de progreso
fila 4 -> remoto 1
fila 5 -> remoto 2
fila 6 -> remoto 3
fila 7 -> salud local resumida
```

## Prioridades de informacion

1. estado local
2. progreso de captura o neutralizacion
3. tokens
4. resumen de remotos
5. salud degradada del nodo

## Frecuencia de refresco

Refresco moderado:

- alrededor de `200 ms` por defecto
- suficiente para lectura humana
- reduce carga en CPU y bus SPI compartido

## Degradacion si falta espacio

- se usan abreviaturas de 2 a 4 caracteres para equipos y estados
- el resumen remoto es de una linea por nodo
- si en el futuro hay mas nodos visibles que filas, se priorizan los de punto frente a telemetria secundaria

## TODO tecnico

- ajustar abreviaturas y contraste cuando exista hardware real
- validar legibilidad del layout con la pantalla concreta y su backlight
