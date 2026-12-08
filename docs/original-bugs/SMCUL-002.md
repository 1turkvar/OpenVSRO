# SMCUL-002 · Crear el plugin informa éxito aunque falle la ventana

En SR_UserLog.dll, 0x10026B30 escribe el objeto y el nombre, llama a 0x10021CC0 y devuelve `true` sin leer su retorno. La consola puede recibir una instancia sin un HWND válido.

El port conserva el retorno en `CSR_UserLog::Create`.
