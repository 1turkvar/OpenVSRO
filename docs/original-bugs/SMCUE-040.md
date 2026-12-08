# SMCUE-040 · La longitud del nombre de un punto de gmwpfort.dat desborda la pila

- Original `SR_UserEdit.dll` 1c54ae02, lectura de los puntos en `0x10017C20` (desde `0x10017090`
  y `0x10017EE0`).
- Port `CCharPositionWindow::LoadWaypoints`.

Por cada punto, el archivo da la longitud del nombre (DWORD) y la página la pasa tal cual a
`fread` sobre un búfer de 261 bytes en la pila. No limita ni comprueba la longitud. Un archivo
dañado o manipulado con una longitud mayor escribe fuera del búfer, y la consola puede caerse
al crear la pestaña o al cargar otro archivo. Tampoco se comprueba ninguna lectura: un archivo
truncado añade puntos con datos sin leer. El port conserva la lectura.
