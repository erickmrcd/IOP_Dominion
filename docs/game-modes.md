# Game Modes

El perfil de prueba `node2_mission_usb` ejecuta el modo existente DATA con USA
fijo y Bluetooth desactivado. Omite solo la eleccion local de bando; conserva
coordenadas/clave, tiempos y pausa por rival. No incorpora un modo de radio nuevo.
Ver [guia del segundo maletin](second-case.md).

## Principio

`field_dominion` arranca en `CONQUEST_SUPERIORITY` por defecto. El
[instalador multinodo](windows-flasher.md) puede guardar en NVS una variante
de cualquiera de los seis modos junto a la identidad. La prueba
de Dominio usa 2 puntos e IDs
1/2, 100 tickets y drenado de 1 cada 5 s: ambos puntos del mismo equipo dan
mayoria; un reparto 1-1 no drena. Captura/neutralizacion conservan 8 s. Si falta
un snapshot fresco, se detiene el drenado. No se sincronizan relojes/tickets
absolutos; validar ambos sentidos radio y su estabilidad en campo.

Los modos de juego viven en `src/core/game_mode_engine.*`. No pertenecen a `state_machine`.

La state machine local decide:

- neutral
- capturando
- dominado
- neutralizando

El motor de modos interpreta globalmente:

- cuantos nodos activos controla cada equipo
- si existe superioridad territorial
- si la calidad del snapshot global es suficiente
- si corresponde deshabilitar objetivos por reglas del modo
- si existe condicion de victoria
- si hay drenado global de tickets
- si el nodo local queda capturable segun topologia y modo

## Modos preparados

`node1_mission` prioriza `DATA_DOWNLOAD` cuando no hay ajustes guardados. La app
Android lo presenta primero y permite seleccionar los seis modos. Rey de la
colina y Rush requieren firmware 1.5 o posterior. Un modo guardado en NVS
prevalece tras reiniciar.
Tiempos locales, superioridad, tickets y credenciales se editan desde el movil;
guardar reinicia la sesión de juego con los nuevos parámetros.
Ver [bluetooth-control.md](bluetooth-control.md).

### `ESCALATION`

- modo operativo base actual
- con `3` nodos activos, gana directamente el equipo que controle `2`
- con mas de `3` nodos activos, un equipo necesita superioridad territorial sostenida durante `superiority_hold_ms`
- al completar ese tiempo, el motor marca como `DISABLED` el primer objetivo rival elegible segun el orden de `active_node_ids`
- un objetivo `DISABLED` deja de contar como objetivo activo de la partida
- si la superioridad se pierde antes del umbral, el temporizador se reinicia
- si el estado global es `Partial` o `Degraded`, el temporizador se congela y no se deshabilita ningun objetivo
- la disponibilidad del objetivo se separa del owner: `ACTIVE`, `WARNING_DISABLE`, `DISABLED`
- no hay drenado de tickets en este modo

### `CONQUEST_SUPERIORITY`

- con un nodo activo se juega en el maletin local. Su dueno descuenta tickets
  al rival hasta cero y el neutral pausa el descuento
- cuenta nodos activos controlados por azul y rojo
- requiere mayoria estricta para dar superioridad
- la superioridad aplica drenado de tickets del rival
- si faltan nodos activos o la calidad no es `Complete`, entra en degradado y no drena

### `KING_OF_THE_HILL`

- El primer nodo activo es la colina. Los demás son observadores y tienen los
  controles de captura bloqueados.
- El equipo que controla la colina acumula tiempo. Al neutralizarla cesa la
  puntuación, y al recuperarla el equipo retoma lo que ya tenía.
- Gana el primero que alcanza el tiempo objetivo, 60 segundos por defecto.
  La colina fija el resultado y lo anuncia a los observadores por LoRa.
- Con un solo nodo se juega íntegramente en el maletín. Los observadores
  necesitan un anuncio reciente para mostrar progreso en directo.

