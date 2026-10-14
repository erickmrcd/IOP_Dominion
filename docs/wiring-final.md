# Cableado fisico de referencia

Guía de montaje del 2026-10-12 para preparar los demás nodos, sin cambiar este pinout: [wiring-node-assembly.md](wiring-node-assembly.md). Incluye [PDF imprimible de dos láminas](diagrams/node-wiring-2026-10-12.pdf), distribución desde LiPo 3S, cuatro pull-ups de 10 kΩ, contactos NO y separación de las lámparas X. El buck todavía debe instalarse/identificarse y medirse; la alimentación e interfaz de los relés y las tensiones de las cargas siguen pendientes de confirmar.

Prueba de bancada del 2026-10-10: por decision del usuario R2 pasa a GPIO33 y C3 permanece en GPIO32. BUZZER_2 queda deshabilitado y sin pin asignado para evitar interferencias; desconectar su driver de GPIO33. GPIO2 queda sin uso de campo. C3 usa pull-up interno; R2 no lleva resistencia adicional. Quedan pendientes la validacion de las doce teclas y el recableado de los otros nodos.

Base contrastada con el esquema del usuario el 2026-10-09, con el intercambio C3/R2 de la prueba del 2026-10-10 indicado arriba.
El firmware compartido usa estas conexiones; falta confirmar el montaje de los otros nodos. No modificar asignaciones sin decision de hardware y revision de `include/config/pinout_config.h` y `docs/pinout.md`.

| Bloque | Conexiones |
|---|---|
| LCD12864-06D | GPIO15 CS, GPIO4 DC/RS, GPIO5 RESET, GPIO18 SCK, GPIO23 MOSI |
| SPI compartido | GPIO18 SCK, GPIO19 MISO, GPIO23 MOSI |
| RA-02 | GPIO14 RESET, GPIO27 NSS/CS, GPIO26 DIO0, GPIO18 SCK, GPIO19 MISO, GPIO23 MOSI |
| Pulsadores | GPIO36/VP BUTTON_1, GPIO39/VN BUTTON_2 |
| Luces | GPIO16 LIGHT_GROUP_1, GPIO17 LIGHT_GROUP_2 |
| Zumbadores | GPIO25 BUZZER_1; BUZZER_2 deshabilitado, driver desconectado |
| Teclado 4x3 | GPIO34 C1, GPIO35 C2, GPIO32 C3; GPIO13 R1, GPIO33 R2, GPIO21 R3, GPIO22 R4 |

GPIO2, GPIO12, GPIO1/TX0 y GPIO3/RX0 quedan libres de asignacion de campo. GPIO1/3 forman el enlace Serial/CP2102.

LCD y RA-02 usan 3.3 V y masa comun. Un buck adecuado deriva la alimentacion logica desde LiPo 3S. El RA-02 precisa rail estable y antena de 433 MHz antes de TX. El LCD no usa MISO.

C1/GPIO34 y C2/GPIO35 necesitan sendos pull-ups externos de 10 kohm a 3.3 V. BUTTON_1/GPIO36 y BUTTON_2/GPIO39 necesitan otros dos pull-ups de 10 kohm a 3.3 V y contactos a GND al pulsar. Estos cuatro GPIO carecen de pull interno. C3/GPIO32 usa pull-up interno; puede anadirse uno externo de 10 kohm a 3.3 V. Las filas quedan en alta impedancia desde la inicializacion y entre lecturas; solo la fila seleccionada se conduce a nivel bajo durante su lectura. Las resistencias son derivaciones hacia 3.3 V; el teclado sigue conectado directamente a sus GPIO. Sin diodos en el teclado, las pulsaciones simultaneas pueden producir ghosting; validar teclas individuales primero.

GPIO2, GPIO5 y GPIO15 influyen en el arranque del ESP32. GPIO2 queda sin conexion de campo. Probar reset con LCD conectado. Los drivers de luz y zumbador deben mantener las cargas fuera del GPIO. Comprobar polaridad de cada driver antes de conectar cargas definitivas.
