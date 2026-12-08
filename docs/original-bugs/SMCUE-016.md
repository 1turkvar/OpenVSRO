# SMCUE-016 · Los registros de referencia no se liberan nunca

- Original `SR_UserEdit.dll` 1c54ae02, mapas del almacén (constructores
  `0x1000A480`, `0x1000AAF0`, `0x1000AF90`, `0x1000B540`, `0x1000BA50`,
  `0x1000BFC0`, `0x1000C560`, `0x1000CA00`, `0x1000CDE0`, `0x1000D590`) y
  destructor del almacén `0x100036C0`.
- Port `CRefRecordMap` (`Plugins/SR_UserEdit/GameRefData.h`).

Los mapas de registros borran los objetos que contienen en su constructor,
cuando todavía están vacíos. El destructor solo destruye los nodos. Al cerrar el
plugin (`CMainWindow::Destroy`) o cuando la carga falla, el almacén se destruye
y todos los registros creados con `new` quedan perdidos. El port conserva el
borrado en el constructor.
