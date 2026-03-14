# Máquina de estados

## Estados principales

- `NEUTRAL_IDLE`
- `BLUE_CAPTURING`
- `RED_CAPTURING`
- `BLUE_OWNED`
- `RED_OWNED`
- `BLUE_NEUTRALIZING`
- `RED_NEUTRALIZING`

## Convención

- `BLUE_CAPTURING`: el punto era neutral y el equipo azul está completando la captura inicial
- `RED_CAPTURING`: el punto era neutral y el equipo rojo está completando la captura inicial
- `BLUE_NEUTRALIZING`: azul está neutralizando un punto que poseía rojo
- `RED_NEUTRALIZING`: rojo está neutralizando un punto que poseía azul

El buzzer prolongado al completar dominio se modela como evento/ventana temporal derivada, no como estado principal independiente.

## Diagrama textual

```text
NEUTRAL_IDLE
  -> BLUE_CAPTURING         si azul mantiene pulsado
  -> RED_CAPTURING          si rojo mantiene pulsado

BLUE_CAPTURING
  -> NEUTRAL_IDLE           si azul suelta antes del tiempo requerido
  -> BLUE_OWNED             si azul completa tiempo de captura

RED_CAPTURING
  -> NEUTRAL_IDLE           si rojo suelta antes del tiempo requerido
  -> RED_OWNED              si rojo completa tiempo de captura

BLUE_OWNED
  -> RED_NEUTRALIZING       si rojo mantiene pulsado

RED_OWNED
  -> BLUE_NEUTRALIZING      si azul mantiene pulsado

RED_NEUTRALIZING
  -> BLUE_OWNED             si rojo suelta antes del tiempo requerido
  -> NEUTRAL_IDLE           si rojo completa neutralización

BLUE_NEUTRALIZING
  -> RED_OWNED              si azul suelta antes del tiempo requerido
  -> NEUTRAL_IDLE           si azul completa neutralización
```

## Arquitectura de la reconquista en dos fases

La reconquista total queda modelada como dos fases distintas:

1. neutralización del punto enemigo
2. captura desde neutral

Con ello:

- una reconquista completa son 20 segundos si ambos tiempos se configuran a 10 segundos
- la arquitectura no acopla ambas fases en una sola transición implícita
- los tiempos pueden variar sin romper el modelo

## Salidas derivadas por estado

### `NEUTRAL_IDLE`

- botón azul iluminado
- botón rojo iluminado
- tiras LED apagadas
- buzzer apagado

### Estados de captura o neutralización

- la tira del color activo parpadea
- el buzzer funciona en modo intermitente
- la luz del botón activo se apaga
- permanece iluminado el botón contrario

### Estados dominados

- tira del color dominador fija
- luces de botones apagadas
- buzzer continuo durante la ventana configurada al entrar en el estado

