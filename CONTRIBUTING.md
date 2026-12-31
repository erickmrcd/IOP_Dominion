# Contribuir a IOP Dominion

`master` recoge versiones validadas y aprobadas. `dev` integra trabajo revisado.
Crea una rama desde `origin/dev` por tarea y abre un pull request hacia `dev`.
La promoción a `master` se revisa en un pull request desde `dev`, con resultados
de CI y evidencia de bancada para las funciones incluidas.

Revisa [AGENTS.md](AGENTS.md) antes de editar. Mantén commits pequeños y documenta
los cambios de hardware, protocolo y configuración junto con el código que los
introduce. Indica en el pull request qué se verificó en software y qué se probó
con hardware.

## Validación

CI ejecuta los trabajos **Firmware**, **Consola Windows** y **Dominion Control
Android** en pull requests hacia `dev` y `master`, y en pushes a `dev`. Los
informes, el ZIP y el APK de pruebas se descargan desde la ejecución de Actions
durante 14 días. Los responsables de la revisión deben exigir los tres trabajos
satisfactorios antes de integrar.

| Componente | Comandos locales |
| --- | --- |
| Firmware | `python -m pip install -r requirements-dev.txt`, `python -m platformio test -e native_test -e native_field_test` y `python tools/ci_checks.py esp32-profiles` para enumerar los perfiles que debe compilar `pio run -e <perfil>`. |
| Windows | Instala también `tools/flasher/requirements.txt`. Ejecuta `python -m unittest discover -s tools/flasher -p "test_*.py" -v` y, en Windows con Python 3.11 x64, `python tools/flasher/build_field_flasher.py`. |
| Android | Ejecuta `python tools/ci_checks.py bluetooth` en la raíz y `./gradlew :app:testDebugUnitTest :app:lintDebug :app:assembleDebug` en `android/DominionControl`, con JDK 17 y SDK 35. En Windows usa `gradlew.bat`. |

La [guía de pruebas del firmware](test/README.md) enlaza los procedimientos
de bancada. La [política de versiones](docs/versioning.md) define los
criterios de distribución.
