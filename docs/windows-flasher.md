# IOP Dominion para Windows

El paquete `dist/IOP-Dominio-Windows-x64.zip` incluye el ejecutable
`IOP-Dominio-Flasher.exe` para Windows 10/11 x64. Carga el firmware
`field_dominion` y provisiona el ID del nodo, el total de puntos y el perfil de
juego elegido en el asistente.

Solo sirve para el hardware comun ESP32 DevKit clasico de 4 MB, LCD ST7565R y
RA-02/SX1278 de 433 MHz con el pinout del proyecto. No adapta otros esquemas.
El receptor necesita USB de datos y el controlador de su puente USB (CP2102 en
el hardware previsto). No necesita Python, PlatformIO, acceso remoto ni Internet
durante la carga; instalar el controlador puede requerir Internet y permisos.

## Preparar dos puntos de Dominio

1. Extraer el ZIP y leer `LEEME.txt`.
2. Empezar por USB con bateria/cargas desconectadas, antena LoRa conectada y
   cableado comprobado. Las cargas se controlan mediante MOSFET/driver externo.
3. En **Instalación**, elegir la plantilla **Dominio** de dos nodos.
4. En **Conexión USB**, seleccionar el COM del primer nodo y elegir **ID 1**.
   El asistente actualiza la lista de puertos y permite avanzar al seleccionar uno.
5. Revisar la configuración, pulsar **Instalar en este nodo** y confirmar.
   Tras la verificación, conectar el segundo dispositivo y pulsar
   **Preparar nodo siguiente** para continuar con **ID 2**.
6. Comprobar LCD, doce teclas, ambos botones, arranque estable y Bluetooth
   `IOP-Dominion-1` / `IOP-Dominion-2`.

**Instalar sustituye la particion NVS completa**: ajustes, PIN de servicio y
emparejamientos Bluetooth anteriores. Tras la carga se aplica el PIN inicial del firmware.
La identidad sobrevive a reinicios y a guardar ajustes desde Android.
La comprobación del asistente confirma la escritura. Comprueba el arranque en
la pantalla de cada maletín y valida la recepción LoRa en campo.

Arranca en `CONQUEST_SUPERIORITY` / `CONQ`, 100 tickets por equipo, 1 ticket al
rival cada 5 segundos de mayoria estricta y captura/neutralizacion de 8 segundos.
Con dos puntos hacen falta ambos para drenar. Un reparto 1-1 no drena.
Los tickets se derivan localmente: no existe sincronizacion temporal fuerte
de sus valores absolutos entre nodos. Una perdida o envejecimiento del snapshot
detiene el drenado hasta recuperar estado completo.

## Crear modalidades

En **Modalidades**, elige **Nuevo perfil** o selecciona una plantilla y pulsa
**Crear variante**. Elige un nombre, el número de nodos y los parámetros.
**Usar para instalar** lleva el perfil guardado al asistente.

| Plantilla | Ajustes principales |
| --- | --- |
| Dominio | Captura, neutralización, tickets por equipo, cantidad e intervalo de descuento |
| Escalada | Captura, neutralización, umbral de mapa pequeño, tiempo de superioridad y aviso |
| Rey de la colina | Captura, neutralización y tiempo de control acumulado para ganar |
| Rush por sectores | Captura, neutralización y límite para que azul complete los sectores |
| Descarga de datos | Tiempo de descarga, nombres de bandos y hasta ocho ubicaciones con coordenadas y clave |
| Conquista encadenada | Captura, neutralización e intervalo por punto de la partida compartida de los nodos 1 y 2 |

Las variantes usan las reglas del motor de la plantilla elegida. En
**Conquista encadenada**, carga los nodos 1 y 2 desde la misma consola con el
mismo perfil. La consola conserva su partida local para preparar ambos nodos
en sesiones distintas. Para empezar otra, pulsa **Generar otra partida de
relevo** y carga de nuevo los dos maletines. Consulta
[las reglas de los relevos](conquista-encadenada.md).
En Descarga de datos, sustituye las ubicaciones de demostración por las del
evento y desmarca la casilla de demostración. Las plantillas territoriales
provisionan una misión demostrativa si más adelante cambias a DATA.

Los perfiles se guardan en `%LOCALAPPDATA%\IOP Dominion\perfiles`. Puedes
exportarlos e importarlos como JSON. Los archivos con misiones incluyen las
claves de las ubicaciones. Usa el mismo perfil en todos los puntos de una
partida territorial y elige un ID distinto en cada uno. La consola asigna la
misma revisión inicial al mismo conjunto de parámetros. LoRa compara revisión,
modo y número de nodos. Replicar cambios posteriores requiere configurar los
nodos correspondientes.

## Actualizar el ejecutable

En **Actualizaciones**, pulsa **Buscar actualizaciones**. La consola comprueba
las publicaciones estables con tags `desktop-vX.Y.Z` del repositorio de
distribución en GitHub. Pulsa **Descargar y abrir** para verificar el tamaño y
SHA-256 publicados por GitHub e iniciar la copia nueva desde
`%LOCALAPPDATA%\IOP Dominion\versiones`. Selecciona ese ejecutable para los
siguientes arranques. La biblioteca de perfiles se comparte entre versiones.
La actualización de Windows no flashea los nodos.

## Generar una release en GitHub

Para una compilación destinada a distribución, aplica el criterio de
madurez y de canal de la [política de versionado](versioning.md).

El workflow [Publicar IOP Dominion](../.github/workflows/desktop-release.yml)
compila y verifica Windows y Android. Una vez integrado en la rama
predeterminada, puedes ejecutarlo manualmente desde **Actions** y descargar
las compilaciones de prueba en **Artifacts**. Para publicar, envía un tag
`desktop-vX.Y.Z` del commit elegido. El ZIP de Windows se publica con el nombre
que reconoce el actualizador. Si el repositorio tiene configurada la firma de
Android, la misma release incluye el APK firmado. Las dos compilaciones y sus
pruebas deben terminar correctamente antes de publicar.

El tag indica la versión de la consola Windows. Android conserva el
`versionName` y `versionCode` de Gradle. El canal del actualizador necesita que
la publicación y el ZIP sean accesibles públicamente desde GitHub.
Consulta [la configuración de firma de Android](../android/DominionControl/README.md#publicar-el-apk).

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

Con ambos USB en un PC, abrir **Monitor LoRa**, seleccionar el COM del primero
y pulsar **Abrir puerto**. Seleccionar el segundo y repetir. El ejecutable puede leer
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
cualquier reinicio. Pulsar **Detener monitores** antes de cargar.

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

El generador usa `.pio/field-flasher` y deja
el ejecutable, instrucciones, manifest, hash, fuentes y licencias en
`dist/field-flasher`. Comprueba el programa congelado: dependencias, las cuatro
imágenes, provisión de las seis plantillas, lectura del firmware con esptool,
navegación por la consola y guardado de un perfil DATA. Las comprobaciones no
abren ni flashean puertos.

El ejecutable no esta firmado digitalmente; verificar procedencia y
`SHA256SUMS.txt`. La compilacion, tests y controles del paquete no sustituyen
la carga, medidas electricas y validacion LoRa de campo.
