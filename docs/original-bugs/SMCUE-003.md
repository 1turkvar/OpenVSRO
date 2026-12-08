# SMCUE-003 · El apodo original queda desactualizado tras editarlo

- Original `SR_UserEdit.dll` 1c54ae02, respuesta satisfactoria en `0x10030CD0`.
- Port `CTrijobNickWindow::OnUpdateReply`.

Después de guardar, la ventana escribe el apodo nuevo en el campo editable
`1091`. El campo de apodo original `1090` todavía muestra el resultado de la
consulta anterior. Otra consulta vuelve a rellenar ambos controles.
