# Arquitectura del sistema

## Objetivo de diseno

Separar el firmware en capas pequenas y estables para que:

- el mismo codigo sirva para todos los nodos
- la maquina de estados no dependa del hardware
- el uso de RAM siga siendo razonable para Arduino Nano
- el SPI compartido entre display y LoRa quede encapsulado en el HAL

## Modulos

### `app`

Responsable de:

- ordenar la secuencia de arranque
- ejecutar el `loop()` principal
- conectar `Scheduler`, `GameLogic` y HAL

### `core`

Responsable de:

- `StateMachine`: reglas formales de captura, neutralizacion y dominio
- `GameLogic`: estado local, remotos, banderas de broadcast y salud del nodo
- `TokenSystem`: decremento de tokens segun tiempo
- `Scheduler`: ticks moderados para entradas, logica, pantalla y heartbeat

### `hal`

Responsable de:

- `Buttons`: lectura con anti-rebote
- `Outputs`: salidas digitales para drivers de 12V
- `Buzzer`: patron de zumbador sin bloqueo
- `DisplayManager`: ST7565R sobre SPI compartido en modo de texto `U8x8`
- `LoRaManager`: SX1278 sobre el mismo SPI
- `PowerManager`: arranque seguro de `CS`, `RST` y salidas

### `ui`

Responsable de:

- `screen_main`: cabecera, propietario, progreso y tokens
- `screen_status`: resumen remoto y estado degradado

### `include/config`

Responsable de:

- tiempos y parametros de juego
- supuestos de hardware
- pinout provisional
- identidad del nodo

## Dependencias internas

```text
main.cpp
  -> App
      -> Scheduler
      -> GameLogic
          -> StateMachine
          -> TokenSystem
      -> Buttons
      -> Outputs
      -> Buzzer
      -> DisplayManager
          -> screen_main
          -> screen_status
      -> LoRaManager
      -> PowerManager
```

`core/` no depende de librerias de display ni de LoRa.

## Flujo principal del firmware

```text
setup()
  -> PowerManager::begin()
  -> Buttons/Outputs/Buzzer::begin()
  -> Scheduler::begin()
  -> GameLogic::begin()
  -> DisplayManager::begin()
  -> LoRaManager::begin()
  -> primer render

loop()
  -> LoRaManager::pollReceive() si radio disponible
  -> Scheduler::update()
  -> Buttons::update() en tick de entradas
  -> GameLogic::update() en tick de logica
  -> Outputs::apply() cada vuelta para blink estable
  -> Buzzer::update() cada vuelta
  -> DisplayManager::update() en tick de pantalla
  -> LoRaManager::sendState() si hay cambios o heartbeat
```

## Criterios de contencion

- una sola pantalla
- modo de texto `U8x8` para no reservar un framebuffer completo
- estructuras pequenas y fijas para remotos
- sin `String` dinamicos
- refresco de UI moderado
