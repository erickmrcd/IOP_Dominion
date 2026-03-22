# Bring-up Plan

## Fase 0: energia y boot seguro

- validar buck converter antes de conectar ESP32
- validar polaridad y rail logico 3.3V
- arrancar con `node1_selftest` o `node1`
- confirmar Serial y banner

## Fase 1: perifericos locales

- LCD
- botones
- buzzer y salidas de prueba
- SPI compartido

Esperado:

- `DISPLAY OK`
- botones detectados
- `SPI BUS OK`

## Fase 2: capa distribuida minima

- levantar dos nodos
- verificar `SELF_TEST_PING`
- verificar `HEARTBEAT`
- verificar `STATE_SNAPSHOT`
- desconectar un nodo para observar `Fresh -> Stale -> Offline`

## Fase 3: selector local y config announce

- compilar con `IOP_LOCAL_MODE_SELECTOR_AUTOSTART=1`
- o mantener ambos botones durante `kModeSelectorHoldOpenMs` con el nodo en `NEUTRAL_IDLE`
- abrir selector local en un nodo
- elegir `CONQUEST_SUPERIORITY` y `active_node_count`
- confirmar
- verificar emision de `MATCH_CONFIG_ANNOUNCE`
- en otro nodo, verificar deteccion de mismatch o recepcion de config resumida

## Fase 4: estado global derivado

- con 3 nodos activos, capturar dos para azul y uno para rojo
- comprobar que el motor global detecta superioridad azul
- apagar un nodo activo y verificar que el estado global pasa a degradado y deja de drenar

## Fase 5: placeholders de topologia

- probar `KING_OF_THE_HILL` con el primer nodo activo como hill
- probar `RUSH_OR_SECTOR` verificando que el nodo dependiente aparece como no capturable en UI global

## Fallos tipicos

- config mismatch porque cada nodo arranca con modo distinto
- nodos activos mal contados por `active_node_count`
- `MATCH_CONFIG_ANNOUNCE` no visible por conflicto SPI o alimentacion
- tickets globales inconsistentes por ausencia de sincronizacion temporal comun real
