# SMCUE-051 · Las páginas de miembros no vacían su copia de filas al consultar

- Original `SR_UserEdit.dll` 1c54ae02, `0x1001EF30` (Guild Member Nick) y `0x1002D490` /
  `0x1002D1E0` (TrainingCampMember).
- Port `Plugins/SR_UserEdit/GuildMemberNickWindow.cpp`, `CGuildMemberNickWindow::OnQueryReply`, y
  `Plugins/SR_UserEdit/TrainingCampMemberWindow.cpp`, `CTrainingCampMemberWindow::OnQueryReply`.

La respuesta de consulta vacía la lista, pero no el mapa con la copia de las filas (por nombre de
personaje). Solo Clear y `Destroy` lo vacían. Tras un error de estado 2, `ResetControls`
vuelve a habilitar la consulta sin vaciarlo. Una consulta nueva se suma entonces a las filas de
la anterior, y un nombre repetido conserva la fila vieja (`insert` no sustituye). La primera
edición correcta redibuja la lista desde el mapa y vuelve a mostrar miembros de otro gremio o de
otro campo de entrenamiento. El port conserva el comportamiento.
