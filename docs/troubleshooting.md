# Troubleshooting

## La pantalla no inicializa

Comprobar:

- `3V3` real en la LCD
- `CS_DISPLAY`, `RST_DISPLAY` y `A0_DC_DISPLAY`
- perfil de U8g2/U8x8 usado en `DisplayManager`
- masa comun

Sintoma tipico:

- LoRa funciona pero la pantalla queda en blanco o con basura

## LoRa no responde

Comprobar:

- `3V3` estable durante TX del RA-02
- `CS_LORA`, `RST_LORA` y `DIO0_LORA`
- antena conectada
- frecuencia y `sync word` iguales en todos los nodos

Sintoma tipico:

- el nodo local sigue funcionando pero la red aparece degradada o vacia

## El punto local deja de ser jugable al fallar la radio

Comprobar:

- que la logica local no este leyendo mensajes LoRa para decidir capturas
- que `game_logic` siga recibiendo solo botones y temporizadores
- que la degradacion se refleje en UI y no como control remoto del estado local

## Un nodo remoto queda en `UNKNOWN`

Comprobar:

- que aun no se haya recibido ningun paquete valido de ese nodo
- `node_id` distinto y correcto
- version de protocolo y checksum
- que el nodo remoto este realmente emitiendo heartbeat

## Un nodo remoto pasa a `STALE` o `OFFLINE`

Comprobar:

- `heartbeat_interval_ms`
- `remote_stale_threshold_ms`
- `remote_timeout_ms`
- antena y alimentacion del nodo remoto
- que no haya conflicto SPI durante TX/RX

Interpretacion:

- `STALE`: sigue siendo alcanzable como ultimo estado conocido, pero el trafico ya no es fresco
- `OFFLINE`: timeout excedido; el estado mostrado es historico

## Aparece `CFG MISMATCH`

Comprobar:

- que todos los nodos usen el mismo `game_mode`
- que `active_node_count` coincida
- que el selector local no haya dejado revisiones distintas
- que no exista un organizador anunciando otra configuracion

Interpretacion:

- hoy el firmware detecta mismatch, pero no reconcilia automaticamente la partida

## Conflicto SPI

Sintomas:

- la pantalla falla al iniciar LoRa
- LoRa deja de transmitir tras refrescos de pantalla
- llegan paquetes corruptos o desaparecen los heartbeats

Comprobar:

- que todo acceso al bus pase por `hal/spi_bus`
- `CS` de display y LoRa en alto cuando no se usan
- que no existan llamadas directas a SPI fuera de `display_manager` y `lora_manager`

## Pines mal asignados

Comprobar:

- `include/config/pinout_config.h`
- cableado real frente a `docs/pinout.md`
- especial cuidado con GPIO2, GPIO5 y GPIO15

## Alimentacion inestable

Sintomas:

- reset del ESP32 al transmitir
- corrupcion en pantalla al arrancar LoRa
- un nodo entra y sale de `STALE`

Comprobar:

- salida real del buck converter
- polaridad
- masa comun
- caida de tension en cableado
- desacoplo local cerca del RA-02
