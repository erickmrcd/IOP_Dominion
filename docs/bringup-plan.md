# Primer bring-up del nodo montado

## Actualizacion de mision del nodo 1 (2026-10-16)

Se cargo `node1_mission` en COM9 con hash verificado. Tras reset se observaron
cuatro ubicaciones de 900000 ms, credenciales configuradas y
`[BT] IOP-Dominion-1 READY CONFIG=NVS`. Se conservaron las ubicaciones guardadas
IGLESIA, OFICINA, BUNKER y CENTRO DE MANDO; no se sustituyeron por los tres
defaults del codigo. En los 15 segundos de captura no aparecieron brownouts.

Este perfil mantiene Bluetooth y seleccion USA/ESP. La luz del bando activo
parpadea durante descarga (350 ms por fase), queda fija al completar cada lugar
y se apaga al pausar o entrar en formulario/servicio. Comprobarlo iniciando una
descarga con sus datos NVS; una prueba simulada no certifica la lampara fisica.

La primera compilacion fallo por ausencia del directorio de salida. Se repitio
con `PLATFORMIO_BUILD_DIR=.pio/build-node1-blink`, sin cambiar firmware ni pinout.
La captura posterior registro `ESP P1 DESCARGANDO` en t=88735 con 900000 ms
restantes. El usuario confirma visualmente que la luz del bando que descarga
parpadea. La luz fija al terminar los 15 minutos reales sigue pendiente de observacion.
El monitor quedo cerrado al terminar la captura.
Logs: `.pio/node1-blink-isolated-upload.log`, `.pio/node1-blink-boot.log` y
`.pio/node1-blink-field-test.log`.

## Segundo maletin (ID 2)

Para la placa de reemplazo usar el [instalador multinodo Windows](windows-flasher.md)
con **2 puntos e ID 2**; cargar tambien el primero con **2 puntos e ID 1**.
Prepara Dominio con tickets y sustituye los ajustes NVS anteriores. Validar
puente USB, cableado y arranque estable. Verificar `R2 ON` en N1 y `R1 ON` en N2,
owners remotos, perdida/recuperacion y drenado solo con ambos puntos del mismo
equipo. El monitor del ejecutable registra recepcion y RSSI/SNR; TX local o
radio inicializada no prueban enlace. La prueba fisica sigue pendiente.

