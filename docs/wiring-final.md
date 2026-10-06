# Cableado fisico de referencia

Los tres nodos de juego tienen estas conexiones identicas. No modificar asignaciones sin decision de hardware y revision de `include/config/pinout_config.h` y `docs/pinout.md`.

| Bloque | Conexiones |
|---|---|
| LCD12864-06D | GPIO15 CS, GPIO4 DC/RS, GPIO5 RESET, GPIO18 SCK, GPIO23 MOSI |
| SPI compartido | GPIO18 SCK, GPIO19 MISO, GPIO23 MOSI |
| RA-02 | GPIO14 RESET, GPIO27 NSS/CS, GPIO26 DIO0, GPIO18 SCK, GPIO19 MISO, GPIO23 MOSI |
| Pulsadores | GPIO32 BUTTON_1, GPIO2 BUTTON_2 |
| Luces | GPIO16 LIGHT_GROUP_1, GPIO17 LIGHT_GROUP_2 |
| Zumbadores | GPIO25 BUZZER_1, GPIO33 BUZZER_2 |
| Teclado 4x3 | GPIO13 C1, GPIO21 C2, GPIO22 C3; GPIO34 R1, GPIO35 R2, GPIO36 R3, GPIO39 R4 |

GPIO12, GPIO1/TX0 y GPIO3/RX0 quedan libres de asignacion de campo. GPIO1/3 forman el enlace Serial/CP2102.

LCD y RA-02 usan 3.3 V y masa comun. Un buck adecuado deriva la alimentacion logica desde LiPo 3S. El RA-02 precisa rail estable y antena de 433 MHz antes de TX. El LCD no usa MISO.

Las filas del teclado necesitan pull-ups externos a 3.3 V porque GPIO34/35/36/39 carecen de ellos. Todas las columnas quedan en alta impedancia desde la inicializacion y entre lecturas; solo la columna seleccionada se conduce a nivel bajo durante su lectura. Sin diodos en el teclado, las pulsaciones simultaneas pueden producir ghosting; validar teclas individuales primero.

GPIO2, GPIO5 y GPIO15 influyen en el arranque del ESP32. En particular, probar reset con BUTTON_2 pulsado. Los drivers de luz y zumbador deben mantener las cargas fuera del GPIO. Comprobar polaridad de cada driver antes de conectar cargas definitivas.
