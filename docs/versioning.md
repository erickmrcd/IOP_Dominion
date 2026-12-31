# Versionado y madurez

Cada producto mantiene su propio [Semantic Versioning](https://semver.org/lang/es/).
Sube **MAJOR** al introducir incompatibilidades, **MINOR** al añadir capacidades
compatibles y **PATCH** para correcciones compatibles. El firmware anuncia su
versión en `include/config/app_config.h`, Android define `versionName` y
`versionCode` en Gradle, y Windows usa `tools/flasher/desktop_updates.py`
y el tag `desktop-vX.Y.Z`. Incrementa `versionCode` por cada APK de
distribución que deba actualizar instalaciones anteriores.

Los protocolos Bluetooth y LoRa, la identidad y los ajustes NVS, y los
perfiles de escritorio tienen revisiones propias. Un cambio incompatible
requiere una nueva revisión del contrato afectado y una decisión documentada
de migración o rechazo. Una ampliación compatible puede anunciarse como
capacidad, como `mission_ui`. Actualiza la [matriz](compatibility.md) en el
mismo cambio que modifica el contrato.

| Madurez | Criterio |
| --- | --- |
| Alpha | Desarrollos experimentales, con pruebas dirigidas y limitaciones documentadas. |
| Beta | Funciones disponibles para pruebas, con validación de integración o bancada pendiente. |
| RC | Candidato congelado, con regresión y pruebas de hardware para el alcance prometido y aprobación final pendiente. |
| Stable | Candidato aprobado con evidencia de compatibilidad e instalación, pruebas físicas aplicables y procedimiento de recuperación documentado. |

Usa sufijos `-alpha.N`, `-beta.N` o `-rc.N` en la identificación
de versiones de prueba. Los paquetes experimentales también se distribuyen
como artefactos de Actions.

## Publicación en GitHub

Al fusionar una PR aprobada en `master`, el workflow **Publicar IOP Dominion**
compila el commit de fusión, genera una pre-release con tag `pr-N`, donde
`N` es el número de la PR, y ejecuta la sincronización de la Wiki oficial.
La pre-release incluye el ZIP de Windows y el APK cuando está configurada
la firma de Android. El APK de depuración se conserva en Artifacts.

El flujo exige al menos una revisión **Approve** de un colaborador con
permiso de escritura antes de la fusión. Las solicitudes de cambios de
esos colaboradores deben estar resueltas cuando se fusiona.
Si falla un trabajo, se puede reintentar desde su ejecución en Actions.
También se puede ejecutar **Publicar IOP Dominion** desde `master` indicando
el número de una PR aprobada y fusionada. Si el campo queda vacío, la
ejecución manual genera los paquetes como artefactos.

Si GitHub rechaza la creación de un tag de PR porque su commit difiere de
`master` en los workflows, configura `RELEASE_PUBLISH_TOKEN` como secreto
de Actions y reintenta. Usa un PAT de alcance fino limitado al repositorio
con permisos de escritura en **Contents** y **Workflows**.

Reserva los tags `desktop-vX.Y.Z` para versiones Stable aprobadas. Crear uno
activa el flujo de publicación estable.

El canal estable de Windows requiere un tag `desktop-vX.Y.Z` y metadatos
explícitos `draft: false` y `prerelease: false`. Si GitHub etiqueta una
compilación experimental como estable y le asigna ese formato, el cliente la
considerará elegible. Clasificar correctamente las publicaciones forma parte
de aprobar la distribución.

`desktop-v2.2.0` existe como tag. La auditoría encontró vacío el listado
público de releases. Si se autoriza distribuir ese paquete con las
validaciones pendientes, clasificarlo como pre-release. `2.2.1` identifica
el objetivo provisional de estabilización.