### `RUSH_OR_SECTOR`

- Azul ataca y rojo defiende. Solo se puede capturar el sector que está abierto.
- El primer nodo arbitra. Cuando todos los puntos presentan estado fresco y
  la misma configuración, arranca el límite de tiempo, cinco minutos por defecto.
- Rojo puede controlar el sector abierto. Azul puede neutralizarlo y tomarlo.
  Al recibir la captura azul, el árbitro cierra ese sector y habilita el siguiente.
- Azul gana al completar todos los sectores dentro del plazo. Rojo gana si se
  agota el tiempo antes de que el árbitro reciba la última captura.
- La pérdida de estado fresco o un cambio de revisión pausa el reloj y bloquea
  la captura. El avance confirmado se conserva al restablecer el enlace.

La puntuación de la colina y el avance de Rush viven en la RAM del primer nodo.
Si ese maletín se reinicia durante una ronda, reinicia la sesión de todos los
puntos antes de seguir. La pantalla y las luces muestran el equipo ganador y
se cierran las capturas hasta preparar otra ronda.

### `DATA_DOWNLOAD` (`DATA`, valor 5)

- mision guionizada local en `core/download_mission`, separada de captura
- tres ubicaciones por defecto con coordenadas/clave numericas y 900000 ms cada una
- elegir `1 USA` (azul) o `2 ESP` (rojo) antes de coordenadas/clave
- una descarga activa; progreso independiente por ejercito y ubicacion, solo en RAM
- pulsador rival cancela conservando el tiempo; pulsador propio no interrumpe
- reanudar exige seleccionar el mismo ejercito y validar coordenadas/clave
- de 1 a 8 ubicaciones configurables desde Android; paginas de tres cada ocho segundos
- cuenta atras y barra de carga simulada alternan cada cuatro segundos por pagina
- completar todas las ubicaciones cierra la mision para el ejercito seleccionado
- sin tickets, superioridad ni victoria territorial; todos completados es el cierre local
- reloj independiente de snapshots remotos; nodos no capturables ni contribuyentes territoriales
- luz del bando activo parpadeando durante descarga, fija al completar cada
  ubicacion; pausa/formulario/servicio la apagan; buzzer apagado y LoRa sigue
  publicando salud/configuracion
- cantidad de ubicaciones configurable por nodo, independiente de dispositivos de red
- perfil por defecto `node1_mission`; [guia de mision](scripted-mission.md)

### Conquista encadenada (`RELE`, valor 6)

Dos puntos independientes con 100 puntos por equipo en cada maletin. La
captura, el descuento y los relevos funcionan con el teclado y el LCD. Al
llegar a 75, 50, 25 y 0 se exige el codigo correspondiente del otro maletin.
La victoria se declara tras completar los dos puntos y entregar el cuarto
codigo. Ver [reglas, configuracion y prueba fisica](conquista-encadenada.md).

## Calidad del estado global territorial

- `Complete`: todos los nodos activos necesarios tienen snapshot fresco
- `Partial`: todos se conocen, pero alguno esta `Stale`
- `Degraded`: falta al menos un nodo activo o esta `Offline`
- `Unknown`: configuracion insuficiente

## Superioridad

Estados posibles:

- `None`
- `Blue`
- `Red`
- `Contested`
- `Degraded`

## Limitaciones actuales

- la seleccion de objetivo a deshabilitar en `ESCALATION` es simple y determinista; hoy usa el primer rival elegible en `active_node_ids`
- `WARNING_DISABLE` es un overlay derivado para UI; el estado persistente por objetivo hoy solo guarda `ACTIVE` o `DISABLED`
- en Escalada, cada nodo deriva superioridad, aviso y deshabilitación
- los tickets globales siguen siendo una derivacion local y aun no tienen sincronizacion temporal fuerte comun
- el organizador futuro podra fijar modo, nodos activos y revision de configuracion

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
