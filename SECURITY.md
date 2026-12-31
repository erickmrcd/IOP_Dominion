# Seguridad

Comunica vulnerabilidades al mantenedor de forma privada. Usa el
[formulario de GitHub](https://github.com/erickmrcd/IOP_Dominion/security/advisories/new)
si el repositorio lo ofrece. Indica el componente, la versión, el perfil
de firmware y el impacto observado. Sustituye PIN, datos de misión y claves
por valores de prueba antes de compartir archivos o registros.

## Preparación de eventos

- Cambia el PIN inicial después de aprovisionar cada nodo. Usa datos de
  misión propios del evento y guarda los perfiles operativos fuera del
  repositorio y de los artefactos de CI.
- Protege el acceso físico a USB y NVS. Guarda un respaldo aprobado antes
  de reprovisionar un nodo y verifica después su identidad, partida y PIN.
- Distribuye firmware OTA firmado para el perfil del nodo. Conserva la
  clave de firma fuera del repositorio y restringe su uso a la distribución
  autorizada. El ESP32 mantiene la verificación de firma existente.
- Trata LoRa v1 como una red local con comprobación de formato e integridad
  de transporte. La autenticación de origen en radio queda pendiente.
- Usa paquetes Windows del canal aprobado. El actualizador comprueba
  tamaño y SHA-256 de GitHub antes de preparar el ejecutable. La firma de
  distribución de Windows se evaluará antes de la distribución estable.

CI usa acceso de lectura al repositorio y construye el APK de pruebas con
firma de depuración. Los secretos de distribución pertenecen al workflow de
publicación. La [auditoría inicial](docs/initial-audit.md) recoge los riesgos
y las pruebas pendientes.
