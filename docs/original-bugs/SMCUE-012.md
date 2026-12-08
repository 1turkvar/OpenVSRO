# SMCUE-012 · Las cargas de SR_GameRefData pierden memoria al fallar

- Original `SR_UserEdit.dll` 1c54ae02, cargas de registros `0x1003C500`,
  `0x1003C640`, `0x1003C780`, `0x1003C8C0`, `0x1003CA30`, `0x1003CB60`,
  `0x1003CDE0`, `0x10044FF0`, `0x10045130` y `0x10045290`; listas `0x10043FB0`,
  `0x10044280` y `0x10044550`.
- Port `LoadRefDataFile` y `LoadRefDataList` (`Plugins/SR_UserEdit/GameRefData.cpp`).

Cuando `Read` de un registro falla, la carga muestra la aserción y devuelve
false sin borrar el registro a medio leer. Las cargas de lista crean su lector
con `new` y solo lo borran al terminar bien: si el archivo de la lista no se
abre, si su ruta no tiene barra invertida o si falla uno de los archivos que
nombra, el lector, su búfer de 1 MB y el texto del archivo quedan perdidos.
El port conserva esas salidas.
