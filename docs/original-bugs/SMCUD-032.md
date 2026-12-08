# SMCUD-032: The PET page shows a stale or uninitialised state text

- Original: SR_UserData.dll 3969a06d (SMC plugin), `CPetWindow::ReadPetData` 0x100175E0
  (selector 9, 0x10017C31..0x10017C98)
- Rewrite: `CPetWindow::ReadPetData` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/PetWindow.cpp`
- Severity: minor

## What the original does

The "State" cell is a 1 KB stack buffer that is not initialised and not reset between the rows:
state 0 writes "dead"; bit 0 writes "alive"; bit 1 then does
`sprintf_s(buffer, 0x400, "%s & %s", buffer, "summoned")`, with the buffer as both the
destination and an argument. A state with bit 1 but not bit 0, or with neither bit but other
bits set, never writes the buffer first.

## Effect

Such a pet shows the state of the previous row (with " & summoned" appended), or for the first
row whatever was on the stack, possibly without a terminator. Formatting a buffer into itself is
undefined behaviour in `sprintf_s`; with the VC++ 2005 CRT the output happens to be right for
"alive & summoned".

## Fix

Build the text in a separate, initialised buffer for every row.

## Port status

The port initializes the state buffer before rendering the first row.
