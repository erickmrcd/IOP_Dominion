# Bring-Up Plan

## Objetivo

Validar la rama del nodo organizador sobre `ESP32-S3` con HMI tactil y LoRa externo.

## Fase 1. MCU y serial

- compilar entorno `organizer`
- verificar arranque y banner serie
- confirmar que `board_label` y `visible_name` son correctos

## Fase 2. SPI y LoRa

- verificar pines SPI provisionales
- confirmar `LoRa.begin`
- revisar recepcion de `StatePacket` desde un nodo de campo
- revisar `MATCH_CONFIG_ANNOUNCE` y `ORGANIZER_HEARTBEAT`

## Fase 3. HMI

- validar backend visual real seleccionado
- sustituir `hmi_stub` si procede por LVGL o equivalente
- confirmar resolucion fisica y orientacion

## Fase 4. Touch

- integrar controlador tactil real
- mapear acciones a `UiNavigationAction`
- validar navegacion entre pantallas

## Fase 5. Compatibilidad de red

- validar mismatch de config
- validar monitor de nodos con varios remotos
- validar estado global derivado con perdida parcial de radio

## Fase 6. Control placeholder

- comprobar serializacion y envio de `CONFIG_PUSH`
- comprobar serializacion y envio de `MATCH_START`, `MATCH_STOP`, `MATCH_RESET`
- no considerar esta fase como control definitivo de campo

## Estado de validacion

- sin validacion fisica cerrada de panel
- sin validacion fisica cerrada de touch
- sin validacion de ACK de control
