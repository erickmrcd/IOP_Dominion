# Pinout fisico de los nodos de campo

Prueba de bancada del 2026-10-10: por decision del usuario R2 pasa a GPIO33 y C3 permanece en GPIO32. BUZZER_2 queda deshabilitado y sin pin asignado para evitar interferencias; desconectar su driver de GPIO33. GPIO2 queda sin uso de campo. C3 usa pull-up interno; R2 no lleva resistencia adicional. Quedan pendientes la validacion de las doce teclas y el recableado de los otros nodos.

Base contrastada con el esquema del usuario el 2026-10-09, con el intercambio C3/R2 de la prueba del 2026-10-10 indicado arriba.
La tabla refleja el cableado de la prueba actual; contrastarlo en cada nodo antes de cargar firmware.
La fuente de verdad del firmware es `include/config/pinout_config.h`.
Cualquier cambio requiere decision explicita de hardware y actualizacion de ambos documentos de cableado.

| Componente | Senal | GPIO |
|---|---|---:|
| LCD12864-06D / ST7565R | CS | 15 |
| LCD12864-06D / ST7565R | DC / RS | 4 |
| LCD12864-06D / ST7565R | RESET | 5 |
| SPI compartido | SCK | 18 |
| SPI compartido | MISO | 19 |
| SPI compartido | MOSI | 23 |
| RA-02 / SX1278 | RESET | 14 |
| RA-02 / SX1278 | NSS / CS | 27 |
| RA-02 / SX1278 | DIO0 | 26 |
| Pulsador | BUTTON_1 (azul logico) | 36 (VP) |
| Pulsador | BUTTON_2 (rojo logico) | 39 (VN) |
| Driver de luz | LIGHT_GROUP_1 (azul logico) | 16 |
| Driver de luz | LIGHT_GROUP_2 (rojo logico) | 17 |
| Driver de zumbador | BUZZER_1 | 25 |
| Driver de zumbador | BUZZER_2 (deshabilitado) | Sin pin; desconectado |
| Teclado 4x3 | C1, C2, C3 | 34, 35, 32 |
| Teclado 4x3 | R1, R2, R3, R4 | 13, 33, 21, 22 |

GPIO2, GPIO12 y GPIO1/TX0 y GPIO3/RX0 no estan asignados a perifericos de campo.
GPIO1/3 sirven al puerto serie USB mediante CP2102 durante el bring-up.
El LCD usa SCK y MOSI; MISO es necesario para el RA-02.

## Limitaciones electricas por comprobar

- GPIO34/35 (C1/C2) y GPIO36/39 (BUTTON_1/2) son solo entrada y no tienen pull-ups internos. Cada uno requiere una resistencia pull-up externa de 10 kohm a 3.3 V. C3/GPIO32 usa INPUT_PULLUP. Se escanean las filas GPIO13/33/21/22: una sola salida baja durante lectura y las demas en alta impedancia. Los pulsadores conectan su GPIO a GND al pulsarlos.
- GPIO2, GPIO5 y GPIO15 son pines de strapping. GPIO2 queda sin conexion de campo; probar el arranque con LCD conectado. No reasignarlos por software.
- La polaridad y el circuito de cada boton y driver siguen pendientes de medida. Se configuran en `include/config/hardware_config.h`.
- Los GPIO de salida controlan solo senales logicas hacia MOSFET o driver externo; no alimentan cargas de potencia.
