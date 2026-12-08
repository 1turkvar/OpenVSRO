# SMCUP-007: SR_UserPunishment adds the shard names to its combo box as format strings

- Original: SR_UserPunishment.dll 79bb1ac6 (SMC plugin), `CPunishmentWindow::Create` 0x10003F70 (combo box helper 0x10017C70)
- Rewrite: `CPunishmentWindow::Create` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/PunishmentWindow.cpp`
- Severity: low

## What the original does

For every shard of the architecture the punishment page adds an item to the shard combo box with `ComboBox_AddStringFmtWithData(combo, pShard, format, ...)`, passing the shard name (CERT_SHARD +4) as the format and no arguments (the same as SMCSN-001).

## Effect

A "%" in a shard name is formatted with garbage arguments: a wrong item text, or an access violation for "%s" while the plugin loads.

## Fix

Pass the name as the argument of "%s".
