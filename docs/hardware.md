# Hardware y consideraciones eléctricas

## Lista de componentes previstos

- Maletín tipo Pelican
- Arduino Nano
- 2 LCD 16x2 con módulo I2C
- Módulo LoRa SX1278
- Pulsador iluminado azul 12V
- Pulsador iluminado rojo 12V
- Tira LED azul 12V
- Tira LED roja 12V
- Zumbador 12V

## Observaciones críticas sobre 5V y 12V

### Arduino Nano

La base se ha preparado pensando en Nano ATmega328P como opción inicial. Aun así quedan abiertas estas validaciones:

- alimentación real del maletín
- disipación si se usa `VIN` con 12V
- margen de corriente disponible para periféricos

Recomendación inicial:

- tratar el Nano como lógica a 5V
- no alimentar cargas de 12V desde el propio Nano
- evitar usar el regulador lineal de placa como solución principal para una carga total elevada

### Módulo SX1278

Punto crítico no resuelto en esta base:

- muchos módulos SX1278 trabajan internamente a 3.3V
- no todos toleran señales SPI a 5V
- algunos breakouts incluyen regulación o adaptación de nivel, otros no

Esto debe validarse con el módulo exacto antes de cerrar el hardware. Mientras no se confirme, la compatibilidad directa con Nano 5V debe considerarse una duda abierta.

## Cargas a 12V

Los siguientes elementos deben accionarse mediante etapa de potencia y no directamente desde un pin del microcontrolador:

- luces de los pulsadores
- tiras LED
- zumbador 12V

Opciones razonables:

- MOSFET de canal N de nivel lógico para cargas DC
- transistor BJT si la carga es pequeña y está bien dimensionado
- relé solo si existe una necesidad real de aislamiento o carga no compatible con conmutación electrónica

## Necesidad de etapa de potencia

Para esta base se asume:

- salidas del Nano son señales de control
- cada carga 12V tendrá su propio transistor/MOSFET y, según el caso, resistencia de puerta/base
- si el zumbador es inductivo o existe cualquier carga inductiva, debe añadirse protección adecuada

## Masas y referencia común

Si conviven 5V y 12V:

- debe existir referencia común de GND entre lógica y etapa de potencia
- el reparto de retornos y alimentación debe diseñarse para evitar ruido sobre LCD y LoRa

## Riesgos eléctricos abiertos

- confirmación del módulo LoRa exacto y su tolerancia de nivel lógico
- corriente real de tiras LED y luces de pulsadores
- consumo y tipo del zumbador 12V
- estrategia de alimentación: buck dedicado a 5V frente a uso de `VIN`

## TODO tecnico

- Confirmar si la version concreta del SX1278 usada en prototipo acepta SPI a 5V.
- Dimensionar MOSFETs o transistores segun corriente real de tiras LED, luces de pulsadores y buzzer.
- Definir si la alimentacion del Nano ira por buck a 5V regulados o por otra topologia validada termicamente.
- Revisar desacoplos y distribucion de masa para que LoRa y LCD no sufran ruido de conmutacion.
