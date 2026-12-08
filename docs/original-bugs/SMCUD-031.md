# SMCUD-031: The PET page uses the character's ObjName128 as a format string

- Original: SR_UserData.dll 3969a06d (SMC plugin), `CPetWindow::ReadPetData` 0x100175E0
  (selector 9, at 0x10017BC5)
- Rewrite: `CPetWindow::ReadPetData` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/PetWindow.cpp`
- Severity: crash

## What the original does

The "Type" cell of a pet starts as "Unknown,(<RefObjID>)" and, when the CharacterData record of
the pet exists, is replaced by `sprintf_s(buffer, 0x80, pChar->ObjName128)`: the column of the
reference file is the format, without arguments.

## Effect

A "%" in the ObjName128 of a pet's CharacterData row is formatted with garbage arguments: a
wrong text, or an access violation for "%s" that takes the console down when the pet list
arrives. A name of 128 characters or more makes `sprintf_s` call the invalid parameter handler,
which ends the console.

## Fix

`sprintf_s(buffer, 0x80, "%s", pChar->ObjName128)`, or a truncating copy.

## Port status

The port uses a fixed format for the reference name.
