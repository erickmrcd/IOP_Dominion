# Esquema de montaje para replicar los nodos de campo

Referencia: 2026-10-12. Compatible con `include/config/pinout_config.h` actual; no cambia GPIO ni firmware. Esquema por nombres de señal, no por posición física de patillas del DevKit.

Láminas para abrir en navegador e imprimir en horizontal:

- [Alimentación, entradas y resistencias](diagrams/node-power-inputs.svg).
- [ESP32, LCD, radio y salidas](diagrams/node-peripherals.svg).

El usuario indica que todavía no ha identificado un convertidor en su montaje. El buck es un componente necesario del diseño, pendiente de instalar y medir. Los pulsadores llevan bloques NO y X; se conoce la función del contacto NO, pero la tensión de su lámpara y la electrónica de los módulos de relé siguen pendientes. Por tanto, se pueden preparar señales y contactos; las ramas de potencia marcadas como pendientes se conectan después de identificar sus componentes.

## 1. Batería y distribución

La batería LiPo 3S entrega 11,1 V nominales y hasta 12,6 V cargada. El ESP32, el LCD y el RA-02 trabajan en el dominio de 3,3 V del proyecto.

```text
Batería + -> fusible próximo a batería -> protección de polaridad
          -> interruptor general -> protección de descarga 3S -> +BAT protegido

+BAT protegido -> IN+ del convertidor buck
Batería -      -> IN- del convertidor buck -> barra GND común

OUT+ buck, ajustado y medido a 3,3 V -> desconexión de salida -> barra +3V3
OUT- buck                          -> barra GND común

Barra +3V3 -> ESP32 3V3, LCD VDD, RA-02 VCC y los cuatro pull-ups
Barra GND  -> ESP32 GND, LCD GND, RA-02 GND y retorno de los contactos NO

+BAT protegido -> alimentación de cargas/relés SOLO si sus especificaciones
                  admiten todo el rango real de la batería.
                  Si requieren otra tensión, necesitan su propio regulador.
```

Se presupone un buck no aislado: entrada negativa y salida negativa comparten masa. Si se usa otro tipo, revisar el esquema antes del montaje. Llevar los retornos de bobinas y cargas a la distribución de masa, evitando que su corriente atraviese los cables finos de los contactos, del LCD o de la radio.

**Convertidor necesario:** entrada compatible con LiPo 3S, incluidos 12,6 V; salida regulada de 3,3 V. Como objetivo inicial de dimensionado, reservar al menos 1 A continuo real para la electrónica, sujeto al consumo de la retroiluminación y a las medidas durante radio TX. La cifra anunciada de un módulo no garantiza su corriente continua dentro de la caja. No incluir bobinas, lámparas de potencia ni buzzer en este presupuesto de lógica.

**Entrada del DevKit:** este dibujo contempla alimentación externa por **3V3 y GND**, no por VIN/5V. Confirmar que la placa concreta admite esta entrada y revisar su regulador antes de conectar. No aplicar 3,3 V a VIN esperando obtener 3,3 V internos. No aplicar la batería directamente a 3V3, VIN/5V, GPIO, LCD o LoRa.

**USB:** usar una única fuente para el DevKit. Para programar por USB, desconectar la batería y **aislar también OUT+ del buck de la barra +3V3**, mediante conector extraíble o puente previsto para ello. Cortar únicamente IN+ no evita realimentar un convertidor apagado desde USB. En esa prueba, la barra puede recibir 3,3 V del DevKit, con las cargas de potencia desconectadas y sin asumir capacidad suficiente para radio TX y retroiluminación. Para funcionar con buck externo, retirar el USB. Alimentación externa y USB simultáneos requieren un circuito de selección/aislamiento verificado para la placa concreta.

El fusible se dimensiona según corriente total, sección de cable y cargas, todavía desconocidas. La protección de descarga debe ser adecuada para esa LiPo 3S; el firmware actual no sustituye un corte por batería baja. Cargar con cargador compatible con LiPo 3S y balanceo.

## 2. Las cuatro resistencias de 10 kΩ

Cada resistencia es una derivación independiente entre +3V3 y la entrada. Colocarlas junto al ESP32 o en la placa de distribución de lógica. No hay una sola resistencia compartida ni se colocan en serie con el cable de señal.

| Resistencia | Extremo 1 | Extremo 2, unido directamente al periférico |
|---|---|---|
| PU-C1, 10 kΩ | +3V3 | GPIO34 y C1 del teclado |
| PU-C2, 10 kΩ | +3V3 | GPIO35 y C2 del teclado |
| PU-AZUL, 10 kΩ | +3V3 | GPIO36 / VP y un borne del contacto NO azul |
| PU-ROJO, 10 kΩ | +3V3 | GPIO39 / VN y un borne del contacto NO rojo |

GPIO34/35/36/39 son solo entrada y no tienen pull-up interno. C3/GPIO32 ya utiliza pull-up interno en el firmware. R2/GPIO33 es una fila de escaneo y no lleva resistencia adicional. Resistencias de 10 kΩ de 1/4 W son suficientes para estos pull-ups (disipan aproximadamente 1,1 mW al cerrar el contacto).

