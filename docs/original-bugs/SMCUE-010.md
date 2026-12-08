# SMCUE-010 · Los lectores de SR_GameRefData no se detienen al final del texto

- Original `SR_UserEdit.dll` 1c54ae02, lector de columnas `0x10051980` y
  `CLineParser::SetLine` en `0x10039090`.
- Port `RefData_ReadToken` (`Plugins/SR_UserEdit/RefDataParser.cpp`) y
  `CLineParser::SetLine` (`Plugins/SR_UserEdit/LineParser.cpp`).

Las dos funciones buscan el tabulador o el CRLF que cierra la columna o la fila,
pero no comprueban el 0 que termina el texto ni el tamaño del búfer de destino
(1 MB). Si la última columna de un archivo no acaba en CRLF, siguen leyendo y
copiando la memoria que hay después del texto. Una fila o una columna de más de
1 MB desborda el búfer de destino. El port conserva ese comportamiento.
