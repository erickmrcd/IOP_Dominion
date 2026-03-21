# Level Shifting

## Situacion actual

Con el hardware final definido para este repositorio, el dominio logico es 3.3V tanto en:

- ESP32
- LCD12864-06D
- RA-02 SX1278

Por tanto, no se plantea traduccion de nivel SPI entre estos tres elementos.

## Donde si hay separacion de potencia

- GPIO ESP32 a 3.3V
- futuras cargas de campo a 12V

Esa separacion no se resuelve con level shifter de logica generico, sino con driver o MOSFET de potencia segun la carga.

## Decision

- no introducir level shifting SPI salvo evidencia fisica contraria
- si en hardware real apareciera un modulo incompatible, documentarlo aqui y encapsular el cambio sin tocar `core/`
