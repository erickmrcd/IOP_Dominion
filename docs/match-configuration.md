# Match Configuration

## Modelo

`MatchConfig` describe una partida localmente calculable y distribuible:

- `game_mode`
- `local_node_id`
- `local_node_role`
- `active_node_count`
- `active_node_ids[]`
- `MatchTopology`
- `small_map_threshold`
- `superiority_hold_ms`
- `disable_warning_ms`
- tickets iniciales
- drenado por superioridad
- configuracion local de tokens
- `config_revision`
- flags de seleccion local y lock de config

## Defaults actuales

Los defaults salen de `include/config/node_config.h`:

- modo por defecto: `ESCALATION`
- umbral de mapa pequeno por defecto: `3`
- hold de superioridad por defecto: `30000 ms`
- warning previo por defecto: `5000 ms`
- nodos activos por defecto: `3`
- tickets iniciales de equipo: `100`
- drenado por superioridad: `1` cada `5000 ms`

Notas:

- `small_map_threshold` define cuando `ESCALATION` usa victoria directa por mayoria en lugar de deshabilitacion progresiva
- `superiority_hold_ms` gobierna el tiempo sostenido necesario antes de deshabilitar un objetivo rival en mapas grandes
- `disable_warning_ms` permite exponer un aviso previo de deshabilitacion sin cambiar aun el estado persistente del objetivo
- los tickets siguen aplicando solo a `CONQUEST_SUPERIORITY`

## Revision de configuracion

- cada confirmacion del selector local incrementa `config_revision`
- esa revision se anuncia por radio
- si otro nodo reachable anuncia revision o modo distinto, el sistema marca mismatch de configuracion

## Sin nodo organizador

- cada nodo puede cargar su `MatchConfig` local
- el selector local permite editar una configuracion util minima
- la coherencia multi-nodo depende de que la misma configuracion se seleccione en todos, o de una futura sincronizacion

## Con nodo organizador futuro

Queda preparado para:

- anunciar configuracion global
- fijar `game_mode`
- fijar nodos activos
- bloquear configuracion local
- actuar como observador o arbitro

Hoy no se fuerza nada de eso.

## Adaptación BLE v1

La Application API acepta un DTO compacto validado con revisión esperada. Aplica `setGameMode`, `setActiveNodeCount`, `superiority_hold_ms` y `bumpMatchConfigRevision` sobre una copia de MatchConfig; conserva los campos no expuestos. No hay una segunda configuración de partida BLE. Nombre y tiempos locales se aplican sobre la copia NodeRuntimeConfig de App; permanecen volátiles.

SET_CONFIG requiere selector físico activo, flags y ausencia de lock/organizador. El runtime normal se considera partida activa incluso en neutral. La copia del selector se sincroniza tras aceptar para que confirmar no sobrescriba la configuración BLE; cancelar no revierte ajustes ya aceptados. La capa normal anuncia el resumen por LoRa al volver a runtime; la propagación/adopción completa no está implementada. Contrato: [ble-protocol.md](ble-protocol.md).
