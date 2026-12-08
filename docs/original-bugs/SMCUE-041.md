# SMCUE-041 · El tamaño de InstallPath se pasa sin inicializar

- Original `SR_UserEdit.dll` 1c54ae02, `0x10017E10` (desde `0x10017090`).
- Port `FindWaypointFile` en `CharPositionWindow.cpp`.

La búsqueda de `Setting\gmwpfort.dat` lee el valor `InstallPath` del cliente con
`RegQueryValueExA`. La variable del tamaño no se inicializa, aunque la función la lee como el
tamaño del búfer de 261 bytes. Con un valor menor que la ruta, la lectura falla y la consola
registra "SilkRoad Client is not Installed" con el cliente instalado. Con un valor mayor que el
búfer, una ruta larga puede escribir fuera de él. El port conserva la variable sin inicializar.
