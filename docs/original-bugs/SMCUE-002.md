# SMCUE-002 · Los campos PK truncan el número al ancho de destino

- Original `SR_UserEdit.dll` 1c54ae02, `0x1000FE90`, `0x10010000` y `0x100100B0` desde `0x10016C10`.
  La variante de 64 bits `0x1000FF40` (`_atoi64`) y la copia `0x1001C4F0` (`int`) se comportan
  igual.
- Port `Plugins/SR_UserEdit/DialogControls.h`, plantilla `ReadUserEditNumber`, compartida por
  todas las páginas y diálogos que leen números (el original llama a esas cinco funciones desde
  Char PK, Char Stat., los diálogos de objeto, ChestGold, TrainingCamp y HonorPoint).

La validación acepta el conjunto de caracteres `-0123456789` y convierte con
`atol`. Comprueba el cero después de convertir al ancho de destino. Así, el
campo BYTE acepta `257` como `1` y rechaza `256`. El texto exacto `0` se
acepta como caso especial. El port conserva la conversión.
