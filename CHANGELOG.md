# Changelog

## En desarrollo

- CI para firmware ESP32, consola Windows y Dominion Control, con informes y
  paquetes de prueba en GitHub Actions.
- PlatformIO usa Espressif32 6.13.0 para conservar el entorno de compilación
  compatible con los perfiles existentes.
- El canal estable de Windows exige metadatos de publicación explícitos y
  descarta los tags de pre-release.
- Se documentan el modelo de ramas, la compatibilidad y las pruebas de campo
  pendientes.

## 1.5.0

- Rey de la colina acumula control por equipo y fija la victoria en la colina.
- Rush abre un sector cada vez y arbitra el avance de azul y el tiempo de
  defensa de rojo desde el primer nodo.
- El firmware aplica los bloqueos de objetivos y congela la captura al
  decidirse la victoria territorial.
- Consola Windows 2.1 con seis plantillas y provisión USB de la partida
  compartida de Conquista encadenada. Dominion Control 1.5 permite editar los
  tiempos y consultar el progreso de Rey de la colina y Rush.

## 1.4.2

- Conquista con un único punto usa el ID del maletín local y permite la
  neutralización aunque el dueño mantenga su pulsador.

## 1.4.1

- En Conquista encadenada, el rival puede neutralizar aunque el dueño mantenga
  su control. Si pulsa durante el aviso de captura y mantiene su control, la
  neutralización empieza al terminar el aviso y exige el tiempo completo.

## 1.4.0

- Conquista encadenada offline para dos nodos con progreso BLUE y RED
  independiente, tres umbrales intermedios y confirmación de victoria mediante
  el cuarto código.
- Preparación de partida compartida por Bluetooth antes de jugar. Códigos
  deterministas en el LCD y validación por teclado durante la partida.
- Recuperación de dueño, puntos y relevos desde NVS tras un reinicio.
- Dominion Control muestra ambos contadores, la partida y el relevo pendiente.
- Conquista distribuida, DATA y los demás modos siguen disponibles.
