# SMCUP-001: SR_UserPunishment reads the punishment type name without checking the type

- Original: SR_UserPunishment.dll 79bb1ac6 (SMC plugin), 0x1001E530 (called by 0x10003F70, 0x10004510, 0x10004ED0, 0x1000A3C0, 0x1000A910)
- Rewrite: `Punishment_GetTypeName` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/PunishmentUtil.cpp`
- Severity: crash

## What the original does

The name of a punishment type is `table[type - 1]` (the four names "block login" .. "block chat" at 0x1008998C). The type of an account row (0xB406) or of a punishment row (0xB407) comes from the account DB and is not checked.

## Effect

A type 0 (punishment log) or above 4 reads a word outside the table and uses it as a string, and as a format string in the list (see SMCUP-002): wrong text or an access violation that takes the console down.

## Fix

Return an empty text (or "unknown") outside 1..4.
