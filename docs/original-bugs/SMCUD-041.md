# SMCUD-041 · Alliance columns use indices continuing from the member list

- Original SR_UserData.dll (3969a06d), CGuildWindow::Create (0x10011EF0).
- Port JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/GuildWindow.cpp.
- Severity: minor

Alliance columns reuse the member list's column counter. The port preserves the original indices.
