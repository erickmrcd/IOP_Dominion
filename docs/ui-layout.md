# UI Layout

## Cambio de foco de la rama

Esta rama ya no describe una UI 128x64 de nodo de campo como interfaz principal.

## Interfaz objetivo

- HMI tactil grande
- varias vistas
- navegacion desacoplada del modelo
- backend provisional `hmi_stub`
- backend futuro probable: LVGL

## Pantallas principales

- `Dashboard`
- `Mode Select`
- `Match Config`
- `Node Monitor`
- `Global Status`
- `Confirm`

## Criterios visuales

- sobria
- estructurada
- sin animaciones innecesarias
- lista para sustituir el backend sin tocar el modelo
