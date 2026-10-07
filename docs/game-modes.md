# Game Modes

## Principio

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

- cuenta nodos activos controlados por azul y rojo
- requiere mayoria estricta para dar superioridad
- la superioridad aplica drenado de tickets del rival
- si faltan nodos activos o la calidad no es `Complete`, entra en degradado y no drena

### `KING_OF_THE_HILL`

- placeholder estructural funcional
- el primer nodo activo queda marcado como `hill` por defecto
- el ownership de ese nodo se usa como ventaja global basica
- falta endurecimiento de puntuacion sostenida

### `RUSH_OR_SECTOR`

- placeholder estructural funcional
- los nodos activos se encadenan por dependencia simple
- el motor expone capturabilidad local segun el nodo previo
- falta la logica completa de sectores y destruccion/avance

## Calidad del estado global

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
- aun no existe payload dedicado para sincronizar por radio superioridad, warning o deshabilitacion
- los tickets globales siguen siendo una derivacion local y aun no tienen sincronizacion temporal fuerte comun
- el organizador futuro podra fijar modo, nodos activos y revision de configuracion
- `KOTH` y `RUSH` estan preparados en arquitectura, no cerrados en gameplay final

## Configuración por interfaz BLE

BLE v1 permite escoger los modos existentes mediante `setGameMode` durante sesión física de servicio, sin añadir autoridad global ni reglas a la state machine. CONQUEST respeta su feature flag; KOTH/RUSH conservan su estado parcial. Los ajustes actualizan MatchConfig y el estado global derivado por las APIs existentes. Ver [ble-protocol.md](ble-protocol.md).
