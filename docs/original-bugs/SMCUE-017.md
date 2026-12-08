# SMCUE-017 · Una fila de texto incompleta hereda valores de la anterior

- Original `SR_UserEdit.dll` 1c54ae02, `0x1003B800`.
- Port `CGameRefData::LoadTextData` (`Plugins/SR_UserEdit/GameRefData.cpp`).

La carga de TextDataName.txt, TextUISystem.txt y TextQuest.txt guarda la clave
(columna 1) y el texto (columna 8) de cada fila en dos cadenas que no se vacían
entre filas. Si una fila no tiene la columna 8, se inserta con el texto de la
fila anterior. Si no tiene la columna 1, se intenta insertar con la clave
anterior, y la tabla conserva el primer valor. El port conserva ese
comportamiento.
