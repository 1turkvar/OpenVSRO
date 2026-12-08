# SMCCAS-008: CAS opens a direct GM call on the shard selected when the answer arrives

- Original: CAS.dll 114f6433 (SMC plugin), 0x10001FB0 (`CDirectGMCallWindow::OnOnlineCharJIDAck`, 0x800A {2})
- Rewrite: `CDirectGMCallWindow::OnOnlineCharJIDAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/CAS/DirectGMCallWindow.cpp`
- Severity: wrong

## What the original does

"Create GM Call" asks the shard manager of the selected shard for the character's JID. When the answer arrives, the plugin invites the character with the shard selected in the combo box at that moment.

## Effect

If the GM changes the shard while the request is pending, the chat dialog shows the other shard and the chat log is saved (0x7418) with it.

## Fix

Keep the shard of the request.
