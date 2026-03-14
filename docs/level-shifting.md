# Adaptacion de niveles logicos

## Problema

El Arduino Nano trabaja a 5V y los dos perifericos SPI del nodo trabajan a 3.3V:

- LCD12864-06D con ST7565R
- SX1278

Por tanto, las salidas del Nano no deben conectarse como si fueran logicamente compatibles por defecto.

## Senales afectadas

Desde Nano hacia perifericos de 3.3V:

- `MOSI`
- `SCK`
- `display CS`
- `display DC`
- `display RST`
- `LoRa CS`
- `LoRa RST`

Senales de retorno hacia el Nano:

- `MISO` del bus SPI
- `DIO0` del SX1278

Estas entradas pueden requerir tambien validacion de umbral, aunque el problema mas critico suele ser el camino 5V -> 3.3V.

## Enfoque recomendado

- asumir adaptacion de nivel externa desde el inicio
- usar una solucion apta para SPI y para la frecuencia configurada
- mantener `CS` altos por defecto para evitar colisiones en el bus compartido

## Lo que esta fuera de esta base

Esta base no fija un componente exacto de level shifting porque depende del hardware adquirido, pero si fija el requisito:

- no cablear directamente el Nano a los perifericos SPI de 3.3V sin validacion seria

## Riesgos de ignorarlo

- dano permanente del display o del SX1278
- comportamiento inestable del bus SPI
- fallos de inicializacion intermitentes
- perdida de paquetes LoRa

## TODO tecnico

- seleccionar la topologia exacta de adaptacion de nivel
- verificar que la frecuencia SPI configurada es compatible con esa topologia
- medir integridad de senal si el cableado interno del maletin es largo
