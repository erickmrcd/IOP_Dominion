# Maquina de estados

## Estados principales

- `NEUTRAL_IDLE`
- `BLUE_CAPTURING`
- `RED_CAPTURING`
- `BLUE_NEUTRALIZING`
- `RED_NEUTRALIZING`
- `CAPTURE_COMPLETE_SIGNAL`
- `BLUE_OWNED`
- `RED_OWNED`

`ERROR_OR_DEGRADED_MODE` no se modela como estado de juego en esta primera base. Se trata como condicion ortogonal del nodo.

## Semantica

- `BLUE_CAPTURING`: azul intenta conquistar un punto neutral
- `RED_CAPTURING`: rojo intenta conquistar un punto neutral
- `BLUE_NEUTRALIZING`: azul intenta neutralizar un punto rojo
- `RED_NEUTRALIZING`: rojo intenta neutralizar un punto azul
- `CAPTURE_COMPLETE_SIGNAL`: ventana temporal de aviso tras dominar un punto

## Diagrama textual

```text
NEUTRAL_IDLE
  -> BLUE_CAPTURING            si boton azul permanece pulsado
  -> RED_CAPTURING             si boton rojo permanece pulsado

BLUE_CAPTURING
  -> NEUTRAL_IDLE              si azul suelta antes del tiempo
  -> CAPTURE_COMPLETE_SIGNAL   si azul completa captura

RED_CAPTURING
  -> NEUTRAL_IDLE              si rojo suelta antes del tiempo
  -> CAPTURE_COMPLETE_SIGNAL   si rojo completa captura

CAPTURE_COMPLETE_SIGNAL
  -> BLUE_OWNED                si el propietario retenido es azul y vence el temporizador
  -> RED_OWNED                 si el propietario retenido es rojo y vence el temporizador

BLUE_OWNED
  -> RED_NEUTRALIZING          si rojo mantiene pulsado

RED_OWNED
  -> BLUE_NEUTRALIZING         si azul mantiene pulsado

BLUE_NEUTRALIZING
  -> RED_OWNED                 si azul suelta antes del tiempo
  -> NEUTRAL_IDLE              si azul completa neutralizacion

RED_NEUTRALIZING
  -> BLUE_OWNED                si rojo suelta antes del tiempo
  -> NEUTRAL_IDLE              si rojo completa neutralizacion
```

## Temporizadores

- captura inicial: `10 s` por defecto
- neutralizacion: `10 s` por defecto
- senal de captura completada: `10 s` por defecto
- token: `9 s` por defecto

Todos quedan centralizados en `include/config/game_config.h`.

## Reconquista en dos fases

La reconquista completa queda expresada como:

1. neutralizacion del punto enemigo
2. nueva captura desde neutral

No se colapsa en una sola accion de 20 s. Esa decision queda reflejada tanto en documentacion como en codigo.

## Salidas derivadas

### `NEUTRAL_IDLE`

- luz pulsador azul encendida
- luz pulsador rojo encendida
- tiras apagadas
- buzzer apagado

### estados de captura o neutralizacion

- la tira del color activo parpadea
- el buzzer va a pulsos
- la luz del pulsador activo se apaga
- se mantiene iluminado solo el pulsador contrario

### `CAPTURE_COMPLETE_SIGNAL`

- tira del color propietario fija
- luces de pulsadores apagadas
- buzzer fijo

### `BLUE_OWNED` / `RED_OWNED`

- tira del color dominador fija
- luces de pulsadores apagadas
- buzzer apagado
