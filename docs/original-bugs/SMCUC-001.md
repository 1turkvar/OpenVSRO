# SMCUC-001: UserControl adds a user row without checking its content and shard

- Original: UserControl.dll 0c9561a1 (SMC plugin), `CUserListWindow::AddUser` 0x100048A0 (called by the query answer 0xB200, 0x100022B0)
- Rewrite: `CUserListWindow::AddUser` in `JMX_CommonServers/Tools/ServiceManager/Plugins/UserControl/UserListWindow.cpp`
- Severity: crash

## What the original does

For every user of the 0xB200 answer the list takes the content name from `ISMServerArchitecture::FindContent(byContentID) + 1` and the shard name from `FindShard(wShardID) + 4` without checking either result.

## Effect

A user whose content or shard the console does not know (the GlobalManager answers with its own content user list, which can hold a shard that is not in the architecture the console received) makes the plugin read through a NULL pointer: the console goes down.

## Fix

Show an empty text (or the ID) when the content or the shard is not found.
