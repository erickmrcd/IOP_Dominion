# Propuesta inicial de cableado lógico

## Estado de este documento

Esta propuesta es intencionadamente provisional. El objetivo es fijar una base coherente para software y documentación sin presentar el pinout como definitivo.

## Buses reservados

- I2C: `A4 = SDA`, `A5 = SCL`
- SPI LoRa: `D11 = MOSI`, `D12 = MISO`, `D13 = SCK`

## Propuesta provisional de pines

```text
D2   -> entrada botón azul
D3   -> entrada botón rojo
D4   -> salida luz botón azul (a driver)
D5   -> salida luz botón rojo (a driver)
D6   -> salida tira LED azul (a driver)
D7   -> salida tira LED rojo (a driver)
D8   -> salida buzzer 12V (a driver)
D9   -> SX1278 NSS / CS
D10  -> SX1278 RESET
A0   -> SX1278 DIO0
A4   -> LCD1 + LCD2 SDA
A5   -> LCD1 + LCD2 SCL
```

## Suposiciones adoptadas

- entradas de pulsador cableadas como contacto seco a GND con `INPUT_PULLUP`
- luces y cargas de 12V conmutadas mediante driver externo
- LCD primario y secundario en direcciones I2C distintas

## Validaciones pendientes

- direcciones I2C reales de ambos LCD
- pin `DIO0` requerido por el módulo LoRa exacto
- necesidad de adaptación de nivel entre Nano y SX1278
- corriente total y distribución de alimentación

## Recomendación práctica

Antes de fabricar o cablear de forma definitiva:

1. validar cada subsistema por separado
2. confirmar el módulo SX1278 concreto
3. medir consumo real de cada carga a 12V
4. cerrar esquemático eléctrico y mapa de conectores del maletín

## TODO tecnico

- validar si `A0` es el mejor pin para `DIO0` segun el uso de interrupciones real
- confirmar si las luces de pulsadores comparten negativo o positivo con la instalacion del maletin
- decidir tipo exacto de conectorado interno para mantenimiento y sustitucion rapida
