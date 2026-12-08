# SMCUD-003 · El menú de historial puede consultar al cerrarse

- Original `SR_UserData.dll` SHA-256 `3969a06df44e2669913dc520d8372fd39025244ccc1ef9982f1eeedcfba6f446`, `0x10013A30` y `0x10010380`.
- ITEM y GUILD ITEM abren «Show History by Serial» sobre un resultado. La ruta continúa al cerrarse el menú e inicia una consulta de historial cuando encuentra la shard.
- Se conserva en `ShowItemHistory`. La consulta es de solo lectura.
