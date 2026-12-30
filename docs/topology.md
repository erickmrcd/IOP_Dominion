# Topology

Una topologia de un solo punto usa el ID del maletin de campo local. Por
ejemplo, el nodo 2 puede arbitrar por si solo Conquista sin un nodo 1 remoto.

En `RELE` los maletines 1 y 2 juegan por separado. Los jugadores transportan
los codigos entre ambos puntos. El modo opera sin snapshots LoRa y mantiene
Bluetooth para servicio. Ver [Conquista encadenada](conquista-encadenada.md).

Oficina, Bunker y C. Mando. son nombres de destinos DATA, no nuevos nodos.
La luz del bando que descarga usa el grupo local existente y no replica progreso
ni cambia la topologia de radio.

`node2_mission_usb` conserva ID 2 / BRAVO y la topologia LoRa existente. El bando
USA fijo es una opcion de interfaz local, no cambia identidades ni destinos del
plano. Bluetooth desactivado no desactiva LoRa. Progreso y credenciales DATA
siguen siendo locales al maletin. Ver [guia](second-case.md).

## Objetivo

La topologia permite desacoplar:

- numero de nodos fisicos maximos
- nodos activos en la partida actual
- nodos especiales
- dependencias entre nodos

## Modelo actual

El perfil `field_dominion` permite 1..7 puntos con IDs `1,2,3,5,6,7,8`; omite
el ID 4 reservado al organizador. Para cuatro puntos el conjunto es `1,2,3,5`.
Identidad y total se eligen con el [instalador multinodo](windows-flasher.md).
En la prueba de dos nodos se usan `1,2`; ambos deben recibir el mismo perfil
y total. El selector y la validacion de ajustes aplican el limite de 7 en ese
perfil. Los perfiles legacy conservan `1..N` y el limite previo de 8: no mezclar
ambas topologias en mapas de mas de tres puntos. El contrato con organización y
el tamaño de 27 bytes se mantienen. El nuevo informe de partida se usa para la
colina y Rush. Consulta el [protocolo LoRa](lora-protocol.md).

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

- El primer nodo activo es la colina, el único capturable y el árbitro
  de la puntuación. El resto recibe el progreso como observador.

### `RUSH_OR_SECTOR`

- Los nodos activos forman una cadena en el orden de `active_node_ids`.
  En el perfil de campo, cuatro sectores siguen la ruta `1 → 2 → 3 → 5`.
- Cada nodo depende del anterior mediante `depends_on_node_id`. El primer
  punto publica el frente de avance y solo habilita el sector abierto.
- El primero arbitra también el reloj. Un nodo incomunicado o con distinta
  configuración impide abrir sectores o consumir tiempo hasta recuperar la red.

### `DATA_DOWNLOAD`

P1/P2/P3 son destinos del mismo maletin; su cantidad no deriva de `active_node_count`.
Los nodos conservan identidad y pertenencia a la red, pero los descriptores tienen
`capturable=false`, `enabled_for_mode=false`, `contributes_to_superiority=false`.
No hay dependencias territoriales entre ubicaciones. La mision admite 1..8 destinos
sin cambiar el pinout ni exigir un dispositivo LoRa por destino. Cada destino
conserva progreso independiente para USA/azul y ESP/rojo. Elegir ejercito no cambia
la identidad del nodo, su topologia, ni la configuracion anunciada por radio.

## Limitaciones actuales de topologia de red

- no existe editor visual
- los `active_node_ids` se generan por defecto como `1..N`
- la seleccion de objetivo a deshabilitar en `ESCALATION` es determinista y simple; falta enriquecerla con criterios topologicos mas finos
- no existe aun sincronizacion obligatoria de topologia por organizador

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
