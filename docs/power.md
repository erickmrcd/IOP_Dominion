# Power

## Estado de esta rama

La alimentacion final del nodo organizador no esta cerrada todavia.

## Reglas que si aplican

- toda la logica del organizador sigue en `3.3V`
- el modulo LoRa requiere una `3.3V` estable
- no asumir alimentacion directa de cargas desde el MCU
- cualquier carga externa futura debe tratarse con driver o etapa dedicada

## Lo que no debe asumirse en esta rama

- LiPo 3S como decision final del organizador
- rail final del panel HMI
- convertidor final del conjunto HMI + LoRa

## Tareas pendientes

- definir fuente principal del organizador
- dimensionar rail del panel HMI real
- validar consumo simultaneo HMI + LoRa en TX
