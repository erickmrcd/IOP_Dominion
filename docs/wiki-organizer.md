# Manual del organizador

## Antes del evento

1. Define la modalidad y el número de puntos en [Modos de juego](game-modes.md)
   y [Topología de red](topology.md). Comprueba el alcance en la
   [matriz de compatibilidad](compatibility.md).
2. Prepara los maletines con la [instalación y primera puesta en marcha](bringup-plan.md).
   Usa la [consola Windows](windows-flasher.md) para provisión por USB y el
   [manual de Android](../android/DominionControl/README.md) para el servicio Bluetooth.
3. Usa IDs distintos y la misma configuración de partida donde corresponda.
   Sigue [Configuración de partida](match-configuration.md) y registra las
   pruebas de conectividad de los nodos que participarán.
4. Prepara y guarda fuera de Git los perfiles operativos, los PIN y los datos
   de misión. Ensaya la partida con datos de prueba antes del evento.

## Durante la partida

Los nodos conservan el control de la captura local. Para diagnosticar pérdida
de enlace o incompatibilidad, sigue [Resolución de problemas](troubleshooting.md)
y el [protocolo LoRa](lora-protocol.md). Revisa las condiciones de degradación
del modo antes de reanudar una prueba.

La integración futura del nodo organizador se describe en la
[arquitectura](architecture.md). La validación en software y el estado de las
pruebas físicas se registran por separado en la
[matriz de compatibilidad](compatibility.md).
