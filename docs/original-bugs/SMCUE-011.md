# SMCUE-011 · La carga de un archivo de texto vacío lee fuera del búfer o lo pierde

- Original `SR_UserEdit.dll` 1c54ae02, `0x10051770`.
- Port `RefData_LoadTextFile` (`Plugins/SR_UserEdit/RefDataParser.cpp`).

La función salta siempre el primer carácter UTF-16 (la BOM) y convierte
`(tamaño / 2) - 1` caracteres. Con un archivo de 0 o 1 bytes esa cuenta vale
-1, y `WideCharToMultiByte` trata el texto como terminado en 0 a partir de una
posición fuera del búfer leído. Si la conversión devuelve 0 caracteres, la
función devuelve NULL sin liberar el búfer del archivo. El port conserva la
lectura y la pérdida.
