# Diagnostico del hardware montado

## Segundo maletin

Con el [flasheador autonomo Windows](windows-flasher.md), si no aparece COM,
comprobar cable de datos y controlador del puente USB de la placa nueva. Si
queda en Connecting, mantener BOOT, pulsar y soltar EN/RESET y soltar BOOT al
empezar la escritura. Cerrar cualquier monitor que ocupe el puerto. Guardar
registro para revisar fallos; una carga completada no valida alimentacion,
LCD, teclado ni Bluetooth fisicos. El paquete multinodo usa `field_dominion`,
ID 2 y 2 puntos para la prueba actual. Debe mostrar CONQ e `IOP-Dominion-2`.
Si aparece SIN IDENTIDAD, reinstalar con ID/total validos: el perfil no transmite
sin provision. Para ambos sentidos hacen falta RX recientes de N1 y de N2;
usar el monitor de ambos COM o revisar ambas LCD. Parar monitores antes de cargar.

Con `node2_mission_usb`, Bluetooth esta desactivado por compilacion: `[BT] DISABLED`
es el resultado esperado y el equipo no aparece en Android. La mision arranca
con USA fijo; escribir coordenadas/clave directamente (`40825557#7971#` para Oficina).
`node2_mission` recupera Bluetooth y el selector USA/ESP. El perfil sin Bluetooth
mantiene el detector de brownout y no demuestra por si solo que la alimentacion
o la radio externa esten validadas.

Prueba del 2026-10-16: el usuario comunica 3.25 V con LCD desconectado. Tras
instalar `node2_mission_usb` con hash verificado, la captura de 30 segundos muestra
un solo arranque, USA fijo, Bluetooth DISABLED y cero brownouts. Con Bluetooth
activo la captura previa registraba 11 brownouts en 20 segundos. Esto confirma
el arranque estable observado del perfil sin Bluetooth; la medida de multimetro
no caracteriza los transitorios ni identifica la causa electrica concreta.
Registro: `.pio/node2-usb-boot.log`.

Usar `node2_selftest` para diagnostico y `node2_mission` para DATA. Si aparece
`IOP-Dominion-1`, revisar el entorno seleccionado: el default sigue siendo el
primer maletin. El segundo anuncia `IOP-Dominion-2`; self-test no inicia Bluetooth,
tampoco al salir con `0`. Una configuracion NVS valida prevalece sobre el perfil.
Consultar [carga y pruebas del segundo maletin](second-case.md), incluida la
comprobacion de R2/GPIO33 y driver de BUZZER_2 desconectado. El montaje de una
segunda unidad no implica que LCD, entradas o radio esten validados fisicamente.

## Reinicios por brownout en el segundo maletin

El 2026-10-16 se cargo `node2_mission` en COM9 con hash verificado. El arranque
confirmo `scripted-live-3` y tres destinos DEMO de 900000 ms, pero registro
reinicios repetidos con `Brownout detector was triggered`, sin anuncio Bluetooth
READY. Esto indica deteccion de baja tension; falta medir el rail para determinar
la causa concreta. Probar cable USB de datos conocido y conexion directa al PC,
con bateria/cargas desconectadas, y revisar alimentacion de 3.3 V y masa. No
deshabilitar la proteccion ni cambiar GPIO para ocultar el fallo.

El mismo registro muestra `BOOT BUTTON_BLUE=1 BUTTON_RED=1`: confirmar controles
sueltos y comprobar contactos NO a GND/pull-ups GPIO36/39 si siguen activos.
La carga esta verificada; el funcionamiento estable y Bluetooth quedan pendientes.
Logs locales: `.pio/node2-upload-manual.log` y `.pio/node2-boot-validation.log`.

Comparacion posterior: `node2_selftest` permanecio 20 segundos sin brownouts;
LoRa init dio FAIL y la pantalla no se verifico visualmente. Tras restaurar
`node2_mission` con hash verificado, se registraron 11 brownouts en 20 segundos
sin Bluetooth READY y con botones sueltos. Esto acota el fallo al arranque del
runtime, cerca del inicio de Bluetooth, sin demostrar la causa electrica. No
se deshabilito el detector ni se cambiaron pines. Si los perifericos estan
desconectados, LoRa FAIL no demuestra una averia del modulo.

