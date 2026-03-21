# Wiring Final

## Vista logica del nodo

### Logica 3.3V

- ESP32
- LCD12864-06D
- RA-02
- botones
- rail derivado desde buck converter

### Señalizacion y potencia

- LED azul y rojo de estado
- buzzer
- reservas de iluminacion azul/roja de pulsadores y area

Estas salidas quedan previstas para gobernar drivers o MOSFETs externos, no como carga directa sobre GPIO.

## Conexion prevista

- entrada principal desde LiPo 3S
- buck converter para generar el rail logico de 3.3V
- un bus SPI comun entre LCD y LoRa
- `CS` independiente por dispositivo
- `RST` independiente por dispositivo
- masa comun entre logica, radio, display y drivers
- alimentacion 3.3V robusta para logica y radio
- cargas de campo alimentadas desde el rail principal o uno derivado, segun cierre final

## Reglas de montaje final

- mantener rutas SPI cortas y ordenadas
- evitar que las reservas en pines de strapping queden forzadas en el arranque
- separar fisicamente la etapa de potencia del cableado de radio
- no compartir retorno de alta corriente con trazas sensibles del RA-02 si puede evitarse
