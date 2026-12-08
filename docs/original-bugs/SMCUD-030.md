# SMCUD-030: SR_UserData passes a std::string object as the "%s" argument of a log line

- Original: SR_UserData.dll 3969a06d (SMC plugin), `CPetWindow::ReadPetData` 0x100175E0
  (selector 10, at 0x1001785D); the same pattern is in the item lists of the ITEM and GUILD ITEM
  pages (0x10013DB0, 0x100106E0)
- Rewrite: `CPetWindow::ReadPetData` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/PetWindow.cpp`
- Severity: crash

## What the original does

When the text tables have no name for the item's NameStrID128, the page logs
`SMLog(0x2000000, "^2Cannot find item name !!! (Item Code Name : %s)^0", strCodeName)` with the
`std::string` itself as the argument: its 28 bytes are copied onto the stack (`rep movsd`) and
`%s` reads the object's first DWORD as the text pointer.

## Effect

The first DWORD of a VC++ 2005 `std::string` is not a pointer to the text (it is the allocator
slot, then the start of the 16-byte inline buffer): the log line shows garbage or the console
crashes with an access violation whenever an item of the answer has a code name that is missing
from TextDataName.txt (an outdated SR_GameRefData folder).

## Fix

Pass `strCodeName.c_str()`.

## Port status

The port supplies the string's character data to the formatter.
