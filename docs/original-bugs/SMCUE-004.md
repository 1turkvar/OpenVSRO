# SMCUE-004 · El nombre del shard se usa como cadena de formato

- Original `SR_UserEdit.dll` 1c54ae02: el `Create` de cada página (p. ej. `0x10016550`) llama a
  `0x1004D800` (`_vsnprintf_s` + `CB_ADDSTRING` + `CB_SETITEMDATA`) con el nombre del shard como
  formato y sin argumentos.
- Port `Plugins/SR_UserEdit/DialogControls.cpp`, función `FillUserEditShards`.

Un nombre de shard con `%` se formatea leyendo argumentos que no existen: el texto del combo
sale alterado o el plugin cae (`%s`, `%n`). Con los nombres habituales no hay efecto visible. El
port conserva la llamada.
