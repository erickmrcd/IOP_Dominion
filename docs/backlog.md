# Backlog tecnico

## Prioridad alta

- validar la coexistencia real de LCD ST7565R y SX1278 en el SPI compartido
- seleccionar y validar la etapa de level shifting
- cerrar etapa MOSFET para las cinco cargas de 12V
- probar el perfil de display U8g2 elegido y ajustar si el modulo real lo exige
- medir consumo del radio en TX y de las cargas para cerrar alimentacion

## Prioridad media

- persistencia en EEPROM para configuracion y estado relevante
- watchdog y recuperacion ante cuelgue
- ACK, reintentos y deduplicacion LoRa
- test de integracion con dos o tres nodos reales
- harness de simulacion para la maquina de estados

## Mejoras futuras

- nodo de organizacion con pantalla o consola de estado global
- telemetria de enlace y contador de paquetes perdidos
- tolerancia a fallos y rejoin de nodos
- perfiles de juego configurables

## Fuera de esta base

- cambiar el microcontrolador por otro mas grande
- introducir reles como solucion principal
- sustituir la pantalla por una TFT a color
