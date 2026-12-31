# Roadmap

## 1. Estabilizar la integración

- Validar las tres compilaciones en CI y aplicar la revisión antes de integrar
  en `dev` y promover a `master`.
- Usar Android Lint como comprobación desde el inicio. Dependabot empieza por
  GitHub Actions y las dependencias de la consola. Revisar cada actualización
  con el paquete Windows o las compilaciones de firmware y Android que afecte.
- Registrar una línea base de Ruff en `tools/flasher` y aplicar correcciones
  por archivo cuando se edite. Acordar estilo y separar el formateo masivo del
  trabajo funcional. Evaluar cobertura en Python y JVM antes de fijar umbrales.
- Ejecutar Cppcheck sobre lógica portable y probar Clang-Tidy con la base
  de comandos de compilación de PlatformIO. Comprobar falsos positivos por
  macros de ESP32 y stubs nativos antes de convertir reglas en bloqueantes.
  Inventariar versiones y licencias de PlatformIO, Python y Gradle antes de
  ampliar el análisis de dependencias. El workflow ya ejecuta `pip check`.

## 2. Preparar una beta de campo

- Probar en bancada las doce teclas, el perfil LCD, los reinicios y el SPI
  compartido. Confirmar RX LoRa bidireccional, pérdida y recuperación con dos
  nodos y compatibilidad con el nodo organizador.
- Probar instalación USB, persistencia NVS, emparejamiento Android, OTA firmada
  con recuperación y actualización Windows en un equipo limpio.
- Sustituir en una tarea dedicada los defaults compartidos de administración
  y los datos de misión de campo por una provisión local con ejemplos
  sintéticos. Establecer evidencia de distribución e integridad de Windows.
- Clasificar y distribuir una beta autorizada después de inventariar qué
  pruebas de campo cubre y qué fallos quedan abiertos.

## 3. Ampliar la plataforma

La [arquitectura](docs/architecture.md) define las fronteras de Core, Control
y Console. Las nuevas líneas de trabajo son Command Center para el recinto,
Studio para misiones, Simulator para nodos virtuales y Analytics para
historial e informes. El primer paso es acordar los contratos de archivos y
eventos y probarlos en local, conservando la autonomía de los nodos.
