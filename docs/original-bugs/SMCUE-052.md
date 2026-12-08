# SMCUE-052 · Textos equivocados en la página TrainingCamp

- Original `SR_UserEdit.dll` 1c54ae02, `0x1002FC10` (respuesta de consulta, editor 15) y
  `0x10030370` (respuesta de borrado, editor 16).
- Port `Plugins/SR_UserEdit/TrainingCampWindow.cpp`, `CTrainingCampWindow::OnQueryReply` y
  `CTrainingCampWindow::OnDeleteReply`.

Cuando el personaje no tiene campo de entrenamiento, el registro dice
`Failed To Get Guild Information.` (texto de la página Guild). Un borrado correcto se anuncia con
`Succeeded To Update TrainingCamp`, y sus errores con `Failed To Update TrainingCamp: %s`, como
si fuera una actualización. El port conserva los textos.
