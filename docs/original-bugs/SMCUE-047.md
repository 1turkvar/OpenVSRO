# SMCUE-047 · gmwpfort.dat se abre para escritura

- Original `SR_UserEdit.dll` 1c54ae02, `0x10017C20`.
- Port `CCharPositionWindow::LoadWaypoints`.

La página solo lee el archivo de puntos, pero lo abre con `fopen_s` en modo `"rb+"` (lectura y
escritura). Con el cliente en una carpeta protegida, como Program Files, o con el archivo de solo
lectura, la apertura falla. Entonces la consola registra "Cannot load waypoint file" aunque el
archivo se pueda leer. El port conserva el modo.
