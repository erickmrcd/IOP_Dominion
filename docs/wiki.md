# Mantener la Wiki oficial

La [Wiki de GitHub](https://github.com/erickmrcd/IOP_Dominion/wiki) se genera a
partir del repositorio. Registra las correcciones en los documentos fuente.
El pie de página enlaza el commit de la última sincronización con cambios.
Los diagramas y PDF enlazan la revisión en la que cambió cada archivo.

## Vista previa local

Necesitas Python 3.11 y Git con el historial de los archivos enlazados. Desde
la raíz del repositorio ejecuta:

```bash
python -m unittest discover -s tools/wiki -v
python tools/wiki/generate_wiki.py --preview --output .pio/wiki-preview
```

Abre `Home.md` del directorio generado en un visor Markdown. Los enlaces entre
las páginas son locales. Los recursos de GitHub y las referencias externas
requieren conexión. Para revisar el Markdown exacto de publicación, usa otra
carpeta y omite `--preview`.

El workflow [Wiki](../.github/workflows/wiki.yml) sube el artefacto
`wiki-preview` en pushes documentales, en pull requests documentales hacia
`dev` y `master`, y en ejecuciones manuales. El workflow
[Publicar IOP Dominion](../.github/workflows/desktop-release.yml) también
genera la Wiki tras cada fusión aprobada en `master`. Los informes aparecen
en el resumen de Actions y la vista previa dura siete días.

## Inicializar y activar la publicación

1. Habilita **Wikis** en los ajustes del repositorio y restringe su edición
   a colaboradores. En la pestaña **Wiki**, crea la primera página para
   inicializar el repositorio Git. El generador sustituye la bienvenida
   predeterminada de GitHub si sigue intacta. Si ya hay contenido manual
   en `Home`, consérvalo con otro nombre o incorpóralo a la fuente tras
   revisarlo antes de añadir a `Home` el marcador de adopción indicado abajo.
2. Crea el entorno de Actions `wiki-publication`. Configura **Deployment
   branches and tags** para permitir solo la rama `master`. Guarda allí
   `WIKI_PUBLISH_TOKEN` como secreto. Usa un PAT de alcance fino, de duración
   limitada, restringido a `erickmrcd/IOP_Dominion` y con permiso de repositorio
   **Contents: Read and write**. La cuenta emisora debe poder editar la Wiki.
3. En **Settings → Secrets and variables → Actions → Variables**, crea la
   variable de repositorio `WIKI_PUBLISH_ENABLED` con valor `true`.
4. Una vez revisado e integrado el workflow en `master`, ejecútalo desde
   **Actions → Wiki → Run workflow → master** con **Publicar la Wiki desde
   master** activado. El workflow detecta la rama predeterminada de la Wiki
   a partir del clon y comprueba el push con la credencial configurada antes
   del envío. Revisa el resumen y abre la Wiki para confirmar la publicación.
   Después, cada PR aprobada y fusionada en `master` activa la sincronización
   automática. Cada ejecución toma la documentación vigente en `master`.

```text
<!-- iop-dominion-wiki: managed -->
```

El marcador de primera línea autoriza al generador a sustituir o retirar la
página. Los nombres en conflicto se comprueban antes de aplicar cambios. La
sincronización crea un commit únicamente cuando hay cambios de contenido,
enlaces o páginas. Un nuevo SHA de origen por sí solo conserva el pie de la
última publicación. La publicación normal usa un push sin forzar.

El `GITHUB_TOKEN` del workflow de Wiki se usa en lectura para el proyecto. El acceso
de escritura se comprueba por separado en `.wiki.git` con el secreto del
entorno. Las vistas previas, incluidos los pull requests, carecen de ese
secreto. Consulta las guías de [edición de Wikis de GitHub](https://docs.github.com/en/communities/documenting-your-project-with-wikis/adding-or-editing-wiki-pages)
y [tokens de acceso personal](https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/managing-your-personal-access-tokens).

## Añadir o modificar documentación pública

1. Edita el documento del repositorio y añade su ruta a la categoría
   correspondiente de [publication.json](../tools/wiki/publication.json).
   Usa un `slug` ASCII único y estable. Para un documento mixto, enumera
   los encabezados de nivel 2 autorizados en `sections`. `intro: true`
   incluye el texto anterior a la primera sección. Mantén los registros de
   bancada en secciones separadas.
2. Revisa que la página y sus recursos estén libres de PIN, claves, datos de
   misión de campo e informes internos. Añade a `references` solo archivos
   versionados que puedan abrirse desde la Wiki. El detector de patrones
   bloquea varios formatos de credenciales e informes y complementa la
   revisión del contenido.
3. Usa enlaces Markdown relativos a los documentos fuente y sus fragmentos
   compatibles con GitHub. El generador comprueba que las páginas, secciones
   y recursos referenciados se incluyan en la publicación. Los enlaces
   externos se conservan y se comprueba su formato.
4. Ejecuta las pruebas y abre la vista previa. Consulta
   [Versionado](versioning.md) y [Compatibilidad](compatibility.md) si cambias
   el estado de una función. Usa evidencia del componente y distingue
   compilación, integración y prueba física.

## Resolver errores de publicación

| Síntoma | Comprobación |
| --- | --- |
| El job de publicación se omite | Revisa la variable de repositorio, la rama seleccionada y la opción manual de publicación. |
| El clon devuelve `Repository not found` | Comprueba que se creó la primera página desde la interfaz de la Wiki. Después verifica la URL `https://github.com/erickmrcd/IOP_Dominion.wiki.git`. |
| Falta el secreto o falla el push de prueba | Revisa el nombre del entorno, la vigencia del PAT, su permiso de escritura y el acceso de la cuenta emisora. Consulta los detalles sin imprimir el secreto. |
| Hay una página manual con el mismo nombre | Renombra la página manual o revisa y adopta explícitamente ese nombre con el marcador. Vuelve a ejecutar el workflow. |
| El push se rechaza por cambios concurrentes | Revisa los cambios remotos y vuelve a ejecutar para sincronizar desde el último estado de la Wiki. |
| Un enlace o fragmento no se autoriza | Corrige la ruta, publica la sección pertinente tras revisarla o sustituye el enlace por una guía pública equivalente. |

## Hallazgos de la auditoría documental

| Fuente | Hallazgo y tratamiento |
| --- | --- |
| README y guías de modos y firmware | El README concentra instrucciones de operación y resultados históricos. La Wiki reutiliza la guía de modos y solo toma compilación, implementación y validación física del README. Se actualizó el listado de perfiles y la indicación de validación de Rey de la colina y Rush. |
| Android, Windows y Bluetooth | Las guías repetían un PIN de servicio literal. Los manuales públicos describen el PIN del nodo sin reproducir su valor. Se dejan fuera los bloques de firma, el ejemplo de autenticación con datos y los registros de pruebas. |
| Hardware, montaje y diagnóstico | Las pruebas históricas de teclado recogen distintas asignaciones de R2. La Wiki usa el pinout vigente y los diagramas versionados, y separa los pasos de instalación de los informes históricos. |
| Misiones, pruebas y contribución | Se publican reglas, procedimientos y límites de las pruebas. Se omiten los detalles de campo, los códigos de misión, los informes internos y las cifras históricas de cobertura del manual de pruebas. |
| Changelog y roadmap | Conservan sus funciones de registro de cambios y planificación. El índice enlaza la matriz y la política de madurez para interpretar el estado de cada componente. |
