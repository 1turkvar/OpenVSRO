# SMCUE-013 · Un mensaje de carga de SR_GameRefData pierde su código de color

- Original `SR_UserEdit.dll` 1c54ae02, `0x10043FB0` (y `0x10044280`,
  `0x10044550`), texto en `0x100BBF1C`.
- Port `LoadRefDataList` (`Plugins/SR_UserEdit/GameRefData.cpp`).

Si la ruta de la lista no contiene `\`, la carga registra
`"2failed to load %s"`. A diferencia de los demás mensajes de error de la carga
(`"^2failed to load %s"`), le falta el `^`, así que la lista de registro muestra
un `2` delante del texto en lugar de colorearlo. Con las rutas fijas del plugin
(`SR_GameRefData\...`) ese camino no se da. El port conserva el texto.
