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
- cuantos puntos globales acumula cada equipo
- si existe superioridad
- si existe condicion de victoria
- si hay drenado global de tickets
- si la calidad del snapshot global es suficiente
- si el nodo local queda capturable segun topologia y modo

## Modos preparados

### `ESCALATION`

- modo operativo base actual
- cada captura completada que deja un nodo en `BLUE_OWNED` o `RED_OWNED` otorga `1` punto al equipo resultante
- el score global se deriva observando transiciones de ownership por nodo activo
- el primer equipo que alcance `winning_score`, hoy `3`, gana la partida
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

- el score de `ESCALATION` se reinicia al cambiar `MatchConfig` o reiniciar el nodo
- aun no existe payload dedicado para sincronizar score o victoria por radio; el motor los deriva localmente
- si ambos equipos alcanzaran el umbral en el mismo lote derivado de snapshots, hoy no existe arbitraje fuerte del desempate
- los tickets globales son una derivacion local y aun no tienen sincronizacion temporal fuerte comun
- el organizador futuro podra fijar modo, nodos activos y revision de configuracion
- `KOTH` y `RUSH` estan preparados en arquitectura, no cerrados en gameplay final
