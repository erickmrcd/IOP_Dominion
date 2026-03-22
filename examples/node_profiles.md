# Node Profiles

Perfiles definidos en `include/config/node_config.h`:

- `node1`: `node_id=1`, nombre visible `ALFA`, rol `Point`
- `node2`: `node_id=2`, nombre visible `BRAVO`, rol `Point`
- `node3`: `node_id=3`, nombre visible `CHARLIE`, rol `Point`
- `organizer`: `node_id=4`, nombre visible `ORGANIZER`, rol `Organizer`

Parametros actualmente centralizados por perfil:

- `node_id`
- nombre visible
- rol
- frecuencia LoRa
- potencia TX LoRa
- `sync word`
- tiempo de captura
- tiempo de neutralizacion
- duracion de token
- total de tokens
- modo de juego por defecto
- nodos activos por defecto
- tickets iniciales

Los tres nodos de juego comparten hoy los mismos tiempos y radio. El sistema ya queda preparado para diferenciarlos sin tocar la arquitectura.
