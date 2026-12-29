# Match Configuration

En `CONQ`, configurar un nodo activo selecciona el maletin local. Para una
partida individual, se pueden guardar 50 tickets por bando y un descuento
de 1 cada 18 s desde el servicio Bluetooth.

El modo `RELE` (valor 6) requiere IDs 1 y 2. El operador carga la misma
partida desde el instalador Windows o mediante el configurador Bluetooth.
Consulta [la preparación de ambos maletines](conquista-encadenada.md#preparar-ambos-maletines).
El intervalo parte de 18 s. La partida, dueno, puntos y relevos se guardan en
un registro NVS versionado independiente de los parametros de los demas modos.

Defaults DATA: Oficina, Bunker y C. Mando. con las coordenadas/clave de campo
de `kFieldMission`; `kDemoMission` queda para pruebas. NVS conserva prioridad.
La luz de descarga parpadea y queda fija al completar cada ubicacion. Se deriva
del progreso y no agrega campos al modelo de partida ni al protocolo.

En `node2_mission_usb`, `IOP_MISSION_FIXED_ARMY=1` fuerza DATA en los ajustes
de ejecucion tras leer NVS, sin persistir esa sustitucion. Coordenadas, claves,
nombres y duracion guardados conservan prioridad. El bando fijo es configuracion
local de `node_config.h`; no anade campos a `MatchConfig`, NVS o payload LoRa.
Los perfiles normales conservan la prioridad del modo NVS.

## Modelo

En `field_dominion`, la HAL lee antes del bring-up el namespace NVS `iop-device`
(`schema=1`, `node_id`, `points`, todos u8). El instalador lo genera y sustituye
la partición NVS completa tras confirmación. Configura identidad y el perfil
de juego seleccionado. La identidad
queda separada del documento de juego y no cambia al guardar desde Android.
Una provision invalida bloquea juego y TX. Los perfiles legacy conservan la
identidad compilada y la prioridad de sus ajustes NVS. Ver [instalador](windows-flasher.md).

El perfil de campo limita los activos a 7 puntos y genera IDs `1,2,3,5,6,7,8`,
omitiendo al organizador 4. Para dos puntos el conjunto es `1,2`. Instalar el
mismo total en todas las unidades; no existe copia automatica por LoRa.

`MatchConfig` describe una partida localmente calculable y distribuible:

- `game_mode`
- `local_node_id`
- `local_node_role`
- `active_node_count`
- `active_node_ids[]`
- `MatchTopology`
- `small_map_threshold`
- `superiority_hold_ms`
- `disable_warning_ms`
- tickets iniciales
- drenado por superioridad
- `hill_hold_ms` y `rush_duration_ms`
- configuracion local de tokens
- `config_revision`
- flags de seleccion local y lock de config

## Defaults actuales

`RuntimeSettings` agrupa los campos editables de `MatchConfig`, tiempos locales,
configuracion de descarga y codigo de administracion. Los defaults siguen en
`node_config.h`; al arrancar una configuracion NVS valida los sustituye.
La app guarda el documento completo validado y su revision antes de aplicarlo.
No se almacenan propiedad, progreso, tokens consumidos ni tickets actuales.
Guardar exige condiciones de servicio y reinicia la sesion; `get` no la altera.
Ver [bluetooth-control.md](bluetooth-control.md) para contrato y limites.

Los defaults salen de `include/config/node_config.h`:

- modo por defecto: `ESCALATION`
- excepcion: `node1_mission`, por defecto en PlatformIO, define `IOP_DEFAULT_DATA_DOWNLOAD=1` y arranca en `DATA_DOWNLOAD`
- umbral de mapa pequeno por defecto: `3`
- hold de superioridad por defecto: `30000 ms`
- warning previo por defecto: `5000 ms`
- nodos activos por defecto: `3`
- tickets iniciales de equipo: `100`
- drenado por superioridad: `1` cada `5000 ms`
- objetivo de Rey de la colina: `60000 ms`
- límite de ataque de Rush: `300000 ms`

Notas:

- `small_map_threshold` define cuando `ESCALATION` usa victoria directa por mayoria en lugar de deshabilitacion progresiva
- `superiority_hold_ms` gobierna el tiempo sostenido necesario antes de deshabilitar un objetivo rival en mapas grandes
- `disable_warning_ms` permite exponer un aviso previo de deshabilitacion sin cambiar aun el estado persistente del objetivo
- los tickets siguen aplicando solo a `CONQUEST_SUPERIORITY`
- Los documentos NVS y clientes Bluetooth anteriores pueden omitir
  `hill_hold_ms` y `rush_duration_ms`. Se conservan los valores existentes o
  se usan los predeterminados en una instalación anterior al cambio.

## Configuracion de la mision del maletin

`MatchConfig.game_mode=DATA_DOWNLOAD` distingue la mision de los modos territoriales.
Los defaults de ubicaciones, coordenadas/clave y 900000 ms se definen en
`DownloadMissionConfig`, en `include/config/mission_config.h`, seleccionado por
`NodeRuntimeConfig.download_mission` en `node_config.h`. La app permite modificarlos
y conservarlos en NVS (1..8 posiciones). No cambian identidad de red ni `active_node_count`.

El ejercito se elige en cada intento desde el teclado (`1 USA` azul, `2 ESP` rojo,
`#` confirma); no se asigna a la posicion ni se guarda en NVS. Ambos ejercitos usan
las credenciales de la posicion y tienen progreso independiente en RAM. El boton
rival pausa sin borrar tiempo. El cambio de ejercito pausa cualquier descarga.

El selector ofrece `DATA` despues de `RUSH` y omite editar nodos activos al
seleccionarlo. No edita credenciales. La configuracion de mision no se serializa
ni sincroniza por radio. Cambiar los datos DEMO antes del evento desde la app;
ver [scripted-mission.md](scripted-mission.md).

## Revision de configuracion por radio

- cada confirmacion del selector local incrementa `config_revision`
- cada guardado desde el movil exige `base_revision` actual, incrementa la revision
  y la conserva en NVS; el selector fisico modifica solo RAM (`persisted=false`)
- esa revision se anuncia por radio
- si otro nodo reachable anuncia revision o modo distinto, el sistema marca mismatch de configuracion

En Rey de la colina y Rush, **Reiniciar sesión** por Bluetooth conserva los
ajustes e incrementa la revisión persistida. En una partida de varios nodos,
repite la acción en todos partiendo de la misma revisión. El primer punto
arbitra y el progreso solo se acepta cuando coinciden modo, total y revisión.

## Sin nodo organizador

- cada nodo puede cargar su `MatchConfig` local
- el selector local permite editar una configuracion util minima
- la coherencia multi-nodo depende de que la misma configuracion se seleccione en todos, o de una futura sincronizacion

## Con nodo organizador futuro

Queda preparado para:

- anunciar configuracion global
- fijar `game_mode`
- fijar nodos activos
- bloquear configuracion local
- actuar como observador o arbitro

Hoy no se fuerza nada de eso.

En DATA, la configuracion local tambien conserva nombres operativos USA/ESP de
hasta 16 caracteres (USOCOM/MOE por defecto). La app puede preparar un ejercito
sin iniciar descarga ni cambiar topologia/revision; consulta ambos progresos
cada 500 ms. Los nombres se guardan en NVS con los ajustes. Nada de esto se
propaga en `StatePacket` LoRa ni cambia el papel del organizador.

Desde `scripted-live-3`, cada posicion DATA puede tener un nombre local de hasta
16 caracteres, editable desde Android y persistente en NVS. Es una etiqueta
comun a ambos bandos, independiente de la identidad de red. Las coordenadas
siguen siendo unicas; cambiar el nombre no cambia credenciales, topologia ni
payload LoRa. Las configuraciones anteriores recuperan P1/P2/etc.
