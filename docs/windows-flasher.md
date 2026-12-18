# Instalador multinodo y prueba de campo LoRa

El paquete `dist/IOP-Dominio-Windows-x64.zip` incluye un unico ejecutable
`IOP-Dominio-Flasher.exe` para Windows 10/11 x64. Carga el mismo firmware
`field_dominion` en los puntos compatibles y genera en cada instalacion su ID
y total de puntos. El objetivo actual es Dominio con tickets y dos nodos LoRa.

Solo sirve para el hardware comun ESP32 DevKit clasico de 4 MB, LCD ST7565R y
RA-02/SX1278 de 433 MHz con el pinout del proyecto. No adapta otros esquemas.
El receptor necesita USB de datos y el controlador de su puente USB (CP2102 en
el hardware previsto). No necesita Python, PlatformIO, acceso remoto ni Internet
durante la carga; instalar el controlador puede requerir Internet y permisos.

## Instalacion de dos puntos

1. Extraer el ZIP y leer `LEEME.txt`.
2. Empezar por USB con bateria/cargas desconectadas, antena LoRa conectada y
   cableado comprobado. Las cargas se controlan mediante MOSFET/driver externo.
3. Elegir **Puntos en partida = 2**, **ID = 1** y el COM del primer nodo.
4. Pulsar **Instalar Dominio en este nodo**, confirmar y esperar carga verificada.
5. Repetir con **2 puntos e ID = 2** en el segundo dispositivo.
6. Comprobar LCD, doce teclas, ambos botones, arranque estable y Bluetooth
   `IOP-Dominion-1` / `IOP-Dominion-2`.

**Instalar sustituye la particion NVS completa**: ajustes, PIN de servicio y
emparejamientos Bluetooth anteriores. La confirmacion lo indica. Es una
preparacion reproducible de prueba de campo, sin conservar la mision DATA.
El PIN de servicio vuelve a `246810`; la identidad queda en un namespace
separado y sobrevive a reinicios y a guardar ajustes desde Android.

Arranca en `CONQUEST_SUPERIORITY` / `CONQ`, 100 tickets por equipo, 1 ticket al
rival cada 5 segundos de mayoria estricta y captura/neutralizacion de 8 segundos.
Con dos puntos hacen falta ambos para drenar. Un reparto 1-1 no drena.
Los tickets se derivan localmente: no existe sincronizacion temporal fuerte
de sus valores absolutos entre nodos. Una perdida o envejecimiento del snapshot
detiene el drenado hasta recuperar estado completo.

## Comprobar LoRa en ambos sentidos

| Paso | Accion | Evidencia esperada |
| --- | --- | --- |
| 1 | Encender ambos con antenas, a varios metros | N1 muestra `R2 ON`; N2 muestra `R1 ON` |
| 2 | Capturar N1 azul y N2 rojo | Cada LCD refleja el owner del otro nodo |
| 3 | Capturar ambos del mismo equipo | Mayoria y drenado de tickets al rival |
| 4 | Apagar N2 | N1 pasa a `ST` tras unos 3,2 s y `OFF` tras unos 5,3 s desde el ultimo paquete; no drena con estado degradado |
| 5 | Encender N2 | N1 vuelve a `ON` tras recibir; revisar owner despues del reinicio |
| 6 | Repetir apagando N1 | Misma evidencia en la otra direccion |
| 7 | Aumentar distancia/obstaculos | Registrar recepcion, recuperacion y estabilidad en ambos sentidos |

El nodo que se reinicia pierde su sesion local: una prueba de apagado no implica
conservacion de owner ni continuidad exacta de tickets. Anotar distancia,
antenas, alimentacion, obstaculos y tiempo de observacion. Repetir varios ciclos.

Con ambos USB en un PC, seleccionar el COM del primero y pulsar **Monitorizar
LoRa en este COM**; seleccionar el segundo y repetir. El ejecutable puede leer
ambos simultaneamente. Con PCs separados, ejecutar un monitor en cada PC y
guardar ambos registros; cada ventana solo confirma su direccion de recepcion.

La cabecera de enlace completo requiere todas las direcciones con snapshots
recientes, RX positivo, radio lista, modo/total/revision coincidentes. Caduca
si no llega telemetria en 6 segundos o si el firmware informa ST/OFF/UNK.
No confundir TX local con acuse remoto. Los contadores son acumulados desde el
arranque; no calculan una tasa calibrada de perdida ni certifican alcance.

