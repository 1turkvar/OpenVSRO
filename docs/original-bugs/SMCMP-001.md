# SMCMP-001 · La ventana devuelve `false` tras crearse

- Original `ModulePatch.dll` (`8d75638a`). `CModulePatchWindow::Create` (`0x10001CC0`) deja `AL` en cero después de crear los controles e inicializar el estado.
- `CModulePatch::Create` (`0x10001140`) publica el plugin y devuelve `true` independientemente de ese resultado. El port conserva ese comportamiento.
- La creación del plugin informa éxito incluso si falla el comprobador de versiones o la ventana.
