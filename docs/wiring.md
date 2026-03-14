# Cableado logico provisional

## Estado del documento

Este documento no pretende sustituir un esquematico electrico. Su objetivo es fijar un cableado logico coherente con el firmware.

## SPI compartido del Nano

Lineas comunes:

```text
D11 -> MOSI compartido a display + SX1278
D12 -> MISO compartido desde display? y SX1278
D13 -> SCK compartido a display + SX1278
```

Nota:

- algunos modulos ST7565R SPI pueden no usar `MISO` de forma util
- aunque el display no responda por `MISO`, la linea fisica del bus sigue reservada

## Lineas exclusivas propuestas

```text
D2  -> SX1278 DIO0
D3  -> boton azul
D4  -> boton rojo
D5  -> luz pulsador azul -> driver 12V
D6  -> SX1278 RESET
D7  -> display RESET
D8  -> display DC
D9  -> SX1278 CS
D10 -> display CS
A0  -> tira LED azul -> driver 12V
A1  -> tira LED roja -> driver 12V
A2  -> buzzer 12V -> driver
A3  -> luz pulsador rojo -> driver 12V
```

## Que comparte el SPI y que no

Compartido:

- `MOSI`
- `MISO`
- `SCK`

Exclusivo del display:

- `CS`
- `DC`
- `RST`

Exclusivo del SX1278:

- `CS`
- `RST`
- `DIO0`

## Validaciones fisicas obligatorias

- comprobar que el LCD12864-06D real encaja con el perfil de inicializacion elegido
- validar la direccion de flujo y topologia exacta del level shifting
- confirmar si el display necesita solo `MOSI/SCK/CS/DC/RST` o expone alguna senal adicional
- medir el efecto de la etapa de adaptacion de nivel sobre el SPI compartido
- revisar que los drivers de 12V no introducen ruido que afecte a LoRa o al display

## TODO tecnico

- cerrar conectorado interno del maletin
- validar masa y retorno de corriente para evitar ruido sobre el bus SPI
- revisar si el pin seleccionado para `DIO0` es el definitivo tras la fase de pruebas