El monitor deja un registro completo `IOP-LoRa-COMx-*.log` en el directorio
temporal. **Guardar registro** exporta hasta los 200000 caracteres recientes
de la ventana. RSSI y SNR corresponden al ultimo paquete valido de ese ID;
`rejected` cuenta rechazos de formato/checksum/ID, no todos los fallos de CRC
que descarta el chip. Algunos adaptadores resetean al abrir el puerto; registrar
cualquier reinicio. Pulsar **Parar monitores** antes de cargar.

## Mas puntos e identidad

Se admiten de 1 a 7 puntos con IDs `1,2,3,5,6,7,8`. El ID 4 permanece reservado
al organizador; para cuatro puntos se usan `1,2,3,5`. El ejecutable ofrece los
IDs del conjunto activo segun el total elegido. Elegir el mismo total y distintos
IDs en todas las unidades. La validacion actual solicitada es de dos puntos;
mas unidades requieren su prueba radio fisica.

La identidad se lee en la HAL antes del bring-up. Sin provision valida, el
perfil muestra **SIN IDENTIDAD**, no entra en juego y no inicializa TX LoRa.
Los perfiles anteriores `node1/node2/node3` y DATA mantienen sus defaults e
identidades de compilacion. Su topologia legacy `1..N` se conserva; el nuevo
perfil omite el organizador. No mezclar perfiles/topologias distintos para una
partida de mas de tres puntos.

El selector LCD y Android siguen siendo servicio local. Los nuevos ajustes
no se replican automaticamente por radio. Cambiar modo, total o parametros
durante la prueba exige repetir la configuracion en los otros nodos.

## Imagenes y provision

| Direccion | Contenido |
| --- | --- |
| `0x1000` | `bootloader.bin` |
| `0x8000` | `partitions.bin` |
| `0x9000` | NVS de 0x5000 bytes generada al instalar |
| `0xe000` | `boot_app0.bin` |
| `0x10000` | `firmware.bin` |

El generador verifica direcciones y particion NVS con los metadatos/tabla de
PlatformIO. La identidad usa `iop-device`, claves u8 `schema=1`, `node_id` y
`points`, generadas mediante la [herramienta NVS de Espressif](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/storage/nvs_partition_gen.html).
Las cuatro imagenes comunes se comprueban por tamano y SHA256 antes de instalar.
Se usa esptool 4.11.0 con ESP32, DIO, 40 MHz, 4 MB y 115200 baud. No se fuerza
compatibilidad con C3/S3. No se hace borrado completo de flash, pero si se
sobrescribe NVS como se indica en la confirmacion.

El protocolo LoRa conserva sus 27 bytes y parametros de radio. El nuevo perfil
usa periodos heartbeat diferentes por ID para evitar TX permanentemente en fase:
base `max(1000, puntos * 500) + ID * 53` ms. Stale/Offline son 3/5 periodos
locales. Esto no es un planificador TDMA ni garantiza ausencia de colisiones.
La telemetria `[FIELD]` es solo Serial y no agrega bytes por radio.

## Generar y verificar

Generar con Python de 64 bits en Windows, desde la raiz:

```powershell
python -m venv .venv-flasher
.\.venv-flasher\Scripts\python.exe -m pip install -r requirements-dev.txt -r tools/flasher/requirements.txt
.\.venv-flasher\Scripts\python.exe -m unittest discover -s tools/flasher -p "test_*.py" -v
.\.venv-flasher\Scripts\python.exe -m platformio test -e native_test -e native_field_test
.\.venv-flasher\Scripts\python.exe tools/flasher/build_field_flasher.py
```

El generador usa `.pio/build-field-dominion` y `.pio/field-flasher`, y deja
el ejecutable, instrucciones, manifest, hash, fuentes y licencias en
`dist/field-flasher`. Comprueba el programa congelado: dependencias, las cuatro
imagenes, provision 1/2 y 2/2, lectura del firmware con esptool y apertura/cierre
de la ventana. Las comprobaciones no abren ni flashean puertos.

El ejecutable no esta firmado digitalmente; verificar procedencia y
`SHA256SUMS.txt`. La compilacion, tests y controles del paquete no sustituyen
la carga, medidas electricas y validacion LoRa de campo.
