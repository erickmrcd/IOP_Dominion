# Power

Actualización de montaje del 2026-10-12: el usuario no ha identificado un convertidor en su nodo. El buck de 3,3 V descrito aquí es un requisito de diseño pendiente de instalar y medir, no un componente cuya presencia o funcionamiento estén confirmados. Ver [guía completa de conexiones](wiring-node-assembly.md) y [láminas imprimibles](diagrams/node-wiring-2026-10-12.pdf). La guía contempla alimentar el DevKit por 3V3/GND tras verificar la placa concreta, aislar OUT+ del buck al probar por USB y confirmar tensiones de relés y cargas antes de conectar su potencia.

## Fuente principal decidida

La alimentacion principal del nodo se asume como bateria LiPo 3S.

Valores de diseño:

- nominal: `11.1V`
- maxima en carga completa: `12.6V`
- el sistema debe dimensionarse contra `12.6V`, no contra una fuente fija de `11.1V`

## Dominios de alimentacion

### Principal LiPo 3S

Rail de entrada bruto:

- `11.1V` nominal
- `12.6V` maximo real
- tension variable durante descarga

### Rail logico 3.3V

Debe obtenerse mediante buck converter / step-down validado antes de alimentar:

- ESP32
- LCD12864-06D
- RA-02
- logica de control

No se debe asumir conexion directa de la bateria al ESP32 sin validacion electrica expresa.

### Rail de potencia / cargas

Las cargas futuras pueden depender:

- del rail principal LiPo 3S
- o de un rail derivado segun el diseño final

En ambos casos, su conmutacion se plantea mediante MOSFET o driver externo.

## Reglas de diseño

- masa comun obligatoria entre rail principal, rail logico y etapa de potencia
- no alimentar el RA-02 desde un rail 3.3V debil o ruidoso
- no sacar cargas de campo directas desde GPIO del ESP32
- usar buck converter para el rail logico
- usar driver o MOSFET para cualquier salida final

## Riesgos de undervoltage

La LiPo 3S no entrega un voltaje fijo:

- en descarga puede caer lo suficiente para provocar brownout si el buck o el cableado no tienen margen
- el RA-02 puede acentuar caidas por sus picos de corriente en TX
- una bateria baja puede dar errores intermitentes antes de un fallo total visible

## Proteccion basica necesaria

- proteccion de polaridad
- fusible o limitacion equivalente en la entrada principal
- interruptor general o punto de corte accesible
- desacoplo correcto en rail logico y radio

## Primer encendido

Antes de alimentar el nodo completo:

- ajustar y medir el buck converter sin la placa conectada
- verificar polaridad
- verificar que el rail logico es estable y esta dentro de 3.3V
- conectar primero la logica base
- conectar display y LoRa solo despues de confirmar el rail logico

## RA-02

Puntos criticos:

- picos de corriente en TX
- caidas de tension en cables finos o railes pobres
- sensibilidad a ruido de alimentacion

## Recomendacion de validacion

- medir 3.3V durante `LoRa.begin()`
- medir 3.3V durante TX repetido
- validar temperatura y estabilidad del buck/regulador

## Nota sobre level shifting

Entre ESP32, LCD y RA-02 no se espera traduccion de niveles SPI porque todo el dominio logico es 3.3V. La separacion relevante aqui es entre la logica de 3.3V y las cargas futuras alimentadas desde la LiPo 3S o un rail derivado.
