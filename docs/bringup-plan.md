# Primer bring-up del nodo montado

## Preparacion

1. Verificar cableado frente a `wiring-final.md`, ausencia de cortos y masa comun. Medir 3.3 V del buck con LiPo 3S antes de alimentar el nodo. Confirmar la alimentacion del DevKit, LCD y RA-02.
2. Confirmar pull-up externo en cada fila GPIO34/35/36/39. Sin ellos, la prueba de teclado no tiene resultado fiable.
3. Dejar salidas de potencia desacopladas o usar solo drivers con carga de prueba. Verificar polaridad prevista en `include/config/hardware_config.h`.
4. Conectar antena correcta al RA-02 antes de arrancar firmware normal o habilitar cualquier TX.
5. Ejecutar `pio run -e node1_selftest -t upload` y `pio device monitor -b 115200`. Si el puerto no se detecta, especificar `--upload-port` / `--port`.

## Self-test manual

El entorno `node1_selftest` entra en modo manual y **no inicia el runtime de partida hasta enviar `0` por Serial**. Configurar el monitor para enviar nueva linea. La pantalla muestra `IOP DOMINION`, `NODE 1`, `DISPLAY OK` al iniciar; `DISPLAY OK` significa que el constructor envio la inicializacion, no que exista lectura de confirmacion del LCD. Confirmar visualmente la imagen.

Los comandos se validan completos: texto como `7abc` o lineas de mas de tres caracteres se rechazan sin activar salidas. Al salir con `0` no se procesan mas comandos del self-test. Los entornos normales deshabilitan la entrada por botones durante boot; usar `node1_selftest` para diagnostico sin depender de BUTTON_2/GPIO2 durante reset.

El teclado mantiene todas las columnas como entradas sin pull interno al inicializar y entre escaneos. Activa una sola columna a nivel bajo cada 5 ms, lee filas tras 5 us de asentamiento y aplica 30 ms de antirrebote por tecla (una vuelta completa tarda 15 ms). Confirmar el orden del keymap y esos tiempos con el montaje real.

Al arrancar, Serial informa de `[1] ESP32 boot`, `[2] SPI bus`, `[3] LCD`, `[11] LoRa init` y lista los comandos. El estado SPI confirma inicializacion local y CS seguros; el estado LoRa comprueba comunicacion con SX1278 durante `LoRa.begin()`.

1. Enviar `1`, `2`, `3` por separado y confirmar logs y LCD legible.
2. Enviar `4`; pulsar y soltar BUTTON_1. Repetir `5` para BUTTON_2. Deben aparecer `PRESSED` y `RELEASED`. Reiniciar con BUTTON_2 pulsado y suelto para detectar problemas de strapping en GPIO2; comprobar tambien LCD en GPIO5/15.
3. Enviar `6` y pulsar cada tecla una a una: `1 2 3 / 4 5 6 / 7 8 9 / * 0 #`. Comprobar evento de presion y liberacion. Si aparecen teclas fantasma, revisar pull-ups, cableado y pulsaciones simultaneas.
4. Enviar `7`, `8`, `9`, `10` por separado. Cada comando genera un pulso de 150 ms en un solo grupo de luz o zumbador. Observar o medir cada salida; el firmware no puede verificar la carga fisica y el log `PULSE` no equivale a `OK` electrico.
5. Enviar `11` para ver el estado de inicializacion LoRa. Enviar `12` para escuchar paquetes de otro nodo. El self-test basico no transmite RF. Para TX manual, con antena conectada, agregar `-D IOP_SELF_TEST_ALLOW_RF_TX=1` a `build_flags` de `[env:node1_selftest]` en `platformio.ini`, recompilar, seleccionar `12` y enviar `t`. Un solo comando envia un solo `SELF_TEST_PING`.
6. Enviar `0` para entrar al runtime normal; este puede transmitir heartbeat. Si el objetivo es solo diagnostico, desconectar o resetear antes de enviar `0`.

Para nodo 2/3, usar `node2`/`node3` en runtime; el cableado es identico. El selector local sigue disponible en runtime mediante ambos botones en estado neutral. La sincronizacion de configuracion entre radios reales sigue pendiente de validacion.

## Validacion posterior con varios nodos

1. Con antenas conectadas, arrancar dos nodos en runtime y comprobar `HEARTBEAT` y `STATE_SNAPSHOT` recibidos. Apagar uno y observar `Fresh -> Stale -> Offline`.
2. Abrir el selector local manteniendo ambos botones en `NEUTRAL_IDLE` o compilando con `IOP_LOCAL_MODE_SELECTOR_AUTOSTART=1`. Elegir modo y numero de nodos activos; comprobar `MATCH_CONFIG_ANNOUNCE` y la deteccion de `CFG MISMATCH` en otro nodo. La adopcion distribuida completa sigue pendiente.
3. Con tres nodos, probar capturas de dos puntos para un equipo y uno para el otro. En `ESCALATION` debe detectarse la mayoria 2/3. Desconectar un nodo y comprobar que la calidad global degradada detiene el progreso de superioridad.
4. En mapas mayores, validar la deshabilitacion progresiva y la pausa del temporizador ante datos remotos degradados. `KING_OF_THE_HILL` y `RUSH_OR_SECTOR` siguen siendo modos parciales.

## Extensión BLE de game-nodes-ble

App inicializa NimBLE después del bring-up de placa. El self-test incluye comando Serial `13`: stack, advertising inicial comprobado, nombre GAP/scan response y perfil GATT. Ninguna comprobación requiere móvil conectado; si BLE está deshabilitado indica DISABLED. Con conexión activa advertising puede detenerse normalmente; Diagnostics separa estado actual de verificación inicial.

RUN_SELF_TEST por BLE sólo se permite en sesión física de servicio y arranca el mismo menú interactivo, sin activar cargas automáticamente. Serial `0` devuelve al selector conservando configuración cuando se invocó desde allí. Pruebas completas móvil/ESP32: [ble-bringup.md](ble-bringup.md).
