# Arquitectura BLE de nodos de campo

`feature/game-nodes-ble` amplía `feature/game-nodes-core` con administración local GATT sobre NimBLE-Arduino 2.3.6. Hardware, pinout y SPI compartido permanecen como referencia física existente.

```text
NimBLE callback (tarea host)
  -> copia binaria acotada / cola FreeRTOS estática
  -> BleManager::update (loop normal, máximo 2 comandos por vuelta)
  -> executeBleRequest / BleAccessPolicy
  -> BleApplicationApi implementada por App
  -> MatchConfig, GameLogic, DistributedState, GameModeEngine, SelfTest
  -> codec explícito / caché GATT / respuesta y notifications
```

## Capas

```text
include/config/ble_config.h       flags y límites centrales
src/ble/
  ble_manager.h/.cpp             transporte, GATT y cola; único consumidor de NimBLE
  ble_protocol.h/.cpp            UUID, enums, DTO y codec portátil
  ble_access_policy.h/.cpp       autorización central portátil
src/app/
  ble_application_api.h/.cpp     interfaz de aplicación y despacho portátil
  app.h/.cpp                    adaptación a módulos existentes
test/test_native_ble/test_main.cpp
```

BLE no accede a GPIO, SPI, LCD, state machine ni al transporte radio. La API aplica el nuevo `MatchConfig`, configura tiempos mediante `GameLogic`, actualiza las capas distribuidas y marca un anuncio pendiente. El loop radio normal envía `MATCH_CONFIG_ANNOUNCE` cuando se sale físicamente del selector. El protocolo LoRa conserva su payload actual: anuncia un resumen, no propaga automáticamente nombre, tiempos ni todo MatchConfig. La adopción completa entre nodos sigue parcial y pendiente de radio real.

La identidad lógica sigue en `include/config/node_config.h`; `node_id` y rol son de compilación. App posee una copia de `NodeRuntimeConfig` y un nombre de 17 bytes para ajustes volátiles. El DTO binario se transforma en modelos existentes; no contiene reglas de modos. Cambiar modo/número de nodos reconstruye topología mediante los helpers del core. Se preservan tickets, flags y otros campos de MatchConfig no expuestos; la topología derivada del modo se reconstruye conforme al core.

## Concurrencia y límites

- Una conexión administradora; `CONFIG_BT_NIMBLE_MAX_CONNECTIONS=1` coincide con `kMaxConnections`. v1 exige ese valor; ampliar conexiones requiere respuestas por cliente y revisar seguridad.
- Cola de 8 eventos estáticos, envío/recepción sin espera. Las callbacks sólo copian buffers, encolan y sirven caché; no ejecutan trabajo de dominio.
- La sesión de conexión invalida eventos tras desconexión. La autorización se comprueba al procesar, incluyendo autenticación capturada y autenticación actual. No se autoriza un comando sólo porque fue encolado en otro estado.
- Cola llena: latch `QueueOverflow`; una bandeja adicional registra el último comando rechazado con su sesión. El runtime responde `rejected`. Una ráfaga abusiva puede reemplazar rechazos anteriores; la app debe usar un único comando pendiente, timeout y lectura de reconciliación. No reintentar ciegamente escrituras.
- Las lecturas usan snapshots codificados publicados por el loop, con antigüedad normal máxima de 250 ms más la duración de una vuelta. No son consultas síncronas al hardware.
- Estado/remotos/diagnóstico notifican cambios como máximo cada 250 ms; uptime aislado no provoca notifications. Suscripción, conexión y `REQUEST_SNAPSHOT` fuerzan publicación. Las respuestas de comando tienen notificación inmediata independiente del límite.
- No hay JSON ni `Arduino String` en código de aplicación BLE. NimBLE gestiona internamente memoria de su stack y valores ATT; la cola y paquetes de aplicación son acotados.

Durante selector/self-test el runtime de captura permanece suspendido como en el firmware base. La atención radio en esos modos conserva las limitaciones existentes. BLE sigue atendido en cada vuelta, incluido splash/self-test; la capa BLE no añade `delay` ni espera por una app móvil. La radio base sigue usando TX síncrono: el tiempo máximo del loop completo requiere medición física.

## Estado

IMPLEMENTADO: perfil GATT v1, codec, cola, API, política física, cambios locales volátiles, diagnóstico, notifications y extensión del self-test.

PARCIAL: seguridad opcional con passkey provisionado, mantenimiento interactivo, propagación de configuración LoRa limitada al resumen existente, modos KOTH/RUSH heredados.

PENDIENTE DE VALIDACIÓN FÍSICA: discovery, ATT/MTU, seguridad móvil, reconexión, coexistencia de radio/LCD y comportamiento de las cargas externas.
