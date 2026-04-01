# Pinout

## Estado

Pinout provisional del nodo organizador sobre `ESP32-S3`.

## SPI provisional

- `SCK`: `GPIO12`
- `MISO`: `GPIO13`
- `MOSI`: `GPIO11`

## LoRa provisional

- `CS`: `GPIO9`
- `RESET`: `GPIO8`
- `DIO0`: `GPIO14`

## Reserva HMI SPI

- `DISPLAY_CS`: `GPIO10`
- `DISPLAY_RESET`: `GPIO18`
- `DISPLAY_DC`: `GPIO17`

Nota:

- el panel HMI final puede no usar este mismo bus fisico
- esta reserva sirve para no bloquear la arquitectura mientras no haya hardware final

## Touch provisional

- `I2C_SDA`: `GPIO6`
- `I2C_SCL`: `GPIO7`
- `TOUCH_INT`: `GPIO15`
- `TOUCH_RESET`: `GPIO16`

## Reservas heredadas

Las salidas y botones heredados quedan solo como reserva de compatibilidad y no definen la responsabilidad principal del organizador.
