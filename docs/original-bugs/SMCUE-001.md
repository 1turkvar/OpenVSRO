# SMCUE-001 · Cada redimensionamiento de pestañas pierde objetos GDI

- Original `SR_UserEdit.dll` 1c54ae02, `CTabWindow::LayoutTabs` en `0x100384A0`.
- Port `Plugins/Common/TabWindow2010.cpp`, caso equivalente a SMCSH-001.

La función guarda un nuevo DC compatible y una nueva bitmap en cada ejecución.
El DC y la bitmap anteriores dejan de ser alcanzables. Añadir pestañas, cambiar
la selección o variar el tamaño del área de pestañas aumenta el uso de GDI.
La implementación común conserva este comportamiento.