## 3. Pulsadores: contacto NO y lámpara X

Para **cada** pulsador:

```text
+3V3 ----[ 10 kΩ ]----+---- GPIO36/VP (azul) o GPIO39/VN (rojo)
                     |
                  borne NO
                     /   contacto normalmente abierto
                  borne NO
                     |
                    GND del ESP32 / barra GND común
```

Usar los dos bornes del bloque **NO**. Su orientación no importa en un contacto seco. Al soltar, la entrada debe medir aproximadamente 3,3 V respecto a GND del ESP32; al pulsar, aproximadamente 0 V. El positivo de alimentación llega a la señal a través del pull-up; poner +3V3 y GND directamente en los dos bornes NO causaría un cortocircuito al pulsar.

El bloque **X / X1-X2** es el circuito de la lámpara identificado en la documentación del montaje. No conectarlo al GPIO36/39 ni usarlo como contacto de lectura. Dejarlo sin conexión hasta leer su tensión nominal. Si es LED, comprobar también polaridad y si incorpora limitación de corriente. La inscripción NO o X por sí sola no determina la tensión de la lámpara.

Cuando se confirme la lámpara, su alimentación puede pasar por el relé del grupo de luz correspondiente. Si hay varias lámparas en un grupo, conectarlas en paralelo solo cuando todas tengan la misma tensión admisible y la etapa soporte su corriente total. Los grupos GPIO16/17 siguen el estado de juego; la iluminación de pulsadores no tiene salidas independientes en el firmware actual.

## 4. Teclado matricial 4×3

| Línea lógica | GPIO | Observación |
|---|---:|---|
| C1 | 34 | Pull-up externo de 10 kΩ a +3V3 |
| C2 | 35 | Pull-up externo de 10 kΩ a +3V3 |
| C3 | 32 | Pull-up interno del firmware |
| R1: 1, 2, 3 | 13 | Conexión directa |
| R2: 4, 5, 6 | 33 | Conexión directa; antiguo BUZZER_2 retirado |
| R3: 7, 8, 9 | 21 | Conexión directa |
| R4: *, 0, # | 22 | Conexión directa |

Un teclado pasivo de siete hilos no lleva VCC ni GND dedicados: sus siete hilos son cuatro filas y tres columnas. No conectar ninguno a la batería. El orden del conector puede variar; identificarlo por continuidad con el teclado aislado, pulsando teclas conocidas. No asumir que los siete hilos salen ordenados R1…R4/C1…C3.

El firmware pone una sola fila a nivel bajo durante su lectura y deja las demás en alta impedancia. No unir filas a GND permanente ni añadirles pull-ups. Validar primero las doce teclas individualmente: sin diodos puede haber ghosting al pulsar varias a la vez.

## 5. ESP32, LCD y LoRa: conexiones completas

Conectar usando la serigrafía GPIO del DevKit. VP = GPIO36; VN = GPIO39. Los números siguientes no son posiciones de patilla.

| ESP32 | Destino |
|---|---|
| 3V3 | Barra lógica regulada +3V3, LCD VDD y RA-02 VCC |
| GND | Barra GND común, LCD GND y todos los GND del RA-02 |
| GPIO18 | LCD SCK/CLK y RA-02 SCK, compartidos |
| GPIO23 | LCD SI/SDA de interfaz SPI y RA-02 MOSI, compartidos |
| GPIO19 | RA-02 MISO; LCD sin conexión MISO |
| GPIO15 | LCD CS |
| GPIO4 | LCD DC / A0 / RS |
| GPIO5 | LCD RESET |
| GPIO27 | RA-02 NSS / CS |
| GPIO14 | RA-02 RESET |
| GPIO26 | RA-02 DIO0 |
| GPIO34 / GPIO35 / GPIO32 | Teclado C1 / C2 / C3 |
| GPIO13 / GPIO33 / GPIO21 / GPIO22 | Teclado R1 / R2 / R3 / R4 |
| GPIO36 / VP | Contacto NO azul, con pull-up de 10 kΩ |
| GPIO39 / VN | Contacto NO rojo, con pull-up de 10 kΩ |
| GPIO16 | Señal a etapa externa del grupo de luz azul |
| GPIO17 | Señal a etapa externa del grupo de luz rojo |
| GPIO25 | Señal a etapa externa BUZZER_1 |

GPIO2 y GPIO12 quedan sin conexión de campo; GPIO1/TX0 y GPIO3/RX0 reservados al CP2102/serie. BUZZER_2 permanece deshabilitado: retirar del GPIO33 su antiguo cable de control; GPIO33 solo va a R2.

LCD y RA-02 comparten un único SPI, con CS independientes. El nombre SDA en algunos LCD se refiere al dato serie SPI; aquí se conecta a MOSI/GPIO23. Identificar los terminales en el módulo real: no se inventa un orden físico de conector LCD. La retroiluminación A/K, si está separada, requiere su tensión y limitación de corriente propias; no conectarla directamente a batería ni a GPIO. Mantener el perfil LCD actual hasta comprobar cada unidad.

