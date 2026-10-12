# Cableado y comprobacion en bancada

Prueba de bancada del 2026-10-10: por decision del usuario R2 pasa a GPIO33 y C3 permanece en GPIO32. BUZZER_2 queda deshabilitado y sin pin asignado para evitar interferencias; desconectar su driver de GPIO33. GPIO2 queda sin uso de campo. C3 usa pull-up interno; R2 no lleva resistencia adicional. Quedan pendientes la validacion de las doce teclas y el recableado de los otros nodos.

Base contrastada con el esquema del usuario el 2026-10-09, con el intercambio C3/R2 de la prueba del 2026-10-10 indicado arriba.
El nodo ya esta montado. Antes de energizar, contrastar continuidad y ausencia de cortos con `pinout.md` y el esquema de abajo.

Resultado de la prueba anterior con R2/GPIO2: con firmware coincidente cargado en COM9 no aparecieron teclas falsas durante los ocho segundos observados tras reset, y 6 produjo eventos individuales. El usuario confirmo pulsaciones separadas de 4 y 5 que generaron eventos de toda C1 y C2 respectivamente. La prueba sigue sin validar: medir pull-ups y niveles de esas columnas y comprobar el comportamiento de R2/GPIO2 en alta impedancia; ver `troubleshooting.md`.

Resultado con R2/GPIO33 y BUZZER_2 desconectado: `node1` cargado en COM9 con hash verificado; sin eventos KEY durante los ocho segundos observados tras reset. En 45 s se registraron tres pulsaciones y liberaciones individuales de 4, 5 y 6, sin teclas falsas. Pendientes las otras nueve teclas y las medidas electricas; los pulsadores siguen indicando estado activo al arrancar.

Actualizacion de pulsadores del 2026-10-11: una captura posterior mostro ambos sueltos al arrancar (`BUTTON_BLUE=0 BUTTON_RED=0`). La foto cercana identifico GPIO36 conectado al bloque de lampara X1/X2 en vez del contacto NO; se indico usar NO entre GPIO36 y GND del ESP32, con pull-up de 10 kohm a 3V3. El usuario confirma que el azul ya funciona. La captura posterior registro una pulsacion y liberacion de `BUTTON_RED`, y `NTRL -> RCAP -> SIGN -> ROWN` con 8008 ms de mantenimiento al entrar en SIGN; confirma captura completa del control rojo. Pendientes registro y captura sostenida del azul, correspondencia de colores fisicos y medidas electricas; ver `troubleshooting.md`. Log: `.pio/buttons-corrected-wiring-2026-10-11.log`.

| Bloque | Conexion ESP32 |
|---|---|
| LCD | GPIO15 CS, GPIO4 DC, GPIO5 RESET |
| SPI comun | GPIO18 SCK, GPIO19 MISO, GPIO23 MOSI |
| RA-02 | GPIO14 RESET, GPIO27 NSS/CS, GPIO26 DIO0 |
| Botones | GPIO36/VP BUTTON_1, GPIO39/VN BUTTON_2 |
| Luces | GPIO16 GROUP_1, GPIO17 GROUP_2 |
| Zumbadores | GPIO25 BUZZER_1; BUZZER_2 deshabilitado, driver desconectado |
| Teclado columnas | GPIO34 C1, GPIO35 C2, GPIO32 C3 |
| Teclado filas | GPIO13 R1, GPIO33 R2, GPIO21 R3, GPIO22 R4 |

GPIO2, GPIO12, GPIO1/TX0 y GPIO3/RX0 no estan asignados a cargas; TX0/RX0 se usan por el CP2102.

1. Medir salida del buck desde LiPo 3S sin conectar el nodo: 3.3 V estable, polaridad correcta. Medir tambien con el nodo alimentado; no asumir que el DevKit o RA-02 toleran la LiPo directa.
2. Confirmar masa comun y 3.3 V en LCD y RA-02. Conectar antena de 433 MHz apropiada antes de cualquier transmision, incluida la del runtime normal.
3. Confirmar cuatro pull-ups externos de 10 kohm a 3.3 V: GPIO34/35 para C1/C2 y GPIO36/39 para BUTTON_1/2. Son solo entrada y `INPUT_PULLUP` no funciona en ellos. GPIO32/C3 usa pull-up interno. Si faltan resistencias, detener la validacion de esas entradas hasta corregir el circuito.
4. Confirmar que las cargas de luz y zumbador reciben potencia por MOSFET/driver externo y que GPIO16/17/25 solo llevan senal logica. GPIO33 queda reservado a R2; el driver de BUZZER_2 debe estar desconectado.
5. Grabar `node1_selftest`, abrir Serial a 115200 y seguir `bringup-plan.md`. Probar las doce teclas, especialmente 4/5/6 en R2/GPIO33; repetir reset con teclas pulsadas y sueltas.
