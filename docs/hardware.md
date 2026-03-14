# Hardware asumido

## Componentes base por nodo

- maletin tipo Pelican
- Arduino Nano 3.0 compatible
- LCD12864-06D 128x64, controlador ST7565R, interfaz SPI, logica a 3.3V
- modulo LoRa SX1278, SPI, logica a 3.3V
- pulsador azul iluminado 12V
- pulsador rojo iluminado 12V
- tira LED azul 12V
- tira LED roja 12V
- buzzer 12V

## Entradas

- boton azul
- boton rojo

Se asume lectura por contacto seco a GND con `INPUT_PULLUP`, salvo que el hardware final demuestre otra necesidad.

## Salidas

- luz pulsador azul
- luz pulsador rojo
- tira LED azul
- tira LED roja
- buzzer 12V

Estas salidas se tratan en software como lineas logicas de control hacia drivers externos. No se consideran cargas directas del microcontrolador.

## Perifericos SPI

### Bus compartido

El Nano aporta el SPI hardware:

- `D11` -> `MOSI`
- `D12` -> `MISO`
- `D13` -> `SCK`

Estos tres pines se comparten entre:

- LCD12864-06D / ST7565R
- SX1278

### Lineas exclusivas del display

- `CS` propio
- `DC` propio
- `RST` propio

### Lineas exclusivas del SX1278

- `CS` propio
- `RST` propio
- `DIO0` propio

## Restricciones de pines del Nano

- `D11`, `D12`, `D13` quedan reservados para SPI
- `D0`, `D1` se evitan para no interferir con serie
- `D2` es buena candidata para `DIO0` por ser pin apto para interrupcion
- las salidas de 12V pueden ocupar pines analogicos usados como digitales

## Restricciones reales de integracion

- el Nano es de 5V y no debe atacarse el display ni el radio de 3.3V sin tratamiento de nivel
- el SX1278 no debe asumirse alimentable desde una salida 3.3V debil del entorno si no se valida corriente
- el perfil de inicializacion del LCD debe validarse contra el modulo exacto

## TODO tecnico

- confirmar el datasheet o referencia exacta del LCD12864-06D usado en la compra real
- confirmar si el breakout SX1278 incluye regulacion o solo expone el chip a 3.3V
- fijar un pinout final una vez exista esquematico y conectorado interno del maletin
