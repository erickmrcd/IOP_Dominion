# Organization Node

## Definicion

El nodo de organizacion es un nodo opcional que observa, configura y puede llegar a coordinar la partida, pero no sustituye la autonomia basica de los nodos de campo.

## Responsabilidades

- seleccionar modo de juego
- editar configuracion de partida
- monitorizar nodos conocidos
- visualizar estado global
- anunciar configuracion compatible con la red actual
- preparar futuros mensajes de control organizador

## No responsabilidades

- no es el punto fisico principal de captura
- no ejecuta como foco la `state_machine` local de captura
- no impone por ahora un maestro obligatorio

## Modos operativos previstos

### Observador

- escucha la red
- construye estado global
- no emite control activo

### Configurador

- mantiene un draft local
- puede aplicar config local y anunciar `MATCH_CONFIG_ANNOUNCE`
- puede preparar `CONFIG_PUSH`

### Organizador activo futuro

- queda preparado para `MATCH_START`, `MATCH_STOP`, `MATCH_RESET`
- sigue siendo placeholder hasta endurecimiento futuro

## Integracion con nodos de campo

- recibe snapshots y heartbeats ya existentes
- usa el mismo `MatchConfig`
- usa la misma topologia logica
- no exige cambios de arquitectura en los nodos de juego para seguir funcionando

## Estado real de la rama

Implementado:

- dashboard
- monitor de nodos
- vista global
- sesion de control
- cola de control placeholder

No implementado aun:

- push remoto real con ACK
- aplicacion remota real de config
- arbitraje completo de campo
