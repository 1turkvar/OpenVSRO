# SMCST-001 · Crear el plugin informa éxito aunque falle el diálogo

En SR_Statistics.dll, 0x100010C0 escribe el objeto y el nombre, llama a 0x100018C0 y devuelve `true` sin leer su retorno. La consola puede recibir una instancia sin un HWND válido.

El port conserva el retorno en `CSR_Statistics::Create`.
