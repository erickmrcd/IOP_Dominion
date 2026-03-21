# Bring-up Plan

## Fase 0: boot base

### Accion

- alimentar solo ESP32
- compilar `node1_selftest` o `node1`
- abrir monitor serie

### Esperado

- boot estable
- logs serie a 115200
- si la pantalla esta conectada, banner de arranque

### Fallos tipicos

- reinicios por alimentacion
- pinout mal definido
- puerto serie incorrecto

## Fase 1: perifericos locales

### Accion

- conectar LCD
- conectar botones
- conectar LEDs/buzzer de prueba
- lanzar self-test

### Esperado

- `DISPLAY OK`
- deteccion de ambos botones
- activacion visible de salidas
- test basico del SPI compartido

### Fallos tipicos

- LCD sin inicializar
- botones invertidos o sin masa
- salidas en pin incorrecto

## Fase 2: LoRa minimo

### Accion

- conectar RA-02 en dos nodos
- validar inicializacion local
- probar `SELF_TEST_PING`

### Esperado

- `LORA TX OK`
- sin corrupcion de pantalla al transmitir
- sin reinicios por caida de 3.3V

### Fallos tipicos

- rail 3.3V insuficiente
- `CS` o `RST` cruzados
- antena ausente o mal conectada

## Fase 3: logica local

### Accion

- usar un nodo aislado
- ejecutar secuencia de captura y neutralizacion

### Esperado

- progreso local correcto
- cambio de owner correcto
- tokens drenando cuando corresponde

## Fase 4: sincronizacion distribuida

### Accion

- arrancar 2 o 3 nodos
- observar resumen remoto y expiracion por timeout

### Esperado

- snapshots remotos coherentes
- heartbeats periodicos
- nodos offline marcados tras timeout
