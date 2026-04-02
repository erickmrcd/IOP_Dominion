# Topology

## Objetivo

La topologia permite desacoplar:

- numero de nodos fisicos maximos
- nodos activos en la partida actual
- nodos especiales
- dependencias entre nodos

## Modelo actual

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

- todos los nodos activos son capturables
- todos contribuyen por igual a la partida
- cada cambio de ownership hacia azul o rojo puede producir un punto global derivado

### `CONQUEST_SUPERIORITY`

- todos los nodos activos contribuyen a la mayoria

### `KING_OF_THE_HILL`

- el primer nodo activo queda marcado como `is_hill`
- el resto queda activo, pero no contribuye a superioridad global basica

### `RUSH_OR_SECTOR`

- los nodos activos forman una cadena simple
- cada nodo depende del anterior mediante `depends_on_node_id`
- queda como base para sectores reales futuros

## Limitaciones actuales

- no existe editor visual
- los `active_node_ids` se generan por defecto como `1..N`
- no existe aun sincronizacion obligatoria de topologia por organizador
