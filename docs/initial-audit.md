# Auditoría inicial de estabilización

## Base de trabajo

`master` y `origin/master` coincidían en `5349096` al iniciar la revisión.
GitHub tenía las ramas `feature/game-nodes-core`, `feature/game-nodes-ble`
y `feature/hmi-control-node`. La última solo tenía referencia remota local.
`dev` no existía y se publicó desde el mismo commit de `origin/master`.
La rama de trabajo es `v2.2.1-estabilizar-integracion-continua`, creada desde
`dev`. Había un cambio local en `.gitignore` ajeno a la intervención.

El tag anotado `desktop-v2.2.0` apunta al commit `6ac076f`. El listado
público de releases estaba vacío y la consulta de release por tag devolvió
404. El workflow de publicación existente compila Windows y Android,
permite preparar artefactos manualmente y publica al recibir un tag de
escritorio. Véase la [consulta de releases](https://github.com/erickmrcd/IOP_Dominion/releases).

## Estado técnico

| Componente | Base revisada | Deuda o validación pendiente |
| --- | --- | --- |
| Firmware | PlatformIO, nueve perfiles ESP32, núcleo y HAL separadas, replicación de nodos y reglas derivadas por modo. Unity cubre estados, configuración, entradas simuladas, tramas, aprovisionamiento y degradación. | La instalación limpia seleccionó Espressif32 9.0.0 y dejó de compilar la HAL criptográfica. Se fijó la plataforma a 6.13.0, usada en la compilación local. U8g2 y LoRa siguen flotantes. Falta completar la bancada del teclado, LCD, SPI compartido y radio. |
| Android | Kotlin, Gradle Wrapper con checksum, JUnit y Android Lint. Servicio RFCOMM, validación de ajustes, telemetría y lectura de paquetes OTA. | Probar permisos, ciclo de vida, pérdida de enlace y provisión en teléfono real. La CI comprueba ambos codecs y compara la versión y el límite de trama. |
| Windows | Python y Tkinter con PyInstaller, firmware empaquetado y manifiesto, NVS, editor de perfiles, monitor y actualizador. Tests de perfiles, provisión e integridad. | Confirmar en una estación Windows limpia los controladores CP2102 y el flujo de instalación real. Validar las actualizaciones desde una publicación de prueba autorizada. |
| Automatización | Antes del cambio solo había workflow de publicación. Referencias de acciones por versión principal. | CI usa acciones fijadas por SHA. Dependabot podrá iniciar el mantenimiento semanal cuando su configuración llegue a la rama predeterminada. Configurar comprobaciones obligatorias en ambas ramas cuando se verifiquen sus nombres en GitHub. Revisar reproducibilidad, permisos de publicación y gestión de secretos en una tarea separada. |

## Revisión de seguridad

| Área | Control observado | Riesgo o comprobación pendiente |
| --- | --- | --- |
| PIN y misiones | El servicio valida acceso y limita intentos; NVS puede conservar un PIN distinto del inicial. Hay valores de misión preexistentes en el código y en material de bancada. | El PIN inicial es compartido y conocido por estar versionado. Confirmar con el organizador si los datos de campo se usaron en eventos y mantener los específicos de cada partida en la provisión local. |
| Bluetooth | Límite de trama, validación JSON y de rangos, revisión de escritura y controles de sesión. | Comprobar emparejamiento, exclusión entre sesiones y errores de persistencia con teléfono y firmware reales. |
| LoRa | Validación de tamaño, checksum, versión, rangos, origen lógico y secuencia según el mensaje. | El checksum cubre corrupción accidental. La autenticación del emisor queda pendiente antes de asumir confianza en los anuncios de radio. |
| OTA | Firma existente validada por el firmware; se comprueban perfil, orden de bloques, tamaño y digest antes de activar la imagen. | Verificar recuperación y conservación de configuración en los perfiles de distribución. |
| Windows | Descarga desde GitHub, comprobación de tamaño y SHA-256, límites y comprobación de rutas al extraer. El selector exige metadatos de estabilidad explícitos. | La procedencia se apoya en GitHub y los permisos del repositorio. Evaluar firma de distribución y aprobación de publicaciones experimentales. |
| NVS | Esquemas revisados, validación de rangos y escritura de configuración completa. | La provisión inicial puede sustituir la partición de ajustes y emparejamientos. Validar respaldo, restauración y migración antes de escalar. |
| GitHub Actions | CI usa `contents: read`, checkout sin persistir credenciales y firma Android de depuración. El job de publicación tiene permiso de escritura y la firma de distribución se condiciona al evento de tag. | La revisión cubre los archivos versionados. El inventario de secretos, la protección de tags y la configuración de entornos requieren acceso administrativo. |

Los próximos trabajos y el orden propuesto se recogen en el
[roadmap](../ROADMAP.md). La [matriz](compatibility.md) recoge las versiones
y la evidencia por interfaz.
