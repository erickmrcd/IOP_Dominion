# Perfil GATT IOP v1

UUID completo: prefijo de la tabla seguido de `-7b3a-4b6e-9f20-494f50444f4d`. Los UUID son estables en v1; no derivan de MAC. Todos los valores custom comienzan con versión `1`.

| Dominio | Servicio | Característica | Properties | Formato |
| --- | --- | --- | --- | --- |
| Device information / principal IOP | `d0101000` | Identity `d0101001` | READ | Identity variable, máximo 74 bytes |
| Node status | `d0102000` | Status `d0102001` | READ, NOTIFY | 20 bytes |
| Node status | `d0102000` | Remotes `d0102002` | READ, NOTIFY | 2 + 2*N bytes, máximo 18 |
| Node configuration | `d0103000` | Config `d0103001` | READ, WRITE | Lectura 35 bytes; escritura comando SET_CONFIG de 39 |
| Diagnostics | `d0104000` | Diagnostics `d0104001` | READ, NOTIFY | 20 bytes |
| Maintenance | `d0105000` | Command `d0105001` | WRITE | 4 o 39 bytes |
| Maintenance | `d0105000` | Response `d0105002` | READ, NOTIFY | 5 bytes |

Ejemplo de UUID principal completo: `d0101000-7b3a-4b6e-9f20-494f50444f4d`.

El advertising legacy incluye flags LE/general discoverable y UUID principal. El scan response contiene `IOP-NODE-%02u`, derivado del node_id. El nombre administrativo ALFA/BRAVO/CHARLIE se expone en Identity/Config y se puede editar sin alterar el advertising ni la identidad física.

El servicio Device Information estándar no se añade en v1: Identity agrupa versión de firmware, perfil de hardware, nombre, identidad, uptime y versiones BLE/LoRa. GAP/GATT y CCCD son gestionados por NimBLE.

Escrituras **con respuesta ATT** (`WRITE`, sin `WRITE_NR`). Un éxito ATT sólo confirma recepción del atributo: el resultado de dominio está en Response. El atributo Config vuelve a su snapshot aceptado al escribir; no expone el comando recibido como configuración efectiva. Response tiene longitud cero antes del primer comando completado; el cliente debe esperar un frame de 5 bytes para decodificarlo.

`IOP_ENABLE_BLE_CONFIG_WRITES=0` elimina WRITE de Config y devuelve unsupported a SET_CONFIG por Command. `IOP_ENABLE_BLE_DIAGNOSTICS=0` omite Diagnostics y rechaza GET_DIAGNOSTICS/RUN_SELF_TEST. BLE deshabilitado omite el stack completo. Con seguridad habilitada, ambos endpoints WRITE exigen cifrado/autenticación ATT; las lecturas y notifications de monitorización permanecen disponibles sin pairing. La política de estado siempre se aplica adicionalmente.

NOTIFY corresponde a CCCD `0x2902`, creado por NimBLE. Status cubre owner, estado local, availability, modo, errores, LoRa y fase de self-test. Remotes cubre Fresh/Stale/Offline. Diagnostics cubre comprobaciones de self-test y salud BLE. Config se vuelve a leer después de una respuesta success o cambio de revisión en Status.

Las notifications caben en MTU 23. Para SET_CONFIG usar MTU efectivo de al menos 42 (39 bytes + 3 ATT); se propone 64. Identity usa long read si supera MTU-1. v1 no define fragmentación propia ni utiliza escrituras parciales como actualización de configuración.

Codec y campos: [ble-protocol.md](ble-protocol.md). Integración Flutter: [mobile-integration.md](mobile-integration.md).
