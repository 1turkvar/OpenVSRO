# SMCUE-046 · Tras cambiar un gremio, el SP original queda desactualizado

- Original `SR_UserEdit.dll` 1c54ae02, respuesta satisfactoria en `0x100218D0`.
- Port `CGuildWindow::OnUpdateReply`.

Después de guardar, la página copia los valores nuevos a la columna "Original": nombre (1030 a
1027), nivel (1032 a 1029) y revisiones del emblema (1036 a 1034, 1035 a 1033). El SP debería
pasar de 1031 a 1028, pero el texto de 1031 se escribe otra vez en 1031. El SP original sigue con
el valor de la consulta anterior. El port conserva el campo.
