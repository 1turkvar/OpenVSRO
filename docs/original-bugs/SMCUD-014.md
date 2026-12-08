# SMCUD-014 · Dispatch accepts an opcode outside the handler table

- Original SR_UserData.dll (3969a06d), CMainWindow::OnMsg (0x100016B0).
- Port JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/MainWindow.cpp.
- Severity: crash

The original indexes a fixed table by the incoming opcode. The port checks the message type and table bounds.
