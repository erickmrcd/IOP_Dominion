# State Machine

## Que sigue siendo local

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

## Tiempos locales configurables mediante Application API

En `feature/game-nodes-ble`, los defaults de captura/neutralización siguen procediendo de `NodeRuntimeConfig` en `include/config/node_config.h`. App puede aplicar ajustes volátiles entre 100 y 3600000 ms durante selector físico mediante `GameLogic::configureLocalTiming`, que mantiene los umbrales de evento y los tiempos de progreso de StateMachine coherentes. No cambia estados, owner, eventos ni reglas de transición. StateMachine no conoce BLE; el codec/política rechaza ajustes durante runtime activo y durante self-test.

El cambio se conserva hasta reinicio; no modifica pinout, señalización física ni temporización de cargas. Verificar los nuevos tiempos y progreso en bancada. Una escritura BLE nunca llama directamente a StateMachine.
