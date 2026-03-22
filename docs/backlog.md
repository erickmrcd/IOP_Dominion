# Backlog

## Modos de juego

- cerrar logica completa de `KING_OF_THE_HILL`
- cerrar logica completa de `RUSH_OR_SECTOR`
- permitir nodos especiales multiples en `KOTH`
- soportar reglas por sector mas ricas

## Configuracion y organizacion

- sincronizacion real de `MatchConfig` desde nodo organizador
- `MATCH_CONFIG_REQUEST` funcional
- lock de configuracion remoto
- inicio de partida sincronizado
- persistencia opcional y limpia de configuracion local

## Red y robustez

- ACK o `PONG` selectivo
- CRC mas fuerte
- logs de config mismatch y superioridad por Serial
- telemetria de RSSI/SNR
- control de wraparound de `sequence`

## UI y operacion

- acceso a selector local por patron de arranque adicional, no solo por autostart
- pantallas adicionales para tickets y calidad global
- paginacion para mas de 3 nodos visibles

## Potencia y hardware

- validar selector local y announce de configuracion en bancada real
- monitorizacion de LiPo 3S
- aviso de bateria baja
- proteccion frente a descarga profunda
- cierre definitivo de MOSFET/driver para cargas externas
