# Hardware montado de los nodos de campo

Los tres nodos comparten el mismo cableado fisico y firmware base. `node_id`, nombre y partida son configuracion logica.

- ESP32 DevKit clasico, USB-C, CP2102.
- LCD12864-06D, ST7565R, 128x64, SPI, 3.3 V.
- Ai-Thinker RA-02, SX1278, 433 MHz, SPI, 3.3 V.
- LiPo 3S con buck y rail logico regulado segun `power.md`.
- SPI hardware unico: GPIO18 SCK, GPIO19 MISO, GPIO23 MOSI.
- CS independientes: LCD GPIO15, RA-02 GPIO27. Ver asignacion completa en `pinout.md`.
- Dos grupos de luces GPIO16/17 y BUZZER_1/GPIO25 gobernados mediante drivers externos. BUZZER_2 conserva el hardware pero queda desconectado y deshabilitado en firmware para liberar GPIO33/R2.
- Dos pulsadores GPIO36/39 y teclado 4x3 en columnas GPIO34/35/32 y filas GPIO13/33/21/22, con C3/GPIO32 y R2/GPIO33 decididos por el usuario el 2026-10-10 para prueba de bancada pendiente de validacion.

El cableado es referencia fisica actual; quedan pendientes las comprobaciones electricas, polaridades, resistencias de columnas y pulsadores y niveles durante boot. El constructor seleccionado es `U8X8_ST7565_JLX12864_4W_HW_SPI` (perfil `3`), configurable en `include/config/hardware_config.h` mediante `IOP_DISPLAY_PROFILE`. El 2026-10-09 se confirmo texto legible en una unidad LCD12864-06D alimentada por USB. Falta comprobar las otras unidades y la estabilidad durante TX real.

Las salidas GPIO16/17 siguen las indicaciones logicas de luz de area azul/roja. No hay salidas fisicas separadas para la antigua iluminacion de pulsadores: en estado neutral ambos grupos permanecen apagados.

El 2026-10-11 el usuario aclaro que los modulos de rele del montaje controlan las luces y el buzzer. Son la etapa externa de salida; los contactos NO de los pulsadores se leen directamente en GPIO36/39 con pull-ups a 3.3 V y retorno a GND del ESP32. La foto muestra reles SRD-12VDC-SL-C con bobina nominal de 12 V. Quedan pendientes el circuito completo de cada modulo, su alimentacion de control y compatibilidad de IN con 3.3 V, su polaridad y las cargas; no asumir que VCC o IN admiten 12 V por la referencia de la bobina.

GPIO2, GPIO12, GPIO1/TX0 y GPIO3/RX0 quedan sin asignacion de campo. GPIO1/3 se usan para Serial/CP2102.

No conectar la LiPo directamente a un pin logico o al RA-02. Comprobar el buck, masa comun y margen del rail 3.3 V antes del primer encendido.
