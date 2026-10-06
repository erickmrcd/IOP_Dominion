# Pinout fisico de los nodos de campo

Este es el cableado ya montado y la referencia para `node1`, `node2` y `node3`.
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
| Pulsador | BUTTON_1 (azul logico) | 32 |
| Pulsador | BUTTON_2 (rojo logico) | 2 |
| Driver de luz | LIGHT_GROUP_1 (azul logico) | 16 |
| Driver de luz | LIGHT_GROUP_2 (rojo logico) | 17 |
| Driver de zumbador | BUZZER_1 | 25 |
| Driver de zumbador | BUZZER_2 | 33 |
| Teclado 4x3 | C1, C2, C3 | 13, 21, 22 |
| Teclado 4x3 | R1, R2, R3, R4 | 34, 35, 36, 39 |

GPIO12 y GPIO1/TX0 y GPIO3/RX0 no estan asignados a perifericos de campo.
GPIO1/3 sirven al puerto serie USB mediante CP2102 durante el bring-up.
El LCD usa SCK y MOSI; MISO es necesario para el RA-02.

## Limitaciones electricas por comprobar

- GPIO34/35/36/39 son solo entrada y no tienen pull-ups internos. El escaneo implementado requiere una resistencia pull-up externa de cada fila a 3.3 V. Si no estan montadas, las lecturas pueden flotar; el firmware no puede corregirlo.
- GPIO2, GPIO5 y GPIO15 son pines de strapping. Probar el arranque con BUTTON_2 pulsado y suelto, y con LCD conectado. No reasignarlos por software.
- La polaridad y el circuito de cada boton y driver siguen pendientes de medida. Se configuran en `include/config/hardware_config.h`.
- Los GPIO de salida controlan solo senales logicas hacia MOSFET o driver externo; no alimentan cargas de potencia.
