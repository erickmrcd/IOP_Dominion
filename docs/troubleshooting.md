# Diagnostico del hardware montado

## No arranca el ESP32

Medir rail 3.3 V y corriente al reset. GPIO2/BUTTON_2, GPIO5/LCD_RESET y GPIO15/LCD_CS son sensibles de strapping: comparar el arranque con BUTTON_2 pulsado y suelto. El firmware solo configura estos pines despues del boot; si el circuito externo fija un nivel inadecuado durante reset, hace falta corregir el hardware.

## LCD en blanco o ilegible

Verificar GPIO15 CS, GPIO4 DC, GPIO5 RESET, GPIO18 SCK, GPIO23 MOSI, 3.3 V y masa. El constructor actual es `U8X8_ST7565_ERC12864_4W_HW_SPI`; cambiar `IOP_DISPLAY_PROFILE` en `include/config/hardware_config.h` solo tras prueba fisica. `LCD init OK` en Serial indica envio de comandos, no lectura de estado del LCD.

## Teclado sin teclas o con teclas fantasma

Comprobar columnas GPIO13/21/22 y filas GPIO34/35/36/39. Las filas requieren resistencias pull-up externas a 3.3 V; sus GPIO son solo entrada y no tienen pull-up interno. Verificar el keymap `1 2 3 / 4 5 6 / 7 8 9 / * 0 #` y evitar pulsaciones multiples en la primera prueba. Sin diodos puede haber ghosting.

Las columnas deben quedar en alta impedancia desde `KeypadManager::begin()` y entre lecturas; durante una lectura solo una se conduce a nivel bajo. No deben aparecer tres salidas altas al inicializar. Los tests nativos comprueban esta secuencia con GPIO simulado; verificar los niveles reales en bancada.

## Pulsador sin evento

BUTTON_1 usa GPIO32 y BUTTON_2 GPIO2. `hardware_config.h` define pull mode y polaridad de cada uno, inicialmente pull-up y activo bajo. Medir el nivel en reposo y pulsado antes de cambiarlo. Probar BUTTON_2 durante boot por su condicion de strapping.

## Luz o zumbador no responde

El comando de self-test `7`/`8`/`9`/`10` da un pulso de 150 ms a GPIO16/17/25/33 respectivamente. Medir primero la senal logica. Revisar polaridad individual de cada driver en `hardware_config.h`, masa comun, alimentacion externa y MOSFET/driver. No conectar carga de potencia directamente al ESP32.

Enviar solo el numero y nueva linea; comandos con caracteres adicionales o demasiado largos se rechazan. Las salidas quedan apagadas al seleccionar otro test o salir con `0`.

## LoRa no inicializa o red vacia

Revisar GPIO27 NSS, GPIO14 RESET, GPIO26 DIO0 y SPI GPIO18/19/23. Verificar 3.3 V estable en RA-02, masa y antena apropiada antes de TX. `LoRa init FAIL` indica que SX1278 no respondio durante `LoRa.begin()`. RX se prueba con comando `12`; TX solo con bandera explicita y `t`.

## Conflicto SPI o red degradada

LCD y RA-02 comparten el SPI hardware y tienen CS independientes. `hal/spi_bus` inicializa el bus y deselecciona el otro periferico antes de cada acceso. El refresco LCD y radio se ejecutan en el mismo loop. Si la red queda en `STALE`/`OFFLINE`, revisar alimentacion, antenas, frecuencia de 433 MHz, `node_id`, checksum y temporizadores de heartbeat; si aparece `CFG MISMATCH`, comprobar que todos los nodos usan la misma configuracion de partida. La adopcion de configuracion por radio real aun requiere validacion.

## Un punto local no es jugable al fallar la radio

La captura local depende de botones y temporizadores de `game_logic`, no de mensajes LoRa. Comprobar que los eventos de ambos botones aparecen en self-test y que los tiempos de captura/neutralizacion coinciden con `include/config/node_config.h`. La degradacion de red debe reflejarse en UI sin controlar el estado local.

## Nodo remoto `UNKNOWN`, `STALE` u `OFFLINE`

`UNKNOWN` indica que aun no llego un paquete valido. Verificar `node_id` distinto, version de protocolo, checksum y transmision del otro nodo. `STALE` conserva el ultimo estado conocido pero sin trafico fresco; `OFFLINE` supera el timeout. Revisar `heartbeat_interval_ms`, `remote_stale_threshold_ms`, `remote_timeout_ms`, antenas y alimentacion.

## `CFG MISMATCH`

Verificar el mismo modo, `active_node_count` y revision de configuracion en todos los nodos, incluido cualquier nodo de organizacion conectado. El firmware detecta la discrepancia, pero aun no reconcilia automaticamente la partida.
