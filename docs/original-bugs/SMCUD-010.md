# SMCUD-010: SR_UserData uses shard names, user IDs and character names as format strings

- Original: SR_UserData.dll 3969a06d (SMC plugin): the shard combo boxes of
  `CCharacterWindow::Create` 0x1000E760, `CTrainingCampWindow::Create` 0x1001AC80 and
  `CTrijobRankingWindow::Create` 0x1001BC80 (combo helper 0x1003C8E0); the cells of
  `CUserWindow::AddUserRow` 0x1001CCB0 (list helper 0x1003C260); the menu items of
  `CUserWindow::OnNotify` 0x1001D460 (menu helper 0x1003B7D0)
- Rewrite: the same functions in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/CharacterWindow.cpp`,
  `TrainingCampWindow.cpp`, `TrijobRankingWindow.cpp` and `UserWindow.cpp`
- Severity: crash

## What the original does

- Every shard combo box gets one item per shard with
  `ComboBox_AddStringFmtWithData(combo, wID, format, ...)`, the shard name (CERT_SHARD +4) as
  the format and no arguments (as SMCSN-001).
- The USER page writes the shard name, the user ID and the character name of every answer row
  with `ListView_SetItemTextF(list, item, column, format, ...)`, each text as the format.
- Its right-click menu formats "Copy to Clipboard [%s]" with the user ID or the character name
  and passes the result as the format of `AppendItemF`.

## Effect

A name containing formatting characters can display incorrectly or cause the console to terminate.

## Fix

Pass the texts as the argument of "%s".

## Port status

The port treats these values as display text.
