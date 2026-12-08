# SMCUE-045 · El error de Occupation dice "Character PK Data"

- Original `SR_UserEdit.dll` 1c54ae02, respuesta de actualización `0x1001BBF0`.
- Port `CCharTrijobWindow::OnUpdateReply`.

Cuando falla el cambio de ocupación, la página registra "Failed To Update Character PK Data: %s",
el mismo texto que la página Char PK. El registro no indica que el fallo fue de la ocupación. El
port conserva el texto.
