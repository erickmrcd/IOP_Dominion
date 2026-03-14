# Backlog técnico

## Prioridad alta

- validar compatibilidad eléctrica Nano 5V con SX1278 real
- definir etapa de potencia para luces, tiras LED y buzzer 12V
- cerrar semántica final del sistema de tokens y condiciones de victoria
- añadir estrategia de detección de nodos offline y telemetría de enlace
- probar la máquina de estados con hardware real y pulsación prolongada

## Prioridad media

- persistencia de estado y configuración en EEPROM
- anti-rebote más robusto y trazabilidad de pulsaciones
- ACK, reintentos y deduplicación en LoRa
- tests unitarios para máquina de estados y tokens
- simulador o harness de eventos para pruebas sin hardware

## Mejoras futuras

- nodo de organización con consola de estado global
- pantalla única mayor como opción futura documentada
- menú local de configuración
- alarmas diferenciadas por evento
- perfiles de juego y presets

## Ideas explícitamente fuera de esta base inicial

- introducir hardware no solicitado como requisito
- depender de conectividad externa
- convertir el nodo de organización en requisito para la operación básica

