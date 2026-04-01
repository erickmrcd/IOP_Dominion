# Backlog

## Validacion fisica

- fijar panel HMI real
- fijar controlador tactil real
- confirmar pinout definitivo del `ESP32-S3`
- validar LoRa en bancada real con nodos de campo

## HMI

- backend LVGL real
- widgets tactiles reales
- flujo de edicion por campo con feedback visual completo

## Control distribuido

- recepcion de `OrganizerControlPacket`
- `CONFIG_ACK` real
- reintentos y expiracion
- semantica definitiva de `MATCH_START`, `MATCH_STOP`, `MATCH_RESET`

## Observabilidad

- telemetria RSSI/SNR
- logs de mismatch
- metricas de freshness por nodo

## Endurecimiento de modelo

- topologias custom completas
- mas validaciones cruzadas de `MatchConfig`
- pruebas de regresion para `global_match_state`
