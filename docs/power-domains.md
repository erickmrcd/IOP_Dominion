# Dominios de potencia

## Vision general

El sistema tiene tres dominios electricos distintos:

- `12V`: cargas visuales y sonoras
- `5V`: Arduino Nano
- `3.3V`: LCD12864-06D ST7565R y SX1278

## Recomendacion de alimentacion

Topologia sugerida a validar:

```text
12V principal
  -> buck estable a 5V para Nano
  -> buck o LDO adecuado a 3.3V para display + SX1278
  -> 12V directo para LEDs, luces de botones y buzzer, siempre via drivers
```

No se recomienda basar el diseno en meter 12V a `VIN` y esperar que el Nano alimente el resto del sistema.

## Masa comun

Debe existir masa comun entre:

- Nano
- display
- SX1278
- etapa de potencia de 12V

Sin masa comun, las referencias logicas dejan de ser validas y el sistema puede comportarse de forma erratica o danarse.

## Riesgos si se cablea mal

- el SX1278 puede bloquearse o fallar en TX por falta de corriente o ruido
- el display puede mostrar basura o no inicializar
- los MOSFETs pueden no conmutar correctamente
- una mala distribucion de retornos puede meter ruido de 12V en la logica

## TODO tecnico

- dimensionar la fuente 3.3V con margen real para el radio
- revisar filtrado local y desacoplos cerca de display y SX1278
- definir estrategia de masa y retorno antes de cablear el maletin
