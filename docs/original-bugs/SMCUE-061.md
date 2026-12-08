# SMCUE-061 · Textos de respuesta sin terminador en Char Name y Occupation Nick

- Original `SR_UserEdit.dll` 1c54ae02, `0x10015590` (lista de personajes de Char Name) y
  `0x10030BB0` (consulta de Occupation Nick).
- Port `Plugins/SR_UserEdit/CharNameChangeWindow.cpp` (`OnCharacterList`) y
  `TrijobNickWindow.cpp` (`OnQueryReply`).

Char Name lee cada fila como un bloque de 68 bytes (`CharID` y un nombre de 64 bytes). Después
pasa el nombre a la lista con `"%s"`. Occupation Nick lee el apodo en un búfer de pila de
17 bytes sin inicializar y lo copia con `strlen`. Ninguna de las dos funciones termina el texto.
Si el gestor manda un nombre de 64 bytes o un apodo de 17 bytes sin cero, el texto sigue con lo
que haya detrás en la pila. No se ha comprobado si el gestor puede llenar el campo sin cero. El
port conserva la lectura.
