# SMCUE-050 · Guild Member Nick redibuja la lista con objetos std::string como "%s"

- Original `SR_UserEdit.dll` 1c54ae02, `0x1001F2D0` (desde `0x1001F4B0`, tras una respuesta
  correcta de la edición de apodo).
- Port `Plugins/SR_UserEdit/GuildMemberNickWindow.cpp`, `CGuildMemberNickWindow::RefreshList`.

Al rehacer la lista desde la copia de las filas, la página copia la clave y el valor del mapa a
dos `std::string` y los pasa por valor, como argumentos variádicos, a `ListView_SetItemTextF`
con el formato `"%s"` (el original copia los 28 bytes del objeto a la pila con `rep movsd`). El
formato toma como puntero el primer DWORD del objeto, que en la `std::string` de VC++ 2005 es el
hueco del asignador y no está inicializado. Tras cambiar un apodo, la lista muestra basura o
`(null)` en las dos columnas, o el plugin cae si el valor apunta a memoria no legible. El port
conserva la llamada.
