# SMCUE-063 · Mensaje de gremio en Char Stat.

- Módulo `smc-sr_useredit`
- Evidencia en `0x1000E6A0` y `CCharAttrWindow::OnQueryReply`

Cuando la consulta de atributos de personaje indica que no hay fila, el
original registra `Failed To Get Guild Information.` con nivel fatal. El
port conserva ese texto y deja los controles en el estado de la consulta.
