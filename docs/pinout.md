# Pinout

## Estado

El pinout siguiente es provisional pero operativo como base de integracion. Debe validarse en bancada con el DevKit y el lote real de modulos antes de declararlo definitivo.

## SPI compartido

| Senal | GPIO ESP32 | Uso |
|---|---:|---|
| `SCK` | 18 | bus SPI comun |
| `MISO` | 19 | bus SPI comun |
| `MOSI` | 23 | bus SPI comun |
| `CS_DISPLAY` | 13 | chip select pantalla |
| `RST_DISPLAY` | 16 | reset pantalla |
| `A0_DC_DISPLAY` | 17 | comando/dato pantalla |
| `CS_LORA` | 14 | chip select RA-02 |
| `RST_LORA` | 27 | reset RA-02 |
| `DIO0_LORA` | 26 | IRQ/payload done RA-02 |

## Entradas

| Senal | GPIO ESP32 | Nota |
|---|---:|---|
| `BUTTON_BLUE` | 32 | con pull-up interno, activo a nivel bajo |
| `BUTTON_RED` | 33 | con pull-up interno, activo a nivel bajo |

## Salidas basicas

| Senal | GPIO ESP32 | Nota |
|---|---:|---|
| `OUTPUT_LED_BLUE` | 21 | LED de estado azul |
| `OUTPUT_LED_RED` | 22 | LED de estado rojo |
| `OUTPUT_BUZZER` | 25 | control de buzzer/driver |

## Salidas reservadas

| Senal | GPIO ESP32 | Uso previsto |
|---|---:|---|
| reserva azul pulsador | 4 | iluminacion de pulsador azul |
| reserva roja pulsador | 2 | iluminacion de pulsador roja |
| reserva azul area | 5 | tira/area azul |
| reserva roja area | 15 | tira/area roja |

## Advertencias ESP32

- `GPIO2`, `GPIO5` y `GPIO15` participan en strapping: validar comportamiento al arranque antes de cablear la etapa final.
- evitar conectar cargas que puedan forzar nivel durante boot en los pines reservados.
- no usar `GPIO34-39` para botones si se espera `pull-up` interno.

## Criterio de cambio

Si cambia cualquier pin:

1. actualizar `include/config/pinout_config.h`
2. actualizar este documento
3. revisar `wiring-bench.md` y `wiring-final.md`