Prueba de iluminacion DATA: P1 Oficina `40825557#7971#` en el perfil USB hace
parpadear el grupo azul, con fases de 350 ms. Al completar cada ubicacion queda
fijo. Pausa roja, formulario o servicio lo apagan; reanudar devuelve el parpadeo.
P2 Bunker usa `40835556#3782#` y P3 C. Mando. `40885555#7219#`.
Ver [prueba de luz](second-case.md#prueba-de-luz-durante-descarga).
Comprobar primero senal GPIO16/17 y despues lampara con alimentacion nominal y
driver externo preparados. USB por si solo no valida la carga; buzzer apagado.

Resultado del 2026-10-16: el usuario confirma luz azul encendida durante descarga
de Oficina y apagada al pausar. Serial confirma inicio USA P1, boton azul sin
interrumpir y pausa roja con tiempo conservado. Log:
`.pio/node2-lights-field-test.log`. No se da por realizada la descarga fisica
completa ni la prueba del grupo rojo.

Para comprobar la mision sin iniciar Bluetooth usar `node2_mission_usb`: fuerza
DATA en RAM, fija USA y abre coordenadas. Confirmar `[MISSION] BANDO FIJO USA`
y `[BT] DISABLED`, un solo arranque durante la captura y ausencia de brownouts.
Probar Oficina con `40825557#7971#`, pausa roja y reanudacion con las mismas credenciales.
La ausencia del equipo en Android es esperada en este perfil. NVS no se borra.

Usar `node2_selftest` para diagnostico y despues cargar `node2_mission` para DATA.
Ambos heredan `node2`, mantienen pinout comun e identidad BRAVO. El self-test no
inicia Bluetooth ni al salir con `0`; cargar el perfil operativo para conectar
a `IOP-Dominion-2`. NVS conserva prioridad sobre el modo por defecto.
Seguir [instalacion y checklist](second-case.md), comprobando doce teclas,
colores de botones y LCD en esta unidad. No trasladar las validaciones fisicas
del primer maletin al segundo sin repetirlas.

## Servicio Bluetooth y configuracion guardada

Los perfiles normales inician `IOP-Dominion-<id>` despues del bring-up; Serial
informa `[BT] ... READY CONFIG=DEFAULT` o `CONFIG=NVS`. `node1_selftest` deja
Bluetooth sin iniciar, incluso al salir del autotest. Una configuracion NVS
valida prevalece sobre los defaults del perfil y no conserva progreso de juego.
La validacion con telefono, guardado/reset y coexistencia con LCD/LoRa esta en
[bluetooth-control.md](bluetooth-control.md). La app y su instalacion se describen
en [Dominion Control](../android/DominionControl/README.md).

## Preparacion electrica

Prueba de bancada del 2026-10-10: por decision del usuario R2 pasa a GPIO33 y C3 permanece en GPIO32. BUZZER_2 queda deshabilitado y sin pin asignado para evitar interferencias; desconectar su driver de GPIO33. GPIO2 queda sin uso de campo. C3 usa pull-up interno; R2 no lleva resistencia adicional. Quedan pendientes la validacion de las doce teclas y el recableado de los otros nodos.

Si se detecta tension superior a 3.3 V en teclado, pull-ups o rail logico, desconectar USB y bateria y localizar la fuente antes de seguir. Se notificaron 7 V en el teclado el 2026-10-09; puntos de lectura y posible dano pendientes de comprobar. Cualquier ajuste del buck debe hacerse con su salida separada de la electronica.

1. Verificar cableado frente a `wiring-final.md`, ausencia de cortos y masa comun. Medir 3.3 V del buck con LiPo 3S antes de alimentar el nodo. Confirmar la alimentacion del DevKit, LCD y RA-02.
2. Confirmar cuatro pull-ups externos de 10 kohm a 3.3 V en GPIO34/35 (C1/C2) y GPIO36/39 (pulsadores). C3/GPIO32 usa pull-up interno. Sin esos pull-ups, las entradas correspondientes no tienen resultado fiable.
3. Dejar salidas de potencia desacopladas o usar solo drivers con carga de prueba. Verificar polaridad prevista en `include/config/hardware_config.h`.
4. Conectar antena correcta al RA-02 antes de arrancar firmware normal o habilitar cualquier TX.
5. Ejecutar `pio run -e node1_selftest -t upload` y `pio device monitor -b 115200`. Si el puerto no se detecta, especificar `--upload-port` / `--port`.

## Self-test manual

El entorno `node1_selftest` entra en modo manual y **no inicia el runtime de partida hasta enviar `0` por Serial**. Configurar el monitor para enviar nueva linea. La pantalla muestra `IOP DOMINION`, `NODE 1`, `DISPLAY OK` al iniciar; `DISPLAY OK` significa que el constructor envio la inicializacion, no que exista lectura de confirmacion del LCD. Confirmar visualmente la imagen.

El perfil predeterminado es `3`, `U8X8_ST7565_JLX12864_4W_HW_SPI`. El 2026-10-09 se confirmo texto legible en una unidad alimentada por USB; con el perfil anterior `1` solo se veia la luz de fondo. Repetir la confirmacion visual en los otros nodos y durante las pruebas de radio. No tomar esta observacion como validacion electrica de la alimentacion completa o de las cargas.

Los comandos se validan completos: texto como `7abc` o lineas de mas de tres caracteres se rechazan sin activar salidas. Al salir con `0` no se procesan mas comandos del self-test. Los entornos normales deshabilitan la entrada por botones durante boot; usar `node1_selftest` para diagnostico sin depender de los pulsadores durante reset.

El teclado mantiene las filas GPIO13/33/21/22 en alta impedancia al inicializar y entre escaneos. Activa una sola fila a nivel bajo cada 5 ms y lee las columnas GPIO34/35/32 tras 5 us de asentamiento. C1/C2 usan INPUT y pull-up externo; C3 usa INPUT_PULLUP. Aplica 30 ms de antirrebote por tecla (una vuelta completa tarda 20 ms; las tareas bloqueantes pueden alargarla). Confirmar el orden del keymap y esos tiempos con el montaje real.

Al arrancar, Serial informa de `[1] ESP32 boot`, `[2] SPI bus`, `[3] LCD`, `[11] LoRa init` y lista los comandos. El estado SPI confirma inicializacion local y CS seguros; el estado LoRa comprueba comunicacion con SX1278 durante `LoRa.begin()`.

1. Enviar `1`, `2`, `3` por separado y confirmar logs y LCD legible.
2. Enviar `4`; pulsar y soltar BUTTON_1. Repetir `5` para BUTTON_2. Deben aparecer `PRESSED` y `RELEASED`. GPIO2 queda desconectado. Comprobar tambien el arranque con LCD en GPIO5/15.
3. Enviar `6` y pulsar cada tecla una a una: `1 2 3 / 4 5 6 / 7 8 9 / * 0 #`. Comprobar evento de presion y liberacion. Si aparecen teclas fantasma, revisar pull-ups, cableado y pulsaciones simultaneas.
4. Enviar `7`, `8`, `9` por separado. Cada comando genera un pulso de 150 ms en un solo grupo de luz o BUZZER_1. Enviar `10` muestra BUZZER_2 DISABLED y no activa GPIO33, reservado a R2. Observar o medir cada salida; el firmware no puede verificar la carga fisica y el log `PULSE` no equivale a `OK` electrico.
5. Enviar `11` para ver el estado de inicializacion LoRa. Enviar `12` para escuchar paquetes de otro nodo. El self-test basico no transmite RF. Para TX manual, con antena conectada, agregar `-D IOP_SELF_TEST_ALLOW_RF_TX=1` a `build_flags` de `[env:node1_selftest]` en `platformio.ini`, recompilar, seleccionar `12` y enviar `t`. Un solo comando envia un solo `SELF_TEST_PING`.
6. Enviar `0` para entrar al runtime normal; este puede transmitir heartbeat. Si el objetivo es solo diagnostico, desconectar o resetear antes de enviar `0`.
7. En runtime, probar `*` (azul) y `#` (rojo) individualmente: una pulsacion inicia captura, soltar antes de 8 s cancela y mantener 8 s completa la captura con los defaults actuales. Para neutralizar un punto rival, mantener 8 s, soltar y volver a pulsar para capturar. Verificar que solo cambia el equipo de la tecla elegida; cualquier lectura simultanea no esperada requiere revisar el teclado. Desde neutral, mantener `*` y `#` juntos 1.5 s abre el selector; soltar ambos antes de navegar.

Para nodo 2/3, usar `node2`/`node3` en runtime; comprobar que su cableado coincide con el pinout de la prueba antes de cargar. El selector local sigue disponible en runtime mediante ambos botones en estado neutral. La sincronizacion de configuracion entre radios reales sigue pendiente de validacion.

Para investigar captura intermitente sin volver a self-test, el runtime imprime `[INPUT]` para pulsaciones/liberaciones de teclado y botones, y `[GAME]` para transiciones locales cuando `IOP_ENABLE_SERIAL_LOG=1` e `IOP_LOG_LEVEL>=2`. Abrir el monitor a 115200 baud, mantener `*` 10 s y comprobar que solo hay una pulsacion hasta soltarla, con `NTRL -> BCAP -> SIGN -> BOWN`; repetir con `#` para rojo. Ver `troubleshooting.md` si vuelve a neutral antes de soltar o aparecen otras entradas.

## Comprobacion de pulsadores por USB

La lectura de los contactos de BUTTON_1/GPIO36 y BUTTON_2/GPIO39 se puede comprobar con el ESP32 alimentado por USB y los pull-ups a su rail de 3.3 V. No necesita LiPo 3S. Si los pulsadores incorporan iluminacion, sus terminales y tension nominal deben identificarse por separado; no aplicar 11.1 V a los GPIO ni a 3V3.

1. Con USB y bateria desconectados, identificar contactos normalmente abiertos mediante continuidad: abiertos en reposo y continuidad al pulsar. Usar COM/NO si estan marcados. En el pulsador de la foto cercana del 2026-10-11, el bloque derecho marcado NO es el contacto; el bloque izquierdo X1/X2 corresponde a la lampara. Para aislar la prueba, dejar la lampara y el cable hacia el rele desconectados del pulsador; no aplicar ese mapa a otra unidad sin comprobar sus marcas.
2. Confirmar una resistencia independiente de 10 kohm desde cada GPIO a 3.3 V y el contacto desde ese mismo GPIO a GND del ESP32. Para la prueba por USB, conectar el retorno directamente a GND del ESP32 y dejar la bateria desconectada; un retorno al negativo de bateria sin masa comun con la logica no garantiza una lectura baja al pulsar.
3. Alimentar por USB y medir voltaje continuo entre cada GPIO y GND: aproximadamente 3.3 V suelto y 0 V pulsado.
4. Abrir Serial a 115200 baud con firmware normal. Dejar ambos sueltos durante reset: debe aparecer `BOOT BUTTON_BLUE=0 BUTTON_RED=0`. Pulsar y soltar cada uno por separado; comprobar un par `PRESSED`/`RELEASED` de `BUTTON_BLUE` o `BUTTON_RED` por accion, sin teclas fantasma.
5. Si el reposo es correcto pero no aparecen eventos, verificar primero que se realizaron pulsaciones durante la captura y si el voltaje del GPIO cambia realmente. Una lectura de boot correcta no valida los contactos ni una captura sostenida.

## Perfil de mision del maletin (registro DEMO anterior)

Los pasos DEMO de esta seccion corresponden al firmware anterior. Para el
firmware actual usar las credenciales de campo y el comportamiento de luz
descritos en la seccion del segundo maletin.

2026-10-11: `node1_mission` cargado correctamente en COM9 y verificado por Serial
tras reset: `BOOT BUTTON_BLUE=0 BUTTON_RED=0` y `[MISSION] 3 puntos, 900000 ms por
punto, credenciales DEMO`. Registro en `.pio/mission-boot-validation.log` y carga
en `.pio/mission-upload-validation.log`. Esta comprobacion confirma el arranque;
introduccion de credenciales y descarga completa en hardware siguen pendientes.

Compilar/cargar `node1_mission` (nuevo entorno por defecto). Debe arrancar con
cabecera `DEMO USA` y tres puntos `PEND 15:00`. Probar `1#101#1111#`, pausa con
rojo, `1#202#2222#` y vuelta a `1#101#1111#`: solo un reloj avanza y P1 recupera
su restante. USA/azul solo es interrumpido por rojo; para ESP usar `2#101#1111#`
y comprobar pausa con azul. El boton propio no interrumpe. ESP y USA conservan
progreso separado por posicion. Validar cuenta atras/barra cada cuatro segundos
y paginas de ocho segundos al configurar mas de tres destinos (hasta ocho).
El log muestra `[MISSION]` por cambio de estado, sin registrar credenciales.
Ver la prueba completa en [scripted-mission.md](scripted-mission.md), incluida
terminacion real a los 15 minutos y reset sin persistencia. Estos pasos quedan
pendientes de prueba fisica; tests nativos no confirman LCD ni tiempo real.

En mision mantener ambos botones fisicos 1,5 segundos abre servicio; `*` y `#`
son formulario. El buzzer recibe apagado logico y solo la luz del bando que
descarga se enciende.
Para repetir capturas anteriores cargar `node1`
explicitamente o seleccionar `ESC`. Receptores de mision deben aceptar modo 5.

## Validacion posterior con varios nodos

1. Con antenas conectadas, arrancar dos nodos en runtime y comprobar `HEARTBEAT` y `STATE_SNAPSHOT` recibidos. Apagar uno y observar `Fresh -> Stale -> Offline`.
2. Abrir el selector local manteniendo ambos botones en `NEUTRAL_IDLE` o compilando con `IOP_LOCAL_MODE_SELECTOR_AUTOSTART=1`. Elegir modo y numero de nodos activos; comprobar `MATCH_CONFIG_ANNOUNCE` y la deteccion de `CFG MISMATCH` en otro nodo. La adopcion distribuida completa sigue pendiente.
3. Con tres nodos, probar capturas de dos puntos para un equipo y uno para el otro. En `ESCALATION` debe detectarse la mayoria 2/3. Desconectar un nodo y comprobar que la calidad global degradada detiene el progreso de superioridad.
4. En mapas mayores, validar la deshabilitación progresiva y la pausa del temporizador ante datos remotos degradados. En Rey de la colina, comprobar que solo el primer punto captura y que los observadores reciben su marcador. En Rush, comprobar avance, pausa por pérdida de un nodo y victoria de los dos bandos en rondas distintas.

### Verificacion de firmware/app en directo

Confirmar arranque `[FW] scripted-live-2`, modo DATA y mismo identificador en la
app. Probar seleccion USA/ESP desde Android, introduciendo despues coordenadas y
clave en el teclado. Verificar nombre operativo editable, barra inicial de 14
celdas, cuenta atras alterna y porcentaje; confirmar telemetria de ambos bandos
cada 500 ms. Guardar nombres con descarga pausada y reiniciar para validar NVS.
Desconectar Bluetooth y comprobar aviso de telemetria antigua sin pausar el juego.

### Nombres de posiciones

Con `scripted-live-3`, leer ajustes antiguos y verificar coordenadas/claves
conservadas. Pausar, editar nombres de lugar desde la app y guardar. Comprobar
nombre completo en telemetria, LCD activa y formulario de clave. Reiniciar para
validar persistencia NVS. El resumen abrevia nombres y conserva reloj/barra.
