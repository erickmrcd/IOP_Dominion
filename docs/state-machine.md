# State Machine

El motor de modo decide si un nodo acepta captura. Al cerrarse un sector,
deshabilitarse un objetivo, perder la sincronización en Rush o decidirse una
victoria, el punto cancela el intento local en curso. Los controles que ya
estaban pulsados deben soltarse para volver a iniciar un intento. La captura
y neutralización mantienen sus tiempos configurados.

En `RELE` se reutilizan las transiciones territoriales y la senal de captura.
`core/local_relay` lleva los dos contadores independientes. Congela los puntos
del dueno en cada umbral hasta validar el relevo. Perder el control conserva el
progreso y esconde el editor. Tras 0 puntos y R4, se fija la victoria local.
El arranque restaura la propiedad guardada sin contabilizar tiempo apagado.
Ver [reglas y persistencia](conquista-encadenada.md).

## Mision local de descarga

`DATA_DOWNLOAD` usa `core/download_mission` separado de la maquina territorial:

```text
Pending --credenciales validas--> Downloading --900000 ms activos--> Complete
                                      |
                              pausa/formulario/servicio
                                      v
                                    Paused --credenciales validas--> Downloading
```

Solo un destino avanza. Cambiar a otro pausa el anterior conservando el tiempo;
viajar o introducir credenciales no descuenta. Completar satura el progreso y no
permite reiniciar el punto. El reloj usa diferencias unsigned de `millis()` y
soporta rollover. Reset devuelve todos a `Pending`, sin NVS ni persistencia.

`download_mission` deriva un `OutputFrame` sin acceder a GPIO. En `Downloading`
pide parpadeo del bando seleccionado; HAL alterna 350 ms encendido / 350 ms apagado.
Al completar cada ubicacion conserva luz fija por bando en RAM. Iniciar otro
destino borra esa indicacion y vuelve a parpadear; pausarlo apaga la luz aunque
existieran otros destinos completados. Una interrupcion tardia no borra la
finalizacion. Configuracion invalida y reset dejan ambas apagadas.
Formularios y servicio fuerzan apagado desde app. Al cerrar un formulario puede
volver la indicacion fija anterior si no se inicio otra descarga. Los drivers
externos reciben el frame desde HAL y el zumbador permanece apagado. La duracion
de descarga y la maquina territorial conservan sus tiempos.

La maquina de captura no recibe acciones de mision. Sus tiempos por defecto
se conservan, pero pueden configurarse desde el movil mediante `LocalGameParameters`.
Snapshots de radio en mision anuncian neutral, sin owner ni progreso de captura.
Ver [scripted-mission.md](scripted-mission.md).

## Que sigue siendo local

`game_logic`, `state_machine` y `token_system` reciben parametros de captura,
neutralizacion y drenado local sin llamadas a Bluetooth ni NVS. Guardar ajustes
o reiniciar desde la app exige controles sueltos, ninguna captura/neutralizacion,
senal de captura completada ni descarga activa, y servicio sin lock/organizador.
Reset limpia progreso y conserva configuracion; el tick logico local mantiene su
orden para evitar snapshots obsoletos. Ver [bluetooth-control.md](bluetooth-control.md).

`state_machine` sigue gobernando solo el comportamiento fisico del punto:

- entrar en captura
- cancelar captura
- completar captura
- neutralizar
- reflejar propiedad local del punto

## Que NO vive aqui

- reglas de superioridad global
- condicion de victoria global
- deshabilitacion progresiva de objetivos
- topologia de partida
- activacion o no de sectores
- tickets globales
- sincronizacion de configuracion

Todo eso vive en `game_mode_engine` y `match_config`.

## Controles locales

Los controles de equipo se combinan antes de llegar a la logica local:

