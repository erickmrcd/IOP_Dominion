# State Machine

## Estados

- `NEUTRAL_IDLE`
- `BLUE_CAPTURING`
- `RED_CAPTURING`
- `BLUE_OWNED`
- `RED_OWNED`
- `BLUE_NEUTRALIZING`
- `RED_NEUTRALIZING`
- `SIGNALING_CAPTURE_COMPLETE`
- `ERROR_OR_DEGRADED_MODE`

## Eventos

- `ButtonPressed`
- `ButtonReleased`
- `HoldThresholdReached`
- `CaptureCompleted`
- `NeutralizationCompleted`
- `RemoteStateReceived`
- `CommTimeout`
- `SelfTestModeRequested`

## Transiciones principales

### Desde neutral

- `ButtonPressed(Blue)` -> `BLUE_CAPTURING`
- `ButtonPressed(Red)` -> `RED_CAPTURING`

### Captura

- `ButtonReleased(team activo)` -> `NEUTRAL_IDLE`
- `HoldThresholdReached(team activo)` -> `SIGNALING_CAPTURE_COMPLETE`

### Señal de captura completa

- tras `kCaptureCompleteSignalMs`
  - owner azul -> `BLUE_OWNED`
  - owner rojo -> `RED_OWNED`

### Punto dominado

- `BLUE_OWNED` + `ButtonPressed(Red)` -> `RED_NEUTRALIZING`
- `RED_OWNED` + `ButtonPressed(Blue)` -> `BLUE_NEUTRALIZING`

### Neutralizacion

- `ButtonReleased(team activo)` -> vuelve al estado dominado previo
- `HoldThresholdReached(team activo)` -> `NEUTRAL_IDLE`

### Degradado

- si display o LoRa quedan no disponibles en runtime, el estado local entra en `ERROR_OR_DEGRADED_MODE`
- al recuperar salud local, el runtime vuelve a inicializar el estado desde neutral

## Temporizadores

- debounce botones: `game_config.h`
- tiempo de captura: `node_config.h`
- tiempo de neutralizacion: `node_config.h`
- señal de captura completada: `game_config.h`
- timeout remoto: `game_config.h`

## Relacion con remoto

- los snapshots remotos no fuerzan transiciones locales de captura
- el remoto sirve para UI y coherencia distribuida
- el timeout de remoto degrada la vista remota, no la propiedad local del punto
