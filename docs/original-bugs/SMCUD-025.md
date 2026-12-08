# SMCUD-025 · Bind options copy uses an uninitialized column count

- Original SR_UserData.dll (3969a06d), CChildBindOptWindow::OnCopy (0x10014900).
- Port JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/ChildBindOptWindow.cpp.
- Severity: uninit-read

The copy callback reads a column count that the dialog never initializes. The port sets the count to the columns created by OnInitDialog.
