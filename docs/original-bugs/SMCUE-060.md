# SMCUE-060 · FindShard sin comprobación en Char PK y Occupation Nick

- Original `SR_UserEdit.dll` 1c54ae02, `0x10016A80` y `0x10016C10` (Char PK), `0x10030EC0` y
  `0x10031060` (Occupation Nick).
- Port `Plugins/SR_UserEdit/CharPKWindow.cpp` y `TrijobNickWindow.cpp` (`OnQuery`, `OnUpdate`).

Las cuatro funciones piden el shard con `ISMServerArchitecture::FindShard` y leen
`wManagerID` del resultado sin comprobar si es NULL. Char Name sí lo comprueba
(`cannot find shard information.`). Si el shard elegido desaparece de la arquitectura antes de
la petición, el plugin lee de la dirección 0x226 y cae. En `OnUpdate`, el shard es el guardado
en la última consulta. El port conserva el acceso. Es el mismo fallo que SMCUE-054 en otras
páginas.
