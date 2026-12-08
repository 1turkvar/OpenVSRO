# SMCUE-054 · FindShard sin comprobación en Guild Member Nick y TrainingCamp

- Original `SR_UserEdit.dll` 1c54ae02, `0x1001F5E0` y `0x1001FB80` (Guild Member Nick),
  `0x1002FD70`, `0x1002FF60` y `0x100300C0` (TrainingCamp), `0x1002D630` (TrainingCampMember).
- Port `Plugins/SR_UserEdit/GuildMemberNickWindow.cpp`, `TrainingCampWindow.cpp` y
  `TrainingCampMemberWindow.cpp` (`OnQuery`, `EditNick`, `OnDelete`, `OnUpdate`).

Estas funciones piden el shard con `ISMServerArchitecture::FindShard`. Después leen
`wManagerID` del resultado sin comprobar si es NULL. Otras funciones sí lo comprueban, como el
borrado y el cambio de puntos de honor de TrainingCampMember (`Cannot find shard information`);
Char PK y Occupation Nick tampoco (SMCUE-060). Si el shard elegido desaparece de la arquitectura antes de la
petición, el plugin lee de la dirección 0x226 y cae. En `EditNick` y en `OnDelete`/`OnUpdate`,
el shard es el guardado en la última consulta. El port conserva el acceso.
