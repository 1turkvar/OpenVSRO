# SMCUD-033: The PET page shows only the low 32 bits of the pet's experience

- Original: SR_UserData.dll 3969a06d (SMC plugin), `CPetWindow::ReadPetData` 0x100175E0
  (selector 9, at 0x10017D42)
- Rewrite: `CPetWindow::ReadPetData` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/PetWindow.cpp`
- Severity: minor

## What the original does

The experience of a pet is read as an INT64 and written to the "Exp" cell with
`ListView_SetItemTextF(list, item, 5, "%ld", exp)`: both DWORDs are pushed, `%ld` takes only
the low one.

## Effect

An experience of 2^31 or more is shown wrong (negative or wrapped). The extra DWORD is ignored,
so there is no other effect.

## Fix

Use "%I64d".