- azul: BUTTON_1 o tecla `*`
- rojo: BUTTON_2 o tecla `#`
- mantener el control durante `8000 ms` captura un punto neutral; soltar antes cancela
- mantener el control rival durante `8000 ms` neutraliza; despues hay que soltar y volver a pulsar para capturar
- si boton y tecla del mismo equipo se solapan, el hold continua hasta soltar ambos
- mantener ambos equipos a la vez cancela captura o neutralizacion en curso y permite el gesto del selector desde neutral
- en Conquista encadenada, el rival puede neutralizar un punto controlado aunque el dueño mantenga su boton. Si ya mantiene el boton rival al terminar el aviso de captura, la neutralizacion empieza entonces y dura el tiempo completo configurado
- Conquista con un solo punto aplica la misma regla de neutralizacion
- un boton fisico que ya esta activo al iniciar runtime se ignora hasta su primera liberacion; las teclas siguen operativas

Los tiempos indicados son los defaults de `node_config.h` y `game_config.h`. `control_inputs` conserva los flancos entre el escaneo de HAL y el consumo por logica o selector. La HAL lee y aplica antirrebote a cada fuente; no hay GPIO ni lectura de teclado dentro de `state_machine`.

## Estados locales

- `NEUTRAL_IDLE`
- `BLUE_CAPTURING`
- `RED_CAPTURING`
- `BLUE_OWNED`
- `RED_OWNED`
- `BLUE_NEUTRALIZING`
- `RED_NEUTRALIZING`
- `SIGNALING_CAPTURE_COMPLETE`
- `ERROR_OR_DEGRADED_MODE`

## Eventos locales

- `ButtonPressed`
- `ButtonReleased`
- `HoldThresholdReached`
- `CaptureCompleted`
- `NeutralizationCompleted`
- `SelfTestModeRequested`

## Eventos remotos separados

La capa distribuida publica aparte:

- `HeartbeatReceived`
- `SnapshotReceived`
- `StateChanged`
- `NodeStale`
- `NodeOffline`
- `CommRecovered`
- `ErrorStatusReceived`
- `MatchConfigReceived`
- `SuperiorityStartedReceived`
- `SuperiorityLostReceived`
- `ObjectiveWarningReceived`
- `ObjectiveDisabledReceived`
- `MatchWonReceived`

No se inyectan en `state_machine`.

## Relacion con modos globales

- `game_mode_engine` puede exponer `local_node_capturable`
- en `ESCALATION`, el cambio de owner local alimenta el snapshot global, pero no decide la victoria por si solo
- la disponibilidad del objetivo se separa del owner: un nodo puede seguir siendo rojo o azul y quedar `DISABLED` por reglas globales
- hoy esa capturabilidad queda reflejada en estado global y UI
- la state machine local no bloquea aun los botones por si misma ni arbitra la victoria global
- eso evita mezclar logica global con la fisica local del punto

## Degradacion

- una caida de LoRa no debe impedir la jugabilidad local del punto
- la degradacion de red se refleja en `distributed_state`, `game_mode_engine` y UI
- en `ESCALATION`, un estado global no fiable pausa el temporizador de superioridad y evita deshabilitaciones
- `ERROR_OR_DEGRADED_MODE` queda reservado para fallos locales serios o endurecimiento futuro

## Descarga guionizada local

`core/download_mission` gestiona esta mision fuera de `state_machine` territorial.
Cada pareja ejercito (USA/ESP) y posicion sigue `Pending -> Downloading -> Complete`,
con `Downloading -> Paused -> Downloading`. Solo una pareja descarga a la vez.
El pulsador fisico rival produce `Paused` conservando tiempo; el propio no actua.
Cambiar de ejercito, abrir otro formulario, `*` en resumen o servicio tambien pausa.
Reanudar exige ejercito, coordenadas y clave. Una pulsacion procesada al cumplirse
el plazo no revierte `Complete`. Reiniciar sesion borra el avance de ambos ejercitos.
La alternancia de cuenta atras/barra es solo presentacion; no modifica el reloj.

La seleccion remota `select_army` solo prepara el formulario de coordenadas con
la descarga pausada; no dispara `Downloading`, no escribe NVS y no borra progreso.
Las lecturas `status` actualizan el reloj antes de muestrear ambos bandos. Los
nombres operativos y la pantalla dedicada no cambian transiciones ni tiempos.
