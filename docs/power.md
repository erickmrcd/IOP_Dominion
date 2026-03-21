# Power

## Dominios previstos

### 3.3V logica

Alimenta:

- ESP32
- LCD12864-06D
- RA-02
- logica de control

### 12V campo

Reservado para:

- tiras LED
- iluminacion de pulsadores
- buzzer de mayor potencia si aplica

## Reglas

- masa comun obligatoria entre 3.3V y 12V
- no alimentar el RA-02 desde una fuente 3.3V debil
- no sacar cargas de campo directas desde GPIO del ESP32
- usar driver o MOSFET para cualquier carga final

## RA-02

Puntos criticos:

- picos de corriente en TX
- caidas de tension en cables finos o railes pobres
- sensibilidad a ruido de alimentacion

## Recomendacion de validacion

- medir 3.3V durante `LoRa.begin()`
- medir 3.3V durante TX repetido
- validar temperatura y estabilidad del regulador

## Nota sobre level shifting

Entre ESP32, LCD y RA-02 no se espera traduccion de niveles SPI porque todo el dominio logico es 3.3V. La separacion relevante aqui es entre la logica de 3.3V y las cargas futuras de 12V.
