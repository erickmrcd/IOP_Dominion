# Arquitectura del sistema

## Objetivo de diseño

La base del proyecto se separa en capas para que el mismo firmware pueda reutilizarse en varios maletines cambiando solo configuración y, a futuro, escalar a un nodo de administración.

## Módulos

### `app`

Coordina el ciclo principal:

- inicializa módulos
- ejecuta el `update()` periódico
- recibe paquetes LoRa
- dispara publicación del estado local

### `core`

Contiene la lógica de dominio sin acceso directo a hardware:

- `StateMachine`: estados y transiciones del punto local
- `GameLogic`: integración de estado local, remotos, tokens y eventos derivados
- `TokenSystem`: decremento configurable del contador de tokens

### `hal`

Abstrae hardware y librerías:

- `Buttons`: entradas con anti-rebote
- `Outputs`: luces de botones y tiras LED
- `Buzzer`: control no bloqueante de zumbador
- `DisplayManager`: gestión de dos LCD I2C
- `LoRaManager`: acceso al SX1278, serialización y recepción

### `ui`

Renderiza vistas sobre LCD:

- `screen_main`: estado local, progreso y tokens
- `screen_remote_status`: resumen de otros puntos

### `include/config`

Configuración centralizada:

- parámetros de tiempos
- pinout provisional
- identidad del nodo

## Flujo principal

```text
setup()
  -> App::begin()
      -> HAL init
      -> GameLogic init
      -> primer render

loop()
  -> Buttons::update()
  -> LoRaManager::pollReceive()
  -> GameLogic::applyIncomingPacket()
  -> GameLogic::update()
  -> Outputs::apply()
  -> Buzzer::update()
  -> DisplayManager::update()
  -> LoRaManager::sendState() si hay cambios o heartbeat
```

## Relación entre lógica local, UI y LoRa

- La lógica local es autoritativa para el estado del propio punto.
- LoRa distribuye snapshots periódicos del estado local a los demás nodos.
- La UI local se alimenta del estado local y de una tabla de nodos remotos recibidos por LoRa.
- Cada nodo mantiene una visión parcial pero consistente de la red basada en el último snapshot válido recibido.

## Principios de escalabilidad

- Tipos y `structs` preparados para hasta 4 nodos.
- Separación explícita entre estado local y estado remoto.
- Protocolo con `message_type`, `logical_tick` y `checksum`.
- Entornos PlatformIO independientes por nodo.

