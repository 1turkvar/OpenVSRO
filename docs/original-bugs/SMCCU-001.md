# SMCCU-001: ConcurrentUserLog adds the shard names to its combo box as format strings

- Original: ConcurrentUserLog.dll b8ae7b2b (SMC plugin), `CMainWindow::Create` 0x100012A0 (call of the combo box helper 0x10011020)
- Rewrite: `CMainWindow::Create` in `JMX_CommonServers/Tools/ServiceManager/Plugins/ConcurrentUserLog/MainWindow.cpp`
- Severity: low

## What the original does

For every shard of the architecture the window adds an item to the shard combo box with `ComboBox_AddStringFmtWithData(combo, wShardID, format, ...)`, passing the shard name (CERT_SHARD +4) as the format and no arguments (as SMCSN-001 in SR_Notice).

## Effect

A "%" in a shard name is formatted with garbage arguments: a wrong item text, or an access violation for "%s" while the plugin loads (the console then goes down).

## Fix

Pass the name as the argument of "%s".