## App Android y Bluetooth

Emparejar `IOP-Dominion-<id>` desde ajustes Android y conceder dispositivos cercanos
en Android 12+. La app usa Bluetooth clasico SPP, no un servicio BLE. El codigo
administrativo inicial `246810` se introduce en la app, separado del emparejamiento.
`AUTH`/`UNAUTHORIZED`: revisar codigo y reconectar; cinco fallos bloquean 30 segundos.
`BUSY`: pausar descarga, soltar controles y salir del selector antes de guardar/reset.
`LOCKED`: hay organizador o lock; se mantiene la autoridad existente del sistema.
`CONFLICT`: leer ajustes actuales antes de volver a editar y guardar.
`STORAGE`: no se pudo guardar NVS; la configuracion activa anterior se conserva.

Volver la app al fondo desconecta Bluetooth; el maletin continua funcionando.
Si un guardado termina en timeout, reconectar y leer antes de repetir: pudo quedar
aplicado sin recibir respuesta. `CONFIG=DEFAULT` tras boot indica que NVS no contiene
un documento valido; revisar codigo/defaults y volver a guardar desde la app.
Ver [bluetooth-control.md](bluetooth-control.md) para diagnostico y pruebas fisicas.

## Tension superior a 3.3 V en teclado o pull-ups

El 2026-10-09 el usuario informo de 7 V en el teclado y de su desconexion. Falta identificar entre que puntos se obtuvo la lectura y si corresponde a la entrada del buck, su salida o una senal respecto a GND del ESP32. No reanudar pruebas con USB o bateria hasta localizar la fuente y verificar el rail de los pull-ups a 3.3 V. Para comprobar o ajustar el buck, aislar primero su salida de ESP32, LCD, radio y entradas. El teclado matricial de siete hilos no requiere alimentacion propia: sus filas/columnas son contactos y los pull-ups se conectan al rail logico.

Si 7 V llegaron a un GPIO o al rail 3V3, puede haber dano; que el firmware arranque no valida las entradas. Las resistencias pull-up de 10 kohm no convierten una fuente de 7 V en una senal de 3.3 V. Identificar y corregir la alimentacion antes de repetir la validacion electrica.

## USB alimenta, pero no aparece puerto serie

Si Windows muestra `Dispositivo USB desconocido (Error de solicitud de descriptor de dispositivo)`, la conexion USB no ha terminado de enumerarse y no existe un puerto COM utilizable. La luz de alimentacion no confirma comunicacion USB. Probar conexion directa a otro puerto del PC y un cable USB de datos conocido, con bateria desconectada; no intentar cargar mientras el dispositivo siga sin puerto serie. Cuando reaparezca, comprobar su numero de COM, que puede cambiar. No confundir este caso con un monitor serie que mantiene ocupado un COM existente.

## No arranca el ESP32

Medir rail 3.3 V y corriente al reset. GPIO5/LCD_RESET y GPIO15/LCD_CS son sensibles de strapping: GPIO2 queda sin conexion de campo; comprobar el arranque con el LCD conectado. El firmware solo configura estos pines despues del boot; si el circuito externo fija un nivel inadecuado durante reset, hace falta corregir el hardware.

## LCD en blanco o ilegible

Verificar GPIO15 CS, GPIO4 DC, GPIO5 RESET, GPIO18 SCK, GPIO23 MOSI, 3.3 V y masa. La luz de fondo encendida no confirma la alimentacion del controlador ni la recepcion de comandos. El constructor actual es `U8X8_ST7565_JLX12864_4W_HW_SPI` (perfil `3`); cambiar `IOP_DISPLAY_PROFILE` en `include/config/hardware_config.h` solo tras prueba fisica. `LCD init OK` en Serial indica envio de comandos, no lectura de estado del LCD.

