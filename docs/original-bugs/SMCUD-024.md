# SMCUD-024 · ITEM and GUILD ITEM add list columns again on each response

- Original SR_UserData.dll (3969a06d), CItemWindow::ReadItems (0x10013DB0) and CGuildItemWindow::ReadItems (0x100106E0).
- Port JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/UserDataUtil.cpp.
- Severity: minor

The dialog setup inserts the five columns. The item response inserts them again. The port preserves this behavior.
