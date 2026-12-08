# SMCSN-001: SR_Notice adds the shard names to its combo box as format strings

- Original: SR_Notice.dll 61fd10c9 (SMC plugin), `CMainWindow::Create` 0x100010F0 (call of the
  combo box helper 0x1000EEE0)
- Rewrite: `CMainWindow::Create` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Notice/MainWindow.cpp`
- Severity: low

## What the original does

For every shard of the architecture the window adds an item to the shard combo box with the
formatting helper `ComboBox_AddStringFmtWithData(combo, pShard, format, ...)`, passing the shard
name (CERT_SHARD +4) as the format and no arguments.

## Effect

A "%" in a shard name is formatted with garbage arguments: a wrong item text, or an access
violation for "%s" while the plugin loads (the console then goes down).

## Fix

Pass the name as the argument of "%s".
