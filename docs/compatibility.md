# Compatibilidad entre componentes

Estas versiones describen la base de integración. La validación en CI cubre
software, contratos y empaquetado. Las pruebas físicas tienen su propio
registro por nodo y montaje.

| Componentes | Contrato y alcance | Evidencia y límites |
| --- | --- | --- |
| Firmware ESP32 1.5.0 y Android 1.5.1 (`versionCode` 7) | Bluetooth clásico SPP, JSON v1, hasta 4096 bytes por trama. Android usa `mission_ui >= 2` para el directo y `>= 3` para editar nombres de ubicaciones. `node2_mission_usb` tiene Bluetooth deshabilitado. | Tests nativos y JUnit validan ambos extremos. CI comprueba versión y límite de trama. Pendiente completar interoperabilidad con teléfono y los perfiles que se distribuirán. |
| Firmware de campo y nodo organizador | LoRa v1, `StatePacket` de 27 bytes. Rey de la colina y Rush requieren firmware 1.5 o posterior en los participantes. Modo, topología y revisión deben coincidir. | Pruebas nativas de paquetes y operación degradada. Falta validar la sincronización de ajustes en radio real. |
| Windows 2.2.0 y ESP32 DevKit | USB CP2102 y paquete `field_dominion` con identidad `nvs-v1`; perfiles JSON v1. El aprovisionamiento puede sustituir NVS y emparejamientos. | Instalador y editor validados en software. Confirmar instalación USB, identidad y persistencia en cada montaje de campo. |
| Firmware y NVS | Identidad con `schema=1`; ajustes persistidos en JSON `v=1`, con revisión de configuración. Son contratos independientes de LoRa y Bluetooth. | Pruebas de codec y generación NVS. Validar reinicio, recuperación y migraciones futuras con flash física. |
| Android, firmware y `.iopota` | El perfil debe coincidir con el que anuncia el nodo. Android revisa tamaño y SHA-256; el ESP32 exige la firma de firmware y confirma la imagen antes de activarla. | Hay evidencia parcial de bancada. Validar la ruta completa con cada perfil objetivo antes de la distribución. |
| Consola Windows y GitHub Releases | ZIP x64 con nombre y metadatos esperados, SHA-256 publicado por GitHub y tag elegible para el canal estable. | CI valida selección de releases y extracción del ZIP que genera el empaquetador. |

Las guías de [Bluetooth](bluetooth-control.md), [LoRa](lora-protocol.md) y
[Windows](windows-flasher.md) describen las operaciones y restricciones por
interfaz.
