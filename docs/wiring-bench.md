# Wiring Bench

## Objetivo

Cableado minimo y seguro para validar por fases el nodo antes del montaje final.

## Orden recomendado

### Paso 1: ESP32 solo

- para primer encendido serio, validar antes el buck de 3.3V alimentado desde la LiPo 3S
- no conectar la LiPo 3S directamente al ESP32 sin validacion
- alimentar ESP32 por USB-C o por rail 3.3V ya validado segun la fase de prueba
- abrir monitor serie
- no conectar aun salidas de 12V ni drivers finales

### Paso 2: pantalla

- `3V3` del regulador/rail estable a la LCD
- `GND` comun
- `SCK`, `MOSI`, `CS_DISPLAY`, `RST_DISPLAY`, `A0_DC_DISPLAY`
- `MISO` no suele ser necesario en la pantalla, pero el bus comun debe quedar definido

### Paso 3: botones

- un terminal del pulsador a GPIO asignado
- otro terminal a `GND`
- usar pull-up interno del ESP32

### Paso 4: LoRa RA-02

- `3V3` dedicado o rail 3.3V con margen real
- `GND` comun
- `SCK`, `MISO`, `MOSI`, `CS_LORA`, `RST_LORA`, `DIO0_LORA`
- antena conectada antes de pruebas serias de TX

### Paso 5: salidas basicas

- para bancada inicial, usar solo LED indicador o driver de prueba
- no conectar todavia la etapa final de 12V

## Que no conectar todavia

- tiras LED definitivas
- iluminacion final de pulsadores
- cargas inductivas o etapas de potencia sin driver validado
- varias fuentes sin masa comun confirmada

## Criterio de exito por bancada

- pantalla arranca sin corromper el bus
- botones registran press/release
- RA-02 inicializa sin colgar el display
- self-test recorre fases locales sin reinicios espurios
