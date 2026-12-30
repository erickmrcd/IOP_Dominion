# Conquista encadenada

En el menú del maletín, el modo aparece como `RELE`. Juegan los nodos 1 y 2,
con un contador BLUE y otro RED por maletín. El modo Conquista distribuida
(`CONQ`) sigue disponible en el selector.

## Preparar ambos maletines

Con la consola Windows 2.1, elige un perfil de **Conquista encadenada** y carga
dos maletines con los IDs 1 y 2. Usa la misma consola y el mismo perfil para
ambos. La consola genera la partida compartida al preparar la primera carga y
la reutiliza en la segunda. Para cambiar de partida, usa **Generar otra partida
de relevo** y vuelve a cargar ambos. La carga USB restablece los ajustes y el
progreso guardados. Consulta la [guía de Windows](windows-flasher.md).

En maletines ya instalados, también puedes preparar la partida por Bluetooth:

1. Carga el firmware 1.4.1 en los dos ESP32 y conserva sus identidades 1 y 2.
   Los maletines ya equipados con `field_dominion` pueden recibir el paquete
   firmado con Dominion Control. Para un maletín ya provisionado por USB,
   ejecuta `pio run -e field_dominion -t upload --upload-port COM8`
   sustituyendo el puerto por el del equipo. En un ESP32 nuevo, provisiona
   antes el ID con el [instalador de campo](windows-flasher.md). Confirma
   `[FW] 1.4.1` y el número de nodo al arrancar.
2. En Windows, empareja los dos equipos Bluetooth en Ajustes. En Dominion
   Control, la lista de equipos emparejados muestra su dirección Bluetooth
   bajo el nombre `IOP-Dominion-1` o `IOP-Dominion-2`. Cierra la sesión de
   Dominion Control antes de ejecutar el configurador.
3. Desde el repositorio, crea una partida y aplica el mismo archivo a los dos.
   Sustituye los ejemplos por las direcciones de tus maletines. El programa
   pide el PIN de administración de cada uno sin mostrarlo.

   ```powershell
   python tools/conquest_match.py new .pio/partida.json
   python tools/conquest_match.py apply .pio/partida.json --node1 00:11:22:33:44:55 --node2 00:11:22:33:44:66
   ```

El archivo contiene la clave compartida de **esa partida**. Guárdalo fuera de Git
y del alcance de los jugadores. Conserva el mismo archivo para repetir una
configuración interrumpida. El comando usa el ID, la clave y el intervalo para
reconocer la misma partida y conservar su progreso. Para iniciar otra, crea otro
archivo con `new` y aplica con `--replace`. Espera confirmación de los dos
maletines antes de empezar. Android 1.4 puede consultar el modo y los puntos.
Bluetooth solo se usa para la preparación y el mantenimiento.

El intervalo por defecto es de 18 s por punto. Se puede fijar al crear el
archivo con `--interval-ms`. La captura y la neutralización son de 8 s por
defecto y se pueden ajustar con `capture_ms` y `neutralize_ms` en ese archivo
antes de aplicarlo. Después de la configuración, apaga Bluetooth en el
teléfono y desconéctalo. Los jugadores deben llevar los códigos físicamente
de un maletín al otro. El firmware comprueba los códigos tecleados en destino.
La organización hace cumplir el desplazamiento físico de los jugadores.

## Jugar

Mantén el control de tu bando para capturar un nodo neutral. Tras neutralizar
un nodo rival, suelta y vuelve a mantener el control para capturarlo. Cada
contador empieza en **100** y avanza solo durante el control de su dueño.
Neutralizar o perder el nodo conserva los dos contadores y sus relevos.
Desde 1.4.1 el dueño puede seguir pulsando su botón mientras el rival
neutraliza. Si el rival empieza a pulsar durante el aviso de captura,
el tiempo completo de neutralización empieza al acabar el aviso.

