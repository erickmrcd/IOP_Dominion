# IOP Dominion

Firmware base para nodos de juego distribuidos con ESP32, LCD12864-06D y LoRa RA-02, orientado a captura de puntos, modos de juego escalables y cálculo local de estado global a partir de snapshots replicados.

Esta rama (`main`) representa la base de los **nodos de campo**.  
El **nodo de organización** se desarrolla en una rama separada y no es necesario para que la red de juego funcione.

---

## Hardware base por nodo

Cada nodo de juego está planteado sobre el siguiente hardware:

- ESP32 DevKit clásico con USB-C y CP2102
- LCD12864-06D monocroma 128x64 SPI con controlador ST7565R
- LoRa Ai-Thinker RA-02 con SX1278 a 433 MHz
- batería LiPo 3S como alimentación principal
- bus SPI compartido entre pantalla y LoRa
- salidas de campo previstas mediante MOSFET o driver externo

---

## Principios del sistema

- cada nodo conserva autoridad sobre su estado físico local
- la máquina de estados local no contiene reglas globales de partida
- el estado global se deriva a partir de snapshots replicados de los nodos activos
- la red es degradable: si LoRa falla, el punto local sigue siendo jugable
- el nodo de organización futuro es compatible con esta arquitectura, pero no es obligatorio

---

## Alcance actual de esta rama

Esta rama está orientada a:

- nodos de captura de campo
- lógica local de punto
- capa distribuida básica
- modos de juego escalables
- número variable de nodos activos
- topología configurable
- selector local de modo cuando no exista nodo de organización

No está orientada a:

- HMI táctil de organización
- panel de control grande
- interfaz de árbitro
- consola de supervisión avanzada

Eso se desarrolla en una rama separada.

---

## Modos de juego

Actualmente el firmware contempla los siguientes modos:

- `DOMINATION_SIMPLE` — base funcional
- `CONQUEST_SUPERIORITY` — base funcional con cálculo de superioridad global
- `KING_OF_THE_HILL` — base estructural / implementación parcial
- `RUSH_OR_SECTOR` — base estructural / implementación parcial

---

## Escalabilidad

La arquitectura no asume un número fijo de tres nodos.

Soporta:

- máximo interno configurable de nodos (`MAX_NODES`, actualmente planteado en `8`)
- nodos activos definidos por partida mediante `active_node_count`
- topología configurable
- nodos especiales o dependencias según modo de juego

El despliegue actualmente previsto y documentado sigue siendo:

- 3 nodos de juego
- posible nodo organizador futuro, desarrollado aparte

---

## Arquitectura del repositorio

- `src/app/` — orquestación general, arranque, runtime, selector local y self-test
- `src/board/` — bring-up físico y autotest
- `src/core/` — máquina de estados local, lógica local, tokens, capa distribuida, configuración de partida y motor de modos
- `src/hal/` — SPI compartido, display, LoRa, botones, salidas, buzzer y LEDs
- `src/ui/` — pantallas para LCD 128x64, incluida la pantalla de selección de modo
- `include/config/` — configuración centralizada de nodo, hardware, pinout y flags
- `include/core/` — tipos, eventos, protocolo y constantes
- `docs/` — arquitectura, protocolo, modos, topología, bring-up y backlog

---

## Capa distribuida

### Implementado ya

- tabla remota en memoria con estados `Fresh`, `Stale` y `Offline`
- heartbeat periódico
- snapshot inmediato por cambio local relevante
- cálculo local de estado global derivado
- detección básica de nodos remotos no actualizados
- soporte estructural para resumen de configuración de partida en mensajes de estado
- detección de mismatch de configuración entre nodos como base diagnóstica

### No implementado aún

- consenso fuerte
- nodo maestro obligatorio
- reconciliación automática completa de configuración entre nodos
- sincronización completa desde nodo organizador
- ACK/reintentos globales endurecidos

---

## Selector local de modo

Si `IOP_ENABLE_LOCAL_MODE_SELECTOR=1`, el nodo puede abrir un selector local de configuración.

### Apertura del selector

- automática en arranque si `IOP_LOCAL_MODE_SELECTOR_AUTOSTART=1`
- en runtime manteniendo ambos botones durante `kModeSelectorHoldOpenMs`, siempre que:
  - el punto esté en `NEUTRAL_IDLE`
  - no exista un organizador imponiendo control

### Desde el selector local se puede

- elegir modo de juego
- elegir número de nodos activos
- revisar el `node_id` local
- confirmar la configuración local

### Limitación actual

La selección se usa localmente y puede anunciarse por radio en mensajes de configuración, pero todavía **no existe reconciliación automática completa entre todos los nodos**.

---

## Configuración por nodo

Entornos principales de PlatformIO:

- `node1`
- `node2`
- `node3`
- `node1_selftest`

Si la rama todavía conserva un entorno `organizer` por arrastre estructural, debe considerarse **provisional** y no representa el nodo de organización final, que se desarrolla en otra rama.

Archivos principales de configuración:

- [`include/config/node_config.h`](include/config/node_config.h)
- [`include/config/pinout_config.h`](include/config/pinout_config.h)
- [`include/config/feature_flags.h`](include/config/feature_flags.h)
- [`include/config/app_config.h`](include/config/app_config.h)

---

## Compilación

```bash
pio run -e node1
pio run -e node2
pio run -e node3
pio run -e node1_selftest
pio test -e native_test