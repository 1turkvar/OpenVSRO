# SMCUL-001 · La lista vacía de divisiones interrumpe la creación

En SR_UserLog.dll, 0x10021CC0 llama a 0x10021F40 al construir la etiqueta de la segunda pestaña. Si la lista no tiene elementos, 0x10021F40 lanza `std::out_of_range("invalid list<T> subscript")`.

El port conserva la excepción en `CMainWindow::Create`.
