# UI Flow

## Flujo principal

1. `Dashboard`
2. `Mode Select`
3. `Match Config`
4. `Node Monitor`
5. `Global Status`
6. `Confirm`

## Dashboard

- resume modo, estado global, nodos activos y red
- sirve como punto de entrada a configuracion y monitorizacion

## Mode Select

- muestra los cuatro modos compartidos
- prepara la seleccion del draft de partida

## Match Config

- muestra modo, nodos activos, topologia, timers y flags
- prepara el flujo de edicion del draft

## Node Monitor

- muestra rol, conectividad, estado reportado y freshness

## Global Status

- muestra superioridad, calidad, territorio, tickets y alertas

## Confirm

- confirma acciones de control futuras
- deja visible el flujo `UI -> control_session -> OrganizerControlPacket`

## Estado real

- la navegacion entre pantallas existe
- el tactil fisico aun es stub
- la confirmacion sirve de placeholder honesto para control activo
