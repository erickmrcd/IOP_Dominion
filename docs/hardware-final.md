# Hardware Final

## Nodo base

Hardware fijo por nodo:

- ESP32 DevKit clasico con USB-C
- chip USB-serie CP2102
- headers laterales
- LCD12864-06D monocroma 128x64 SPI con ST7565R
- modulo LoRa Ai-Thinker RA-02 con SX1278 a 433 MHz
- alimentacion principal mediante bateria LiPo 3S

## Topologia de sistema

- 3 nodos principales de juego
- mismo firmware base para todos
- posible 4º nodo de organizacion en futuro

## Rol de cada componente

- ESP32: control local, UI, manejo de entradas, radio y scheduler
- LCD12864-06D: UI textual sobria de estado local y remoto
- RA-02: intercambio de estado distribuido entre nodos
- LiPo 3S: rail principal de energia del nodo
- buck converter: generacion del rail logico estable para 3.3V
- salidas LED/buzzer/reservas: señalizacion local, siempre por etapa externa cuando haya potencia

## Limitaciones conocidas

- el perfil exacto del LCD dentro de U8g2 es provisional hasta validacion fisica
- el RA-02 requiere una alimentacion 3.3V estable y con margen de corriente
- la LiPo 3S debe tratarse como `12.6V` maxima real, no como `11.1V` fija
- no se asume conexion directa de la LiPo al ESP32 sin validacion
- las cargas definitivas no deben salir directas del ESP32
- algunos pines reservados del ESP32 deben validarse por su papel de strapping

## No negociable

- no cambiar a otra plataforma
- no separar firmware por nodo en ramas distintas
- no romper el bus SPI compartido con acceso desordenado