Conectar antena de 433 MHz apropiada al RA-02 antes de transmitir. Mantener SPI corto y disponer desacoplo local junto a radio y display según sus módulos. Como punto de partida de montaje, 100 nF cerámico más 10–47 µF de reserva junto al VCC/GND del RA-02, comprobando compatibilidad con el buck y estabilidad en TX. GPIO5 y GPIO15 son sensibles durante el arranque: comprobar reset con el LCD conectado sin cambiar sus asignaciones.

## 6. Relés, luces y buzzer

Se mantienen los módulos de relé existentes como etapa externa. En la documentación figura `SRD-12VDC-SL-C`: **12 V identifica la bobina**, no necesariamente el VCC de toda la placa, sus entradas IN ni las lámparas. No alimentar la bobina desde un GPIO.

Separar siempre dos circuitos:

```text
CONTROL, pendiente de confirmar módulo:
GPIO16 -> entrada compatible con 3,3 V / adaptación -> relé luz azul
GPIO17 -> entrada compatible con 3,3 V / adaptación -> relé luz roja
GPIO25 -> entrada compatible con 3,3 V / adaptación -> relé buzzer
GND de control -> barra GND, para módulos no aislados
VCC / JD-VCC -> alimentación que especifique el módulo, pendiente

CONTACTOS DE POTENCIA, un circuito por grupo:
+V_CARGA verificado -> COM del relé
NO del relé        -> positivo de lámpara/grupo de luces o buzzer
Negativo de carga  -> retorno de su fuente / GND común en montaje no aislado
NC del relé        -> sin conexión
```

El NO del relé y el NO del pulsador son contactos de componentes distintos. El contacto del pulsador solo lee la entrada lógica; los contactos del relé conmutan la alimentación de la carga.

`+V_CARGA` puede ser +BAT protegido únicamente si la carga admite desde la tensión de corte hasta **12,6 V**. Una carga que requiere 12 V regulados necesita regulación adecuada: un buck simple no mantiene 12 V cuando la batería baja de 12 V. Las bobinas nominales de 12 V también deben comprobarse en todo el rango de batería para evitar que el relé deje de cerrar o vibre.

Antes de cablear IN, verificar que el módulo se controla con 3,3 V y no devuelve 5/12 V al GPIO. Si no es compatible, interponer adaptación/driver conforme a su circuito real; no dibujar un puente GPIO-IN directo todavía. La polaridad actual del firmware es activa alta; medir si el módulo requiere activa baja y ajustar configuración solo con esa evidencia. Verificar estado apagado durante reset. Si se gobiernan bobinas sueltas, hace falta transistor/MOSFET, protección contra la sobretensión de la bobina y alimentación propia; un módulo puede incorporar esas partes, comprobarlo.

## 7. Preparación de los demás nodos

1. Sin USB ni batería, montar masas, cuatro pull-ups, contactos NO, teclado y señales LCD/LoRa conforme a las dos láminas. Dejar X y potencia de cargas aislados.
2. Instalar y ajustar el buck a 3,3 V **con OUT+ desconectado de toda la electrónica**. Medir entre OUT+ y OUT-, comprobar polaridad y luego validar tensión con carga. Confirmar el método de alimentación del DevKit concreto.
3. Comprobar continuidad de las cuatro resistencias y de los contactos NO; comprobar ausencia de cortos. En prueba USB, aislar OUT+ del buck y mantener batería/cargas desconectadas.
4. Seguir [bringup-plan.md](bringup-plan.md) y [wiring-bench.md](wiring-bench.md): validar ambos botones, doce teclas, arranque con LCD y alimentación de radio durante TX con antena instalada. Esta guía no sustituye ni cambia los comandos de self-test existentes.
5. Identificar tensiones de lámparas/buzzer, circuito VCC/IN de módulos de relé, corrientes y polaridad. Solo entonces completar las ramas de potencia, fusible y protección de descarga.
6. Repetir comprobaciones eléctricas por nodo antes de copiar el montaje. Todos usan el mismo pinout; cargar su entorno PlatformIO e identidad propios. La validación anterior de un nodo no certifica los demás ni la sincronización por radio real.

## Fuentes

- Pinout y configuración del proyecto: `include/config/pinout_config.h`, `include/config/hardware_config.h` y las observaciones de bancada en `docs/troubleshooting.md`.
- [Espressif: GPIO del ESP32](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gpio.html): GPIO34–39 solo entrada, sin pull-ups internos.
- [Espressif: alimentación del DevKitC](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html): una única fuente entre USB, 5V o 3V3. Referencia para comprobar el DevKit concreto, no identificación de su clon CP2102.
- [Ai-Thinker: RA-02](https://docs.ai-thinker.com/en/Ra-02/index.html): alimentación y características de la radio.
