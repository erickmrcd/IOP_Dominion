# Screen Map

## `Dashboard`

- metricas: modo, estado global, nodos activos, red
- filas: modos, configuracion, monitor, estado global
- acciones: `Modes`, `Config`, `Monitor`, `Global`

## `Mode Select`

- metricas: modo draft, topologia draft
- filas: `DOMINATION_SIMPLE`, `CONQUEST_SUPERIORITY`, `KING_OF_THE_HILL`, `RUSH_OR_SECTOR`
- acciones: `Config`, `Back`, `Push`

## `Match Config`

- metricas: nodos activos, tickets, round time
- filas: modo, IDs activos, topologia, timers, flags, lifecycle
- acciones: `Modes`, `Push`, `Start`, `Back`

## `Node Monitor`

- metricas: conocidos, fresh, offline
- filas: un nodo por fila con `role`, `connectivity`, `state`, `owner`, `freshness`
- acciones: `Global`, `Config`, `Back`

## `Global Status`

- metricas: superioridad, calidad, territorio, tickets, alertas
- filas: topologia, lifecycle, observer mode, pending sync
- acciones: `Start`, `Stop`, `Reset`, `Back`

## `Confirm`

- metricas: tipo de mensaje, estado de sync
- filas: confirmar o cancelar
- acciones: `Confirm`, `Cancel`
