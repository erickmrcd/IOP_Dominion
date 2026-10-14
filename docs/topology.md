# Topology

## Objetivo

La topologia permite desacoplar:

- numero de nodos fisicos maximos
- nodos activos en la partida actual
- nodos especiales
- dependencias entre nodos

## Modelo actual

El movil permite configurar 1..8 nodos activos usando la topologia por defecto
del modo. No cambia identidad ni rol del dispositivo ni edita enlaces arbitrarios.
Las 1..8 ubicaciones de descarga son destinos de un maletin, independientes de
la cantidad de nodos LoRa. Guardar ajustes es local a cada ESP32; no replica los
parametros completos por radio. Ver [bluetooth-control.md](bluetooth-control.md).

`MatchTopology` contiene `NodeDescriptor` por `node_id` hasta el maximo interno.

Campos relevantes:

- `active`
- `capturable`
- `enabled_for_mode`
- `contributes_to_superiority`
- `is_hill`
- `is_base`
- `sector_id`
- `depends_on_node_id`
- `linked_node_ids[]`

## Reglas por defecto

### `ESCALATION`

- todos los nodos activos son capturables por defecto
- todos contribuyen por igual a la lectura territorial inicial
- en mapas pequenos, la topologia solo define el conjunto activo para la mayoria `2/3`
- en mapas grandes, la topologia actual se usa para elegir el primer objetivo rival elegible siguiendo `active_node_ids`
- un objetivo `DISABLED` deja de contar como activo, pero no se interpreta como nodo roto ni sin comunicacion

### `CONQUEST_SUPERIORITY`

- todos los nodos activos contribuyen a la mayoria

### `KING_OF_THE_HILL`

- el primer nodo activo queda marcado como `is_hill`
- el resto queda activo, pero no contribuye a superioridad global basica

### `RUSH_OR_SECTOR`

- los nodos activos forman una cadena simple
- cada nodo depende del anterior mediante `depends_on_node_id`
- queda como base para sectores reales futuros

### `DATA_DOWNLOAD`

P1/P2/P3 son destinos del mismo maletin; su cantidad no deriva de `active_node_count`.
Los nodos conservan identidad y pertenencia a la red, pero los descriptores tienen
`capturable=false`, `enabled_for_mode=false`, `contributes_to_superiority=false`.
No hay dependencias territoriales entre ubicaciones. La mision admite 1..8 destinos
sin cambiar el pinout ni exigir un dispositivo LoRa por destino.

## Limitaciones actuales de topologia de red

- no existe editor visual
- los `active_node_ids` se generan por defecto como `1..N`
- la seleccion de objetivo a deshabilitar en `ESCALATION` es determinista y simple; falta enriquecerla con criterios topologicos mas finos
- no existe aun sincronizacion obligatoria de topologia por organizador