En la prueba USB del 2026-10-09, una unidad LCD12864-06D mostraba solo luz de fondo con el perfil `1` (ERC12864). Al cargar el mismo self-test con perfil `3` (JLX12864), el usuario confirmo texto legible sin modificar el pinout. Por eso el perfil `3` pasa a ser el predeterminado. Quedan pendientes las otras unidades y el comportamiento durante TX real; esta prueba no confirma la alimentacion completa del nodo ni la etapa de potencia.

## Teclado sin teclas o con teclas fantasma

Prueba de bancada del 2026-10-10: por decision del usuario R2 pasa a GPIO33 y C3 permanece en GPIO32. BUZZER_2 queda deshabilitado y sin pin asignado para evitar interferencias; desconectar su driver de GPIO33. GPIO2 queda sin uso de campo. C3 usa pull-up interno; R2 no lleva resistencia adicional. Quedan pendientes la validacion de las doce teclas y el recableado de los otros nodos.

El 2026-10-10 dos resets en COM9 con el pinout anterior mostraron 3/6/9/# PRESSED desde el arranque, tambien tras desconectar C3 de GPIO2. Esto no identifica por si solo la causa electrica ni valida el firmware cargado. El usuario despues intercambio C3/GPIO32 y R2/GPIO2; el repositorio aun conservaba C3/GPIO2 y R2/GPIO32, y al pulsar 6 aparecieron 3/9/#. Recompilar y cargar con las asignaciones nuevas antes de interpretar esa prueba. Si con firmware coincidente 4/5/6 generan otras teclas, comprobar si una carga de la placa mantiene R2/GPIO2 baja cuando deberia quedar en alta impedancia. No conducir las filas inactivas a HIGH para ocultarlo: se producirian enfrentamientos entre salidas con pulsaciones simultaneas.

