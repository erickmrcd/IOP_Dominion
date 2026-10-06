# Cableado y comprobacion en bancada

El nodo ya esta montado. Antes de energizar, contrastar continuidad y ausencia de cortos con `pinout.md` y el esquema de abajo.

| Bloque | Conexion ESP32 |
|---|---|
| LCD | GPIO15 CS, GPIO4 DC, GPIO5 RESET |
| SPI comun | GPIO18 SCK, GPIO19 MISO, GPIO23 MOSI |
| RA-02 | GPIO14 RESET, GPIO27 NSS/CS, GPIO26 DIO0 |
| Botones | GPIO32 BUTTON_1, GPIO2 BUTTON_2 |
| Luces | GPIO16 GROUP_1, GPIO17 GROUP_2 |
| Zumbadores | GPIO25 BUZZER_1, GPIO33 BUZZER_2 |
| Teclado columnas | GPIO13 C1, GPIO21 C2, GPIO22 C3 |
| Teclado filas | GPIO34 R1, GPIO35 R2, GPIO36 R3, GPIO39 R4 |

GPIO12, GPIO1/TX0 y GPIO3/RX0 no estan asignados a cargas; TX0/RX0 se usan por el CP2102.

1. Medir salida del buck desde LiPo 3S sin conectar el nodo: 3.3 V estable, polaridad correcta. Medir tambien con el nodo alimentado; no asumir que el DevKit o RA-02 toleran la LiPo directa.
2. Confirmar masa comun y 3.3 V en LCD y RA-02. Conectar antena de 433 MHz apropiada antes de cualquier transmision, incluida la del runtime normal.
3. Confirmar que R1-R4 tienen pull-ups externos a 3.3 V. GPIO34/35/36/39 son solo entrada y `INPUT_PULLUP` no funciona en ellos. Si faltan resistencias, detener la validacion del teclado hasta corregir el circuito.
4. Confirmar que las cargas de luz y zumbador reciben potencia por MOSFET/driver externo y que GPIO16/17/25/33 solo llevan senal logica.
5. Grabar `node1_selftest`, abrir Serial a 115200 y seguir `bringup-plan.md`. Probar GPIO2/BUTTON_2 pulsado y suelto durante reset; registrar si altera el arranque.
