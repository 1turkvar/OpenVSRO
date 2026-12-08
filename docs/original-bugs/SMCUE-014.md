# SMCUE-014 · La experiencia de nivel se lee con 32 bits

- Original `SR_UserEdit.dll` 1c54ae02, `RefLevelExpOffset::Read` en `0x1003B100`.
- Port `RefLevelExpOffset::Read` (`Plugins/SR_UserEdit/RefRecords.cpp`).

`RefLevelExpOffset::Exp_C` es un entero de 64 bits, pero la columna se lee con
`CRefDataParser::GetInt` (`atol`, 32 bits con signo) y luego se extiende. La
experiencia de los niveles que pasa de 2147483647 no se guarda bien (el CRT de
VC8 la satura). El lector tiene una variante de 64 bits (`0x10039460`,
`_atoi64`) que nadie llama. El port conserva la lectura de 32 bits.