Se actualizaron C3=32 y R2=2, pasaron 29 tests nativos, compilaron los cuatro perfiles ESP32 con Core 6.2.0 y se cargo `node1` en COM9 con verificacion de hash. Un reset posterior no produjo eventos KEY durante los ocho segundos observados; los pulsadores siguieron mostrando BOOT BUTTON_BLUE=1 BUTTON_RED=1. La captura de 45 s registro seis pares individuales de KEY=6 PRESSED/RELEASED, pero al pulsar solo 4 aparecieron 1/4/7/* y al pulsar solo 5 aparecieron 2/5/8/0. El usuario confirmo que 4 y 5 se pulsaron por separado. El intercambio elimina las falsas pulsaciones iniciales observadas, pero no valida el teclado completo. Revisar los pull-ups y niveles reales de C1/GPIO34 y C2/GPIO35, y la carga de R2/GPIO2 fuera de su lectura; no atribuir todavia el fallo a una causa unica. Logs locales: `.pio/keypad-swap-boot.log` y `.pio/keypad-swap-keys.log`.

La siguiente prueba asigna R2=33, conserva C3=32 y deshabilita BUZZER_2 sin reasignarlo a otro GPIO. La HAL omite inicializacion y escrituras del zumbador sin pin; el comando 10 informa DISABLED y no genera pulso. Desconectar el driver de BUZZER_2 del propio GPIO33 y comparar pulsaciones individuales de 4/5/6 con el registro anterior. No declarar resuelto el fallo hasta medir y comprobar el teclado real.

El usuario confirmo R2 conectado a GPIO33 y el driver de BUZZER_2 desconectado. Se cargo `node1` en COM9 con hash verificado. El reset posterior no produjo eventos KEY durante los ocho segundos observados. En una captura de 45 s se registraron tres pares PRESSED/RELEASED de cada tecla 4, 5 y 6, sin eventos de otras teclas. Esta prueba confirma la mejora de R2 al retirar GPIO2 del escaneo; no identifica la carga electrica concreta en GPIO2. Quedan pendientes las otras nueve teclas, las medidas electricas y los pulsadores, que siguen indicando BOOT BUTTON_BLUE=1 BUTTON_RED=1. Logs: `.pio/keypad-r2-gpio33-boot.log` y `.pio/keypad-r2-gpio33-keys.log`.

Comprobar columnas GPIO34/35/32 y filas GPIO13/33/21/22. C1/GPIO34 y C2/GPIO35 requieren resistencias pull-up externas de 10 kohm a 3.3 V; son solo entrada y no tienen pull-up interno. C3/GPIO32 usa pull-up interno. Los pulsadores GPIO36/39 tambien requieren pull-ups externos de 10 kohm a 3.3 V. Verificar el keymap `1 2 3 / 4 5 6 / 7 8 9 / * 0 #` y evitar pulsaciones multiples en la primera prueba. Sin diodos puede haber ghosting.

Las filas deben quedar en alta impedancia desde `KeypadManager::begin()` y entre lecturas; durante una lectura solo una se conduce a nivel bajo. Las columnas permanecen como entradas; GPIO34/35 nunca pueden configurarse como salidas. Los tests nativos comprueban esta secuencia con GPIO simulado; verificar los niveles reales en bancada.

En el programa principal, `*` actua como control azul y `#` como rojo, incluida captura, neutralizacion y selector local. El runtime escanea el teclado y conserva pulsaciones/liberaciones hasta que las consume la logica; las otras teclas no tienen accion de juego. Si no progresa la captura o se abre el selector sin buscarlo, comprobar que no se detectan `*` y `#` simultaneamente por error de cableado o lecturas inestables. La asignacion de funciones no sustituye la validacion electrica de filas y columnas.

## Captura que vuelve de `BCAP` a `NTRL` mientras se mantiene la tecla

El programa principal registra entradas y transiciones por Serial a 115200 baud cuando `IOP_ENABLE_SERIAL_LOG=1` e `IOP_LOG_LEVEL>=2`. Mantener solo `*` durante 10 s, soltar y repetir con `#`, sin tocar los pulsadores grandes. Una lectura estable genera un `KEY=* PRESSED` al empezar y un `KEY=* RELEASED` al soltar; durante la pulsacion debe llegar a `BCAP -> SIGN -> BOWN`. Si aparecen liberaciones antes de soltar, revisar contacto y cableado del teclado. Si aparecen `KEY=# PRESSED`, teclas de toda una fila o `BUTTON_RED PRESSED` sin accionarlos, revisar las entradas indicadas. El log `[GAME]` muestra los controles combinados y sus tiempos de mantenimiento al cambiar de estado; `BLUE=1 RED=1` cancela una captura por el gesto de ambos controles. `BOOT BUTTON_*` informa de entradas activas al iniciar; estas se ignoran hasta su primera liberacion.

No convertir una lectura intermitente en captura automatica: primero distinguir una liberacion real, teclas fantasma y un pulsador fisico que interfiere.

El 2026-10-09 el registro, mientras el usuario mantenia solo `*`, mostro otras teclas, liberaciones falsas y `BCAP -> NTRL BLUE=1 RED=1`. Se intento desconectar el teclado, pero tambien se retiraron las resistencias; esa prueba dejo las entradas flotantes y no permitio aislar el problema.

Despues el usuario proporciono y confirmo su esquema real: filas GPIO13/32/21/22, columnas GPIO34/35/2 y pulsadores GPIO36/39. El firmware anterior usaba filas GPIO34/35/36/39, columnas GPIO13/21/22 y pulsadores GPIO32/2. Esas asignaciones no coincidian con el montaje y los eventos antiguos no identificaban correctamente los componentes fisicos. Se corrigieron el pinout y el escaneo para conducir filas y leer columnas. Confirmar fisicamente captura sostenida y ausencia de teclas fantasma con el firmware corregido; las resistencias y su conexion a 3.3 V siguen pendientes de medida.

La version corregida se cargo en `node1`/COM8 el mismo dia, tras recuperar el enlace CH340 cambiando el cable USB. Pasaron 29 tests nativos y compilaron los cuatro perfiles ESP32. La lectura fisica posterior aun mostro multiples teclas inesperadas y no confirmo captura completa. El usuario declaro que las resistencias de GPIO34/35 conectan sus GPIO con 3V3; faltan comprobar sus valores, continuidad, el orden real del conector del teclado y los niveles de las columnas. La correccion del pinout no debe darse por validacion electrica ni por resolucion completa del fallo.

Si se repite la prueba sin teclado, apagar USB y bateria y conservar los pull-ups de C1/C2 en el lado ESP32; C3 mantiene su pull-up interno en firmware corregido. Los pulsadores tambien deben conservar sus pull-ups externos. No deben aparecer eventos `KEY` con el teclado ausente. Si aparecen, revisar columnas y sus pull-ups; si desaparecen, revisar teclado y conector.

## Pulsador sin evento

BUTTON_1 usa GPIO36/VP y BUTTON_2 GPIO39/VN. Ambos son solo entrada, se configuran como INPUT sin pull interno y requieren cada uno una resistencia de 10 kohm a 3.3 V. Sus contactos conectan el GPIO a GND al pulsar. `hardware_config.h` define polaridad activa baja; medir reposo y pulsacion antes de modificarla. Al pulsarlos deben aparecer `BUTTON1`/`BUTTON2` en self-test o `BUTTON_BLUE`/`BUTTON_RED` en runtime, sin eventos de teclado. Los pulsadores no estan en pines de strapping; R2 usa GPIO33 y GPIO2 queda desconectado.

El usuario indico inicialmente que los pulsadores no tenian resistencias y usaban dos contactos sin identificar. Tras indicar que disponia de resistencias y multimetro, comunico que estaban conectados. En la captura del 2026-10-11 en COM9/115200, el reset mostro `BOOT BUTTON_BLUE=0 BUTTON_RED=0`, frente al estado activo de ambos en las pruebas anteriores. No se registraron eventos de entrada durante los 45 s observados. El usuario confirmo despues que no habia pulsado los botones durante esa ventana e indico una lectura aproximada de 3.27 V, sin especificar entrada ni estado. Esa captura solo comprueba el reposo; no evidencia fallo de contactos. Falta comprobar continuidad y tensiones en reposo/pulsacion, y registrar eventos al accionarlos. Log local: `.pio/buttons-monitor-2026-10-11.log`.

Para esta prueba basta USB, pull-ups a 3.3 V y contactos normalmente abiertos a GND; no hace falta la bateria de 11.1 V. Identificar los contactos con la alimentacion desconectada y comprobar despues unos 3.3 V suelto y 0 V pulsado, respecto a GND del ESP32. Si el voltaje permanece alto al pulsar, revisar contacto, cable y masa comun. Si permanece bajo en reposo, revisar pull-up, cortos y posible contacto normalmente cerrado. Si el voltaje cambia correctamente pero no hay eventos, revisar puerto, firmware y pin fisico conectado. La iluminacion de un pulsador, si existe, tiene circuito y tension nominal independientes del contacto; identificarla antes de alimentarla.

En las fotos recibidas el 2026-10-11 se ve un bloque marcado `ZBV-BV6`, con simbolo de lampara, junto a otros bloques del pulsador y modulos de rele. El usuario menciono inicialmente alimentacion de 11.1 V, pero corrigio despues: los pulsadores conectan a 3.3 V y tierra de bateria por un lado, y los GPIO36/39 tienen sendas derivaciones `3V3 -> resistencia -> GPIO`. Confirmo que cada GPIO tambien llega a su pulsador, pero que el negativo de bateria no esta unido a GND del ESP32. Falta comprobar la pareja de contactos normalmente abiertos y las conexiones mediante continuidad.

Corregir primero la referencia de masa: para probar solo por USB, con USB y bateria desconectados durante el cambio, conectar el retorno de cada contacto directamente a GND del ESP32 y dejar la bateria desconectada. En el montaje con bateria, verificar que la masa de la logica y la de los contactos son comunes. Despues comprobar aproximadamente 3.3 V suelto y 0 V pulsado respecto a GND del ESP32 y repetir la captura de eventos. La ausencia de masa comun es una causa posible del fallo; queda pendiente validar fisicamente la correccion.

No conectar 3V3 y GND directamente a los dos bornes del contacto: al cerrarse cortocircuitaria el rail. Las fotos no permiten seguir el circuito completo ni confirmar la tension nominal de la lampara o los bornes de contacto. Desconectar USB y bateria antes de identificar bornes. Comprobar continuidad en los contactos aislados del resto del montaje: circuito abierto suelto y cerrado al pulsar para la entrada activa baja. No deducir el pinout por el color del cable ni alimentar un borne desconocido. La prueba ampliada de Serial tampoco registro eventos; queda pendiente confirmar acciones durante la captura y sus medidas electricas. Log: `.pio/buttons-extended-test-2026-10-11.log`.

La foto cercana `WhatsApp Image 2026-10-11 at 11.41.22.jpeg` permite distinguir el bloque izquierdo, marcado X1/X2, del derecho, marcado NO. Segun la descripcion del usuario, blanco/GPIO36 y negro/negativo de bateria llegan al bloque de lampara X1/X2; amarillo/rele y rojo/3V3 llegan al contacto NO. Esto explica por que la lectura de GPIO36 no corresponde al cierre del contacto. Unir masas por si solo no corrige la seleccion del bloque. Falta identificar a que terminal del rele llega el amarillo.

Para aislar la prueba, desconectar USB y bateria y retirar las conexiones del pulsador a lampara, rele y alimentacion directa. Usar solo los dos bornes del bloque NO: uno a GPIO36 y el otro a GND del ESP32; conservar el pull-up de 10 kohm como derivacion entre GPIO36 y 3V3. El GPIO llega directamente al contacto, sin resistencia en serie. Dejar X1/X2 sin conexion durante la prueba y comprobar continuidad abierto/suelto y cerrado/pulsado antes de alimentar por USB. Mantener GPIO39 para el segundo pulsador, aplicando el mismo esquema solo tras identificar su propio bloque NO. Esta es la correccion propuesta, pendiente de recableado y eventos fisicos; no cambia las asignaciones GPIO del firmware.

Tras las instrucciones para usar el bloque NO, el usuario confirmo el 2026-10-11 que el pulsador azul funciona. En la captura posterior se registro `BUTTON_RED PRESSED` en t=119711 y `RELEASED` en t=128637; el runtime paso `NTRL -> RCAP -> SIGN -> ROWN`, con 8008 ms de mantenimiento al entrar en SIGN. Esta captura confirma una pulsacion, liberacion y captura completa del control rojo; no identifica por si sola el color del pulsador fisico accionado. El azul esta confirmado por el usuario; queda pendiente registrar sus eventos y captura sostenida y medir niveles de ambos. No se modifico el firmware para esta correccion del contacto. Log: `.pio/buttons-corrected-wiring-2026-10-11.log`. El monitor termino por un error de acceso al puerto despues de guardar esos eventos; no quedo abierto.

La foto `WhatsApp Image 2026-10-11 at 11.58.26.jpeg` muestra dos reles `SRD-12VDC-SL-C` y los simbolos de contacto encima de cada bornera de tres tornillos. Las marcas descritas como R/T/Y eran simbolos, no letras de terminal. El terminal central de cada grupo representa COM; confirmar NC mediante continuidad COM/extremo con modulo totalmente desconectado y borneras sin cables, y NO como el extremo abierto en reposo. La referencia 12VDC identifica la tension nominal de la bobina; no determina por si sola la alimentacion admisible de VCC/IN del modulo ni la tension nominal de las lamparas. Queda pendiente reconstruir el circuito del amarillo y la iluminacion antes de conectar cargas.

## Luz o zumbador no responde

En DATA, la luz del bando activo parpadea con credenciales validas y descarga
en curso; queda fija al completar cada ubicacion. Pausa, formulario y servicio
la apagan. USA usa GPIO16
y ESP GPIO17, siempre como senales a MOSFET/driver externo. El perfil USB fija
USA: `40825557#7971#` debe descargar Oficina y pedir parpadeo azul. El log DESCARGANDO
confirma la logica, no que la lampara tenga alimentacion. Comprobar tension
nominal de lamparas, alimentacion del modulo de rele, masa e interfaz logica;
no conectar cargas directamente a GPIO o 3V3. El buzzer sigue apagado en DATA.

El usuario confirmo el 2026-10-11 que los reles controlan luces y buzzer. La lectura de los pulsadores funciona por USB con sus contactos NO a GND del ESP32, independientemente de la alimentacion de bobinas y cargas. El firmware pide luces y buzzer apagados en NEUTRAL_IDLE; durante captura o neutralizacion hace parpadear el grupo correspondiente y pulsa el buzzer; en SIGN mantiene el buzzer durante la senal y en BOWN/ROWN deja fija la luz del propietario con buzzer apagado. ERROR_OR_DEGRADED_MODE hace parpadear ambos grupos y pulsa el buzzer. La ultima captura observada termino en ROWN, por lo que pide el grupo rojo encendido; esto no demuestra que el rele o la carga tengan alimentacion. La polaridad de salida configurada sigue siendo ActiveHigh, pendiente de medida en el modulo real. BUZZER_2 permanece deshabilitado.

Los comandos de self-test `7`/`8`/`9` dan pulsos de 150 ms a GPIO16/17/25 respectivamente. `10` muestra BUZZER_2 DISABLED y no activa salida: GPIO33 esta reservado a R2. Medir primero la senal logica. Revisar polaridad individual de cada driver en `hardware_config.h`, masa comun, alimentacion externa y MOSFET/driver. No conectar carga de potencia directamente al ESP32.

Enviar solo el numero y nueva linea; comandos con caracteres adicionales o demasiado largos se rechazan. Las salidas quedan apagadas al seleccionar otro test o salir con `0`.

## LoRa no inicializa o red vacia

Revisar GPIO27 NSS, GPIO14 RESET, GPIO26 DIO0 y SPI GPIO18/19/23. Verificar 3.3 V estable en RA-02, masa y antena apropiada antes de TX. `LoRa init FAIL` indica que SX1278 no respondio durante `LoRa.begin()`. RX se prueba con comando `12`; TX solo con bandera explicita y `t`.

## Conflicto SPI o red degradada

LCD y RA-02 comparten el SPI hardware y tienen CS independientes. `hal/spi_bus` inicializa el bus y deselecciona el otro periferico antes de cada acceso. El refresco LCD y radio se ejecutan en el mismo loop. Si la red queda en `STALE`/`OFFLINE`, revisar alimentacion, antenas, frecuencia de 433 MHz, `node_id`, checksum y temporizadores de heartbeat; si aparece `CFG MISMATCH`, comprobar que todos los nodos usan la misma configuracion de partida. La adopcion de configuracion por radio real aun requiere validacion.

## Un punto local no es jugable al fallar la radio

La captura local depende de botones y temporizadores de `game_logic`, no de mensajes LoRa. Comprobar que los eventos de ambos botones aparecen en self-test y que los tiempos de captura/neutralizacion coinciden con `include/config/node_config.h`. La degradacion de red debe reflejarse en UI sin controlar el estado local.

## Nodo remoto `UNKNOWN`, `STALE` u `OFFLINE`

`UNKNOWN` indica que aun no llego un paquete valido. Verificar `node_id` distinto, version de protocolo, checksum y transmision del otro nodo. `STALE` conserva el ultimo estado conocido pero sin trafico fresco; `OFFLINE` supera el timeout. Revisar `heartbeat_interval_ms`, `remote_stale_threshold_ms`, `remote_timeout_ms`, antenas y alimentacion.

## Mision `DATA`: formulario o reloj no avanza

- Confirmar perfil de mision o seleccionar `DATA`. Defaults actuales:
  Oficina `40825557/7971`, Bunker `40835556/3782`, C. Mando. `40885555/7219`.
- Antes de coordenadas, elegir `1 USA` azul o `2 ESP` rojo y confirmar con `#`.
  Ejemplo Oficina/USA: `1#40825557#7971#`; ESP: `2#40825557#7971#`.
  En `node2_mission_usb` omitir bando: `40825557#7971#`.
- El pulsador propio no actua: rojo cancela USA y azul cancela ESP. La cancelacion
  deja pausado el mismo tiempo; reanudar con ejercito, coordenadas y clave. Si el
  otro bando muestra tiempo completo, es su progreso independiente, no un borrado.
- Confirmar con `#` despues de cada campo. `*` borra dentro del formulario y pausa
  en el resumen. Abrir otro formulario pausa incluso antes de validar datos.
- `CLAVE INCORRECTA` vacia la clave para reintentar; los ceros iniciales cuentan.
- `CONFIG INVALIDA`: revisar cantidad 1..8, coordenadas unicas numericas, clave
  numerica, longitudes 20/12 y duracion positiva en `mission_config.h`.
- `RF-` no bloquea la simulacion local. No hay verificacion GPS ni descarga de
  archivos. `RF+` tampoco confirma recepcion de otro nodo.
- Las teclas de mision no aparecen en Serial para no revelar claves. Observar
  `[MISSION] t=... USA/ESP Pn DESCARGANDO/PAUSADO/COMPLETO` y eventos de botones a 115200 baud.
- Apagar/reset borra progreso. Un punto `LIST` no se reinicia dentro de esa sesion.
- Receptor antiguo que solo conoce modos 1..4: actualizar encabezados comunes para
  aceptar modo 5. Ver [scripted-mission.md](scripted-mission.md).

## `CFG MISMATCH`

Verificar el mismo modo, `active_node_count` y revision de configuracion en todos los nodos, incluido cualquier nodo de organizacion conectado. El firmware detecta la discrepancia, pero aun no reconcilia automaticamente la partida.

## La app nueva no muestra bando o la LCD no muestra la descarga nueva

Comprobar `[FW] scripted-live-2` por Serial y el identificador de firmware en la
telemetria. Instalar APK y cargar ESP32 son pasos independientes. Con firmware
anterior la app avisa y deshabilita la seleccion remota. Seleccionar DATA si NVS
conserva otro modo. Para teclado: `1#` USA o `2#` ESP antes de coordenadas/clave.
Desde la app, Seleccionar bando ya abre coordenadas: no repetir ese prefijo.

Si hay descarga, pausar antes de seleccionar otro bando o guardar nombres.
Si no llega telemetria durante dos segundos, comprobar conexion y que la app
este en primer plano; los ultimos valores no representan una descarga en directo.
La barra/nombre nuevos aparecen durante la descarga activa; al pausar vuelve el
resumen. Nombres: 1..16 caracteres ASCII y primer caracter alfanumerico.

## No se puede editar el nombre del lugar

Actualizar app y ESP32 a `scripted-live-3` (`mission_ui:3`). Cada posicion tiene
su propio campo Nombre del lugar; no confundirlo con Nombre operativo USA/ESP.
Usar maximo 16 caracteres sin acentos y empezar por letra o cifra. Pausar antes
de guardar: los cambios no se aplican hasta confirmar y guardar en ESP32.
Los datos previos sin nombre muestran P1/P2/etc. En LCD, el resumen abrevia nombres;
descarga y clave los muestran completos. La telemetria usa los nombres guardados,
no los cambios aun sin guardar en el formulario.

## Bluetooth se corta al bloquear el telefono

Usar Dominion Control Android 1.1.0 o posterior. Esta version conserva el enlace
en un servicio `connectedDevice` y deja de cerrar Bluetooth en `onStop`.
Conectar desde la app y permitir notificaciones para ver su control de conexion.
Al volver debe recuperar estado fresco sin pedir nueva autenticacion. Comprobar
que no se ha pulsado Desconectar, detenido la app o apagado Bluetooth.
El log `DominionSession` y el dump del servicio distinguen retirar la pantalla
(`unbind`, sin cierre del enlace) de una desconexion real, sin registrar claves.
