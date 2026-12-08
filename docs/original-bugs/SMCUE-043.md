# SMCUE-043 · Sin punto elegido, el cambio de posición usa el primero de la lista

- Original `SR_UserEdit.dll` 1c54ae02, `0x100178F0` (Update) y `0x10017BB0` (Clear).
- Port `CCharPositionWindow::OnUpdate` y `CCharPositionWindow::OnClear`.

El dato de cada elemento del combo de puntos es su índice en la lista, y el primero es 0. La
página no elige ningún elemento al cargar el archivo. El dato de un combo sin selección también
es 0. Si se pulsa Update sin elegir un punto, se manda el primer punto de gmwpfort.dat. Clear
vacía el combo pero conserva la lista y no vuelve a cargar el archivo. Tras otra consulta,
Update manda de nuevo el primer punto, aunque el combo no tenga elementos. El port conserva
ambas cosas.