| La pantalla de tu nodo marca | Código que necesitas del otro | Cuándo lo habilita el otro |
| --- | --- | --- |
| 75 puntos | R1 | Primera captura de ese bando |
| 50 puntos | R2 | Al llegar a 75 en el otro nodo |
| 25 puntos | R3 | Al llegar a 50 en el otro nodo |
| 0 puntos | R4 | Al llegar a 0 en el otro nodo |

- **Sacar un código**. Controla el nodo, pulsa `0` → `1` y selecciona el relevo
  `1`–`4`. La LCD muestra solo los códigos que ya puedes retirar.
- **Entregarlo**. Controla el nodo de destino, pulsa `0` → `2`, teclea las ocho
  cifras, incluido el cero inicial, y confirma con `#`. `*` borra la entrada
  o sale con el campo vacío. Tras cinco fallos hay una pausa de 30 s.
- A cero, el nodo indica conquista local y sigue capturable. Al validar el
  R4 del otro nodo, el primero declara victoria y congela su partida. El
  árbitro anuncia el final en ambos puntos o los jugadores entregan el R4
  restante en el otro maletín. El modo carece de reloj global y arbitraje
  remoto. Si se producen declaraciones incompatibles en dispositivos
  aislados, el árbitro resuelve la partida.

## Prueba física con dos ESP32

Crea una partida de bancada con `--interval-ms 1000`. Usa un ID nuevo al
terminar para configurar la partida de campo.

1. Comprueba en ambos LCD los IDs distintos, `AZ 100 RJ 100` y el estado
   neutral. Deja ambos LoRa fuera de cobertura entre sí o retira sus módulos
   con los maletines apagados. Desconecta Android antes de jugar.
2. Captura ambos con BLUE. Comprueba la luz y el aviso de captura, extrae el
   R1 de cada uno y verifica que se quedan en 75. Introduce primero un código
   incorrecto y luego el del otro nodo. Repite en 50 y 25.
3. Durante un tramo, neutraliza un punto con RED y captúralo. Comprueba que
   RED empieza en 100, BLUE conserva lo logrado y, al recapturar BLUE, siguen
   disponibles sus códigos. Reinicia durante una cuenta y verifica que dueño,
   puntos y desbloqueos se recuperan sin descontar el tiempo apagado.
4. Lleva un nodo a cero y comprueba que solicita R4. Lleva el otro a cero,
   introduce el R4 en destino y verifica mensaje, luz y buzzer de victoria.
   Comprueba que sigue siendo posible consultar los códigos finales. Repite
   con RED en otra partida.

## Implementación y límites

`core/local_relay` limita el descuento al siguiente umbral y confirma cada
cambio en el almacén antes de actualizar la pantalla. Las escrituras NVS
ocurren al cambiar el dueño, los puntos o un desbloqueo. Se agrupan los puntos
devengados en la misma iteración. El tiempo parcial de un punto vuelve a
contarse desde cero al reiniciar o cambiar el estado de control. Si falla el
guardado, la pantalla muestra el error y pausa la partida para proteger el
último estado grabado.

El código usa HMAC-SHA256 del SDK. Autentica la versión del formato, el ID de
partida, equipo, origen, destino y relevo. El prefijo identifica el contexto
del escenario de dos maletines y lo separa de otros equipos, puntos y tramos.
Las seis cifras restantes proceden del HMAC con la clave aleatoria de la
partida. Como todo código numérico corto, puede coincidir por azar con el de
otra partida. El firmware deriva los códigos ya habilitados del estado
persistido y reserva el final para cuando el contador llega a cero. La clave
y los códigos se omiten de los registros y de la telemetría.

LoRa conserva los parámetros y el protocolo existentes para los demás modos.
En `RELE`, el juego se ejecuta localmente y el bucle no publica ni consume
mensajes LoRa. La LCD, el teclado y las luces conservan sus drivers. Las
cargas de campo se conmutan mediante sus MOSFET o drivers externos.
