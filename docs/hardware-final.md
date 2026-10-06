# Hardware montado de los nodos de campo

Los tres nodos comparten el mismo cableado fisico y firmware base. `node_id`, nombre y partida son configuracion logica.

- ESP32 DevKit clasico, USB-C, CP2102.
- LCD12864-06D, ST7565R, 128x64, SPI, 3.3 V.
- Ai-Thinker RA-02, SX1278, 433 MHz, SPI, 3.3 V.
- LiPo 3S con buck y rail logico regulado segun `power.md`.
- SPI hardware unico: GPIO18 SCK, GPIO19 MISO, GPIO23 MOSI.
- CS independientes: LCD GPIO15, RA-02 GPIO27. Ver asignacion completa en `pinout.md`.
- Dos grupos de luces GPIO16/17 y dos zumbadores GPIO25/33 gobernados mediante drivers externos.
- Dos pulsadores GPIO32/2 y teclado 4x3 en columnas GPIO13/21/22 y filas GPIO34/35/36/39.

El cableado es referencia fisica actual; quedan pendientes las comprobaciones electricas del perfil de LCD, polaridades, resistencias de filas y niveles durante boot. El constructor seleccionado es `U8X8_ST7565_ERC12864_4W_HW_SPI`, configurable en `include/config/hardware_config.h` mediante `IOP_DISPLAY_PROFILE`.

Las salidas GPIO16/17 siguen las indicaciones logicas de luz de area azul/roja. No hay salidas fisicas separadas para la antigua iluminacion de pulsadores: en estado neutral ambos grupos permanecen apagados.

GPIO12, GPIO1/TX0 y GPIO3/RX0 quedan sin asignacion de campo. GPIO1/3 se usan para Serial/CP2102.

No conectar la LiPo directamente a un pin logico o al RA-02. Comprobar el buck, masa comun y margen del rail 3.3 V antes del primer encendido.
