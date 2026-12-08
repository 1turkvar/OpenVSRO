# SMCUE-042 · La búsqueda de la clave del cliente la borra si no puede abrirla

- Original `SR_UserEdit.dll` 1c54ae02, `0x10017FF0` (desde `0x10017E10`).
- Port `OpenSilkroadKey` en `CharPositionWindow.cpp`.

La página abre `HKLM\SOFTWARE\Joymax\Silkroad` con `RegCreateKeyExA` y borra la clave cuando la
acaba de crear. Cuando la creación falla, por ejemplo por falta de permisos, también llama a
`RegDeleteKeyA` sobre esa clave, que puede existir. Si la segunda clave
(`Silkroad_TestIn`) falla, la disposición es la de la primera llamada. Entonces vuelve a
cerrar la primera clave, que ya está cerrada. El port conserva el orden.
