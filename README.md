# IOP Dominion

Base de repositorio para un sistema distribuido de captura de puntos estilo airsoft/milsim, montado en maletines tipo Pelican y basado en Arduino Nano + red LoRa.

## Objetivo

Construir un firmware común para varios nodos de juego capaces de:

- gestionar su estado local mediante una máquina de estados formal
- mostrar su estado y progreso en display principal
- mostrar el estado resumido de otros puntos en display secundario
- intercambiar estado entre nodos mediante LoRa
- escalar desde 3 nodos de punto hasta un cuarto nodo de organización
- centralizar la configuración por tiempos, tokens y `node_id`

## Alcance de esta base

Este repositorio inicializa una base real de proyecto, no una demo aislada. Incluye:

- estructura profesional para PlatformIO
- documentación técnica inicial
- configuración por nodo
- primera versión de máquina de estados
- abstracción de hardware para botones, salidas, buzzer, displays y LoRa
- esqueleto de protocolo LoRa extensible
- flujo principal de aplicación desacoplado de `main.cpp`

## Arquitectura general

Capas principales:

- `src/app/`: orquestación de ciclo principal y ensamblado de módulos
- `src/core/`: lógica de dominio, máquina de estados y sistema de tokens
- `src/hal/`: acceso a hardware y librerías de Arduino
- `src/ui/`: composición de pantallas para LCD 16x2
- `include/config/`: configuración centralizada de juego, hardware y nodo
- `include/core/`: tipos, eventos y constantes compartidas
- `docs/`: decisiones, riesgos y contratos técnicos

Flujo resumido:

1. `Buttons` lee entradas con anti-rebote.
2. `GameLogic` actualiza estado local usando `StateMachine` y `TokenSystem`.
3. `Outputs` y `Buzzer` aplican la señalización derivada del estado.
4. `DisplayManager` refresca display principal y display secundario.
5. `LoRaManager` publica snapshots locales y recibe estado remoto.

## Estructura del repositorio

```text
project-root/
  README.md
  AGENTS.md
  .gitignore
  platformio.ini
  docs/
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

## Dependencias

Dependencias base configuradas en `platformio.ini`:

- `marcoschwartz/LiquidCrystal_I2C`
- `sandeepmistry/LoRa`

Motivo:

- `LiquidCrystal_I2C` permite soporte directo para LCD 16x2 con backpack I2C.
- `LoRa` ofrece una base simple y ampliamente usada para módulos SX127x.

## Requisitos de entorno

- VS Code
- extensión PlatformIO IDE
- toolchain AVR instalado por PlatformIO
- hardware objetivo inicial: `Arduino Nano ATmega328P`

## Cómo compilar con PlatformIO

Ejemplos:

```bash
pio run -e node1
pio run -e node2
pio run -e node3
pio run -e admin
```

Subir firmware:

```bash
pio run -e node1 -t upload
```

Monitor serie:

```bash
pio device monitor -b 115200
```

## Cómo configurar cada nodo

La base está preparada para usar el mismo código en todos los maletines y variar solo la configuración:

- `platformio.ini` define entornos `node1`, `node2`, `node3` y `admin`
- cada entorno inyecta `IOP_NODE_ID` y `IOP_NODE_ROLE`
- `include/config/node_config.h` resuelve la identidad del nodo
- `include/config/game_config.h` centraliza tiempos, tokens y cadencias
- `include/config/hardware_config.h` contiene el pinout provisional y parámetros físicos

## Mapa de archivos

- [`platformio.ini`](/c:/Users/erick/Documents/IOP_Dominion/platformio.ini): configuración de build y entornos por nodo
- [`include/config/game_config.h`](/c:/Users/erick/Documents/IOP_Dominion/include/config/game_config.h): tiempos y parámetros de juego
- [`include/config/hardware_config.h`](/c:/Users/erick/Documents/IOP_Dominion/include/config/hardware_config.h): pinout provisional y parámetros de hardware
- [`include/config/node_config.h`](/c:/Users/erick/Documents/IOP_Dominion/include/config/node_config.h): identificación y rol del nodo
- [`src/app/app.cpp`](/c:/Users/erick/Documents/IOP_Dominion/src/app/app.cpp): orquestación principal
- [`src/core/state_machine.cpp`](/c:/Users/erick/Documents/IOP_Dominion/src/core/state_machine.cpp): transición de estados local
- [`src/core/game_logic.cpp`](/c:/Users/erick/Documents/IOP_Dominion/src/core/game_logic.cpp): integración de estado local, remotos y tokens
- [`src/hal/lora_manager.cpp`](/c:/Users/erick/Documents/IOP_Dominion/src/hal/lora_manager.cpp): serialización y E/S LoRa
- [`docs/state-machine.md`](/c:/Users/erick/Documents/IOP_Dominion/docs/state-machine.md): definición de estados y transiciones
- [`docs/protocol-lora.md`](/c:/Users/erick/Documents/IOP_Dominion/docs/protocol-lora.md): contrato del protocolo LoRa

## Roadmap técnico

1. Validar cableado real y compatibilidad eléctrica Nano/SX1278/cargas a 12V.
2. Verificar librería y direccionamiento de ambos LCD I2C en hardware final.
3. Implementar renderizado más rico para barras y layout final de las pantallas.
4. Añadir confirmación de entrega LoRa, reintentos y control de nodos offline.
5. Añadir persistencia de estado y configuración en EEPROM.
6. Incorporar tests de lógica de dominio desacoplados del HAL.

## Riesgos y dudas abiertas

- Compatibilidad eléctrica Nano 5V con el módulo SX1278: muchos módulos LoRa son de lógica 3.3V.
- Cargas a 12V: tiras LED, zumbador y luces de pulsadores no deben ser accionadas directamente desde el Nano.
- Pinout provisional: debe validarse con el maletín final, el tipo de botón iluminado y el módulo LoRa exacto.
- Modelo de tokens: esta base implementa una primera interpretación configurable, pero la regla exacta de victoria debe cerrarse.
- Dos LCD 16x2 limitan bastante la densidad de información; se documenta pantalla única mayor como mejora futura, no como dependencia actual.

## TODO tecnico

- Confirmar si el SX1278 concreto integra regulacion y adaptacion de niveles o si requiere interfaz 3.3V dedicada.
- Validar direcciones I2C reales de los dos LCD del lote de hardware.
- Cerrar la semantica exacta de `token_count`: countdown de dominio, puntuacion o condicion de victoria.
- Revisar si el buzzer de 12V es pasivo o activo para ajustar la estrategia de control y la etapa de potencia.
- Sustituir el pinout provisional por uno validado en esquematico cuando exista hardware definitivo.

## Estado actual de la base

Funcional ya:

- estructura y configuración de proyecto
- máquina de estados inicial
- lectura de botones con anti-rebote básico
- control de salidas y buzzer no bloqueante
- render básico de pantallas
- serialización y esqueleto de envío/recepción LoRa

Pendiente o stub controlado:

- validación de hardware real
- protocolo con ACK/reintentos
- persistencia
- test automatizado
- reglas finales de puntuación y victoria
