# SMCUP-002: SR_UserPunishment writes DB texts into its lists as format strings

- Original: SR_UserPunishment.dll 79bb1ac6 (SMC plugin), `CUserListWindow` 0x1000A3C0 and `CPunishmentWindow` 0x10004510 (cell helper 0x100175E0)
- Rewrite: `CUserListWindow::OnQueryAccountAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/UserListWindow.cpp`, `CPunishmentWindow::OnQueryPunishmentAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/PunishmentWindow.cpp`
- Severity: crash

## What the original does

The list cell helper `ListView_SetItemTextF(list, item, column, format, ...)` gets the user ID (user list), the type name, the executor, the shard name, the character name and info, the guide and the description (punishment log) as the format, without arguments.

## Effect

A "%" in any of those DB texts (a description typed by an operator, for instance) is formatted with garbage arguments: wrong text, or an access violation for "%s" that takes the console down when the account is queried.

## Fix

Pass the texts as the argument of "%s".
