# Tests

La base queda preparada para `pio test`, pero todavia no incluye una bateria completa de pruebas automatizadas.

Prioridades de test recomendadas:

- transiciones de la maquina de estados
- scheduler y ticks de heartbeat
- decremento de tokens
- checksum y validacion de paquetes LoRa
- render sobrio de UI sobre rejilla 16x8

Validaciones fisicas aparte de los tests:

- perfil real del LCD12864-06D
- coexistencia del SPI compartido
- adaptacion de nivel 5V -> 3.3V
- etapa MOSFET de 12V
