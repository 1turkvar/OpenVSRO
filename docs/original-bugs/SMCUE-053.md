# SMCUE-053 · El diálogo de HonorPoint acepta valores inválidos

- Original `SR_UserEdit.dll` 1c54ae02, `0x1002CC00` (OK de
  `CTrainingCampMemberHonorPointEditDlg`) y `0x1002DE20` (envío desde
  `CTrainingCampMemberWindow`).
- Port `Plugins/SR_UserEdit/TrainingCampMemberHonorPointEditDlg.cpp`,
  `CTrainingCampMemberHonorPointEditDlg::OnOK`.

OK lee los puntos nuevos con el validador numérico (`0x100100B0`), pero ignora su resultado. Si
el valor pasa de 2000000000, solo muestra el aviso `Invalid Honor Point Value! 0 ~ 2000000000`.
En los dos casos, el diálogo se cierra con IDOK. La página envía entonces el valor fuera de rango.
Si el texto no es numérico, el campo de los puntos nuevos queda sin escribir. El constructor no lo
inicializa, y se envía un valor de pila arbitrario. Un texto vacío envía 0. El port conserva el
comportamiento.
