# IOP Dominion

Base de firmware para un sistema distribuido de captura de puntos estilo airsoft/milsim, desplegado en maletines y construido alrededor de un escenario deliberadamente restrictivo:

- Arduino Nano 3.0 compatible a 5V
- una sola pantalla LCD12864-06D 128x64 con controlador ST7565R por SPI a 3.3V
- un modulo SX1278 LoRa por SPI a 3.3V
- mismo bus SPI hardware del Nano compartido entre display y radio
- salidas visuales y sonoras de 12V gobernadas mediante MOSFETs o drivers equivalentes

## Descripcion del proyecto

Cada maletin representa un punto capturable dentro de una red LoRa. Cada nodo ejecuta el mismo firmware base y resuelve:

- logica local de captura, neutralizacion y dominio
- representacion sobria en una LCD 128x64 monocroma
- resumen del estado remoto del resto de nodos
- difusion del estado local por LoRa
- configuracion centralizada de tiempos, tokens, rol y `node_id`

## Limitaciones de hardware asumidas

Este repositorio no intenta escapar de las restricciones. La base se ha construido asumiendo explicitamente:

- el Nano trabaja a 5V
- el ST7565R y el SX1278 trabajan a 3.3V
- el Nano no debe atacar directamente las lineas SPI de 3.3V sin tratamiento de nivel
- las cargas de 12V no deben ir directas a los pines del Nano
- el display y LoRa comparten `MOSI`, `MISO` y `SCK`, con `CS` independiente para cada periferico
- la UI debe ser contenida en RAM y por eso se usa modo de texto directo sobre la pantalla, no una interfaz pesada

## Arquitectura general

Capas del firmware:

- `src/app/`: ensamblado del sistema y ciclo principal
- `src/core/`: logica de juego, scheduler, maquina de estados y tokens
- `src/hal/`: botones, salidas, buzzer, display, LoRa y arranque seguro
- `src/ui/`: layout textual 128x64
- `include/config/`: parametros de juego, hardware, nodo y pinout
- `include/core/`: tipos, eventos, constantes y contrato del protocolo
- `docs/`: decisiones de arquitectura, riesgos electricos y TODOs tecnicos

Flujo resumido:

1. `Scheduler` marca ticks de entrada, logica, pantalla y heartbeat.
2. `Buttons` actualiza el anti-rebote.
3. `GameLogic` aplica la maquina de estados y el sistema de tokens.
4. `Outputs` y `Buzzer` reflejan la senalizacion local.
5. `DisplayManager` dibuja una vista 16x8 en la LCD12864.
6. `LoRaManager` publica snapshots y recibe estado remoto usando el SPI compartido.

## Estructura del repositorio

```text
project-root/
  README.md
  AGENTS.md
  .gitignore
  platformio.ini
  docs/
    architecture.md
    hardware.md
    power-domains.md
    level-shifting.md
    protocol-lora.md
    state-machine.md
    ui-layout.md
    wiring.md
    backlog.md
  include/
    config/
    core/
  src/
    app/
    core/
    hal/
    ui/
    main.cpp
  test/
  examples/
```

## Requisitos electricos clave

- tres dominios electricos: `12V`, `5V`, `3.3V`
- masa comun obligatoria entre logica, radio, display y etapa de potencia
- adaptacion de nivel obligatoria o al menos validada para `MOSI`, `SCK`, `CS`, `RST`, `DC` y cualquier otra salida del Nano que llegue a perifericos de 3.3V
- fuente de `3.3V` externa y suficiente para display y SX1278; no asumir que el Nano cubre el peor caso de TX del radio
- tiras LED, iluminacion de pulsadores y buzzer de `12V` gobernados con MOSFETs o drivers equivalentes

## Riesgos tecnicos

- el perfil de inicializacion exacto del LCD12864-06D puede variar aunque el controlador sea ST7565R
- algunos level shifters degradan la senal SPI a frecuencias altas; por eso la base usa frecuencias conservadoras
- muchos breakouts SX1278 no toleran 5V logicos y tampoco deben alimentarse desde una salida 3.3V debil
- la pantalla y LoRa comparten bus SPI, por lo que cualquier error de `CS` o tiempos puede provocar colisiones

## Dependencias de PlatformIO

Definidas en [platformio.ini](/c:/Users/erick/Documents/IOP_Dominion/platformio.ini):

- `olikraus/U8g2`
- `sandeepmistry/LoRa`

Suposiciones de esta base:

- `U8g2` se usa en modo `U8x8`, que escribe directamente a pantalla y evita un framebuffer completo en RAM.
- el LCD12864-06D se mapea provisionalmente a un perfil ST7565 soportado por U8g2. Si el modulo real requiere otro perfil, el ajuste queda encapsulado en [display_manager.cpp](/c:/Users/erick/Documents/IOP_Dominion/src/hal/display_manager.cpp).

## Como compilar

```bash
pio run -e node1
pio run -e node2
pio run -e node3
pio run -e admin
```

Subida:

```bash
pio run -e node1 -t upload
```

Monitor:

```bash
pio device monitor -b 115200
```

## Como configurar `node_id`

La base esta preparada para usar el mismo firmware en todos los nodos:

- `platformio.ini` inyecta `IOP_NODE_ID` y `IOP_NODE_ROLE` por entorno
- [node_config.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/node_config.h) expone la identidad del nodo
- [game_config.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/game_config.h) centraliza tiempos y tokens
- [pinout_config.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/pinout_config.h) contiene el pinout provisional
- [hardware_config.h](/c:/Users/erick/Documents/IOP_Dominion/include/config/hardware_config.h) contiene restricciones y supuestos fisicos

## Que es funcional ya

- estructura completa para VS Code + PlatformIO
- maquina de estados minima con captura, neutralizacion y senal de captura completada
- scheduler por ticks
- botones con anti-rebote simple
- control abstracto de salidas y buzzer
- display manager para una sola pantalla 128x64 monocroma sobre SPI
- esqueleto LoRa con protocolo binario, `node_id`, `logical_tick` y checksum
- documentacion tecnica de buses, dominios de potencia y adaptacion de niveles

## Que queda como stub o pendiente

- validacion del perfil exacto del LCD12864-06D en hardware real
- verificacion de la etapa de level shifting elegida
- confirmacion de consumo y dimensionado de la fuente 3.3V
- ACK, reintentos y gestion avanzada de obsolescencia de paquetes
- persistencia, watchdog, tests de integracion y nodo de organizacion con funciones activas

## Roadmap por fases

1. Fase de banco: validar pinout, fuente 3.3V, stage MOSFET y coexistencia SPI display + SX1278.
2. Fase de bring-up: arrancar display, botones, salidas y radio por separado.
3. Fase de red: comprobar snapshots LoRa y timeouts remotos.
4. Fase de juego: ajustar tiempos, tokens, senalizacion y UI final.
5. Fase de robustez: persistencia, watchdog, telemetria y pruebas de fallos.

## TODO tecnico critico

- confirmar el perfil U8g2 exacto para el LCD12864-06D del lote final
- validar si la adaptacion de nivel elegida soporta SPI compartido a la frecuencia configurada
- cerrar el esquema de alimentacion 12V -> 5V y 12V -> 3.3V
- medir corriente real del SX1278 en TX y del conjunto de cargas de 12V
- decidir semantica final de `token_count` en reglas de juego
