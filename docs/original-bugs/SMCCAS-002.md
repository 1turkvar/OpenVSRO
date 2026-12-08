# SMCCAS-002: CAS puts the terminator of a full-length text one byte after its field

- Original: CAS.dll 114f6433 (SMC plugin), 0x1000CC30 (called by `CProcessWindow::OnQueryWaitListAck` 0x1000CCA0, 0xB413)
- Rewrite: `CopyItemText` in `JMX_CommonServers/Tools/ServiceManager/Plugins/CAS/ProcessWindow.cpp`
- Severity: wrong

## What the original does

The texts of each item of the waiting list are copied into the fixed fields of the item (64, 64, 40, 512, 20, 128, 1024 and 4000 characters) with a loop that copies up to the field's size and then writes the terminator after the last copied character.

## Effect

A text as long as its field, or longer, puts its terminator one byte after the field. After the statement (512) that byte is the item's state, which becomes 0 ("Issued"); after the answer (1024) it is the "user deleted" flag; after the chat log (4000) it is one byte after the item on the stack of the handler. The other fields are written after the one they follow, so the extra terminator is overwritten.

## Fix

Copy at most size - 1 characters (StringCchCopyA).
