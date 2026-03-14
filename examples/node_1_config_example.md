# Ejemplo de configuracion para nodo 1

Compilar:

```bash
pio run -e node1
```

Efecto esperado:

- `IOP_NODE_ID = 1`
- `IOP_NODE_ROLE = 1`
- nodo de punto normal
- misma base de firmware que el resto

Archivos relevantes:

- `platformio.ini`
- `include/config/node_config.h`
- `include/config/pinout_config.h`
