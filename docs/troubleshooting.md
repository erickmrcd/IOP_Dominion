# Troubleshooting

## La pantalla no inicializa

Comprobar:

- `3V3` real en la LCD
- `CS_DISPLAY`, `RST_DISPLAY` y `A0_DC_DISPLAY`
- perfil de U8g2 usado en `DisplayManager`
- masa comun

Sintoma tipico:

- LoRa funciona pero la pantalla queda en blanco o con basura

## LoRa no responde

Comprobar:

- `3V3` estable durante TX
- `CS_LORA`, `RST_LORA`, `DIO0_LORA`
- antena conectada
- frecuencia y `sync word` iguales en ambos nodos

## Conflicto SPI

Sintomas:

- la pantalla falla al iniciar LoRa
- LoRa deja de transmitir tras refrescos de pantalla

Comprobar:

- que todo acceso al bus pase por `hal/spi_bus`
- `CS` de display y LoRa en alto cuando no se usan
- que no existan llamadas a SPI fuera de los wrappers

## Pines mal asignados

Comprobar:

- `include/config/pinout_config.h`
- cableado real frente a `docs/pinout.md`
- especial cuidado con GPIO2, GPIO5 y GPIO15

## Alimentacion inestable

Sintomas:

- reset del ESP32 al transmitir
- corrupcion en pantalla al arrancar LoRa
- no arranca tras conectar la LiPo 3S

Comprobar:

- salida real del buck converter
- polaridad
- regulador 3.3V
- masa comun
- caida de tension en cableado
