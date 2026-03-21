# IOP Dominion

Base de firmware para un sistema distribuido de captura de puntos con 3 nodos principales y posible 4º nodo de organizacion, ya alineado al hardware final encargado.

Hardware fijado para todos los nodos:

- ESP32 DevKit clasico con USB-C y CP2102
- LCD12864-06D monocroma 128x64 SPI con controlador ST7565R
- LoRa Ai-Thinker RA-02 con SX1278 a 433 MHz
- bateria LiPo 3S como alimentacion principal del nodo
- un unico bus SPI compartido entre pantalla y LoRa
- salidas de campo previstas mediante MOSFET o driver externo, no directas desde el ESP32

## Objetivo del repo

Dejar una base mantenible y casi plug&play para que, cuando llegue el material, el trabajo sea:

1. cablear segun documentacion
2. validar el pinout provisional en bancada
3. ejecutar bring-up y self-test
4. continuar la logica final sin rehacer arquitectura

## Arquitectura

- `src/app/`: orquestacion general, boot, runtime y modo self-test
- `src/board/`: bring-up fisico y autotest/manual test
- `src/core/`: maquina de estados, logica de juego, tokens y scheduler
- `src/hal/`: SPI compartido, display, LoRa, botones, salidas, buzzer y LEDs de estado
- `src/ui/`: pantallas sobrias para 128x64 en texto directo
- `include/config/`: configuracion centralizada de nodo, hardware, pinout y flags
- `include/core/`: tipos, eventos y protocolo LoRa
- `docs/`: arquitectura, cableado, potencia, protocolo, bring-up y backlog
- `test/`: base para tests unitarios de modulos core y pruebas de bancada

## Estructura principal

```text
repo/
  README.md
  AGENTS.md
  platformio.ini
  docs/
  include/
    config/
    core/
  src/
    app/
    board/
    core/
    hal/
    ui/
    main.cpp
  test/
  examples/
```

## Configuracion por nodo

El firmware base es comun. La seleccion de nodo se hace por entorno de PlatformIO:

- `node1`
- `node2`
- `node3`
- `organizer`
- `node1_selftest`

La configuracion efectiva vive en:

- [node_config.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/node_config.h)
- [pinout_config.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/pinout_config.h)
- [feature_flags.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/feature_flags.h)

## Compilacion

Comandos previstos:

```bash
pio run -e node1
pio run -e node2
pio run -e node3
pio run -e organizer
pio run -e node1_selftest
pio test -e native_test
```

Monitor serie:

```bash
pio device monitor -b 115200
```

## Bring-up recomendado

Secuencia resumida:

1. Fase 0: boot del ESP32, Serial activo y pantalla de arranque.
2. Fase 1: test local de LCD, botones, LEDs/buzzer y arbitraje del SPI compartido.
3. Fase 2: inicializacion LoRa y ping simple entre dos nodos.
4. Fase 3: logica local de captura sin red completa.
5. Fase 4: sincronizacion distribuida entre nodos.

Detalle completo en [bringup-plan.md](/c:/Users/erick/Documents/IOP_Dominion/docs/bringup-plan.md).

## Estado actual

Preparado ya:

- pinout centralizado para ESP32
- perfil de nodo centralizado
- bus SPI compartido encapsulado en `hal/spi_bus`
- display encapsulado y desacoplado de la logica
- LoRa encapsulado y separado del protocolo
- maquina de estados explicita
- modo self-test de arranque por flag o manteniendo ambos botones
- documentacion tecnica orientada a bancada y montaje final
- base para tests unitarios nativos del nucleo

Pendiente de validacion fisica:

- confirmar el perfil exacto del LCD12864-06D dentro de U8g2
- validar el pinout provisional con el DevKit y el lote real
- confirmar el comportamiento de los pines reservados con funcion de strapping del ESP32
- medir estabilidad de la alimentacion 3.3V bajo TX del RA-02
- validar el buck converter y la secuencia de primer encendido con LiPo 3S
- cerrar la etapa definitiva de MOSFET/drivers para cargas a 12V

Pendiente de implementacion funcional completa:

- intercambio LoRa multi-nodo robusto con estrategia de reintentos/ACK si se necesitara
- reglas finales de juego y telemetria de organizacion
- pruebas de integracion completas con hardware real
- watchdog, persistencia y endurecimiento de fallos

## Riesgos y notas

- El wrapper de pantalla usa por defecto `U8X8_ST7565_ERC12864_4W_HW_SPI`, documentado como perfil provisional.
- Las salidas reservadas futuras usan pines que deben validarse en bancada antes de conectarlas a etapas definitivas.
- El nodo se alimenta desde LiPo 3S; la logica va por buck a 3.3V y la etapa de potencia queda separada.

## Documentacion clave

- [architecture.md](/c:/Users/erick/Documents/IOP_Dominion/docs/architecture.md)
- [hardware-final.md](/c:/Users/erick/Documents/IOP_Dominion/docs/hardware-final.md)
- [pinout.md](/c:/Users/erick/Documents/IOP_Dominion/docs/pinout.md)
- [wiring-bench.md](/c:/Users/erick/Documents/IOP_Dominion/docs/wiring-bench.md)
- [wiring-final.md](/c:/Users/erick/Documents/IOP_Dominion/docs/wiring-final.md)
- [power.md](/c:/Users/erick/Documents/IOP_Dominion/docs/power.md)
- [lora-protocol.md](/c:/Users/erick/Documents/IOP_Dominion/docs/lora-protocol.md)
- [state-machine.md](/c:/Users/erick/Documents/IOP_Dominion/docs/state-machine.md)
- [ui-layout.md](/c:/Users/erick/Documents/IOP_Dominion/docs/ui-layout.md)
- [troubleshooting.md](/c:/Users/erick/Documents/IOP_Dominion/docs/troubleshooting.md)
