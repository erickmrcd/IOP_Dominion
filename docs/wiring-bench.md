# Wiring Bench

## Objetivo

Cableado provisional para pruebas de bancada del nodo organizador.

## Conexion minima recomendada

- `ESP32-S3`
- modulo LoRa externo
- alimentacion estable a `3V3`
- consola serie

## Conexion HMI

- dejar panel y tactil como conexion provisional hasta seleccionar hardware final
- si se usa panel temporal, documentar el adaptador y el bus real empleado

## Conexion LoRa

- `SCK -> GPIO12`
- `MISO -> GPIO13`
- `MOSI -> GPIO11`
- `CS -> GPIO9`
- `RESET -> GPIO8`
- `DIO0 -> GPIO14`

## Advertencias

- no considerar definitivo este cableado
- documentar cualquier cambio de panel o touch antes de consolidarlo
