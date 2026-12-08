# SMCCAS-003: CAS formats the texts of a new CAS item with the texts as format strings

- Original: CAS.dll 114f6433 (SMC plugin), 0x1000D260 (`CProcessWindow::OnUpdateItemNotify`, 0x3415 with update 0)
- Rewrite: `CProcessWindow::OnUpdateItemNotify` in `JMX_CommonServers/Tools/ServiceManager/Plugins/CAS/ProcessWindow.cpp`
- Severity: crash

## What the original does

When the division manager notifies a new CAS item, the plugin copies each of its texts (characters, account, statement, GM, memo, answer, chat log) into the item with `sprintf_s(field, size, text)`: the text the user typed in the game is the format string.

## Effect

A "%" in the user's statement or in the chat gives a wrong text or an access violation in the console. A text longer than its field makes `sprintf_s` call the invalid parameter handler, which ends the console.

## Fix

`strcpy_s`/`StringCchCopyA` (or "%s").
