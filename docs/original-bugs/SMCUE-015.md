# SMCUE-015 · Las opciones mágicas por raza no se filtran

- Original `SR_UserEdit.dll` 1c54ae02, `0x1003BB60` (lo consulta `0x1003BAB0`).
- Port `CGameRefData::BuildMagicOptionSets` (`Plugins/SR_UserEdit/GameRefData.cpp`).

Para cada fila de MagicOptionAssign.txt la función recorre sus 25 ranuras
`AvailMOpt`. El corte de la ranura exige que el texto esté vacío y sea `"xxx"` a
la vez, así que no se da nunca. Además, la ranura no se compara con ninguna
opción: por cada ranura se añaden al conjunto de la raza todas las opciones de
MagicOption.txt con `Service == 1`. El resultado es que cada raza que aparece en
MagicOptionAssign.txt recibe todas las opciones en servicio, sin tener en cuenta
la asignación. El port conserva el recorrido.
