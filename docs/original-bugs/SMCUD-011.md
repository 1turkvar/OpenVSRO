# SMCUD-011: closing the USER page's copy menu copies the user ID

- Original: SR_UserData.dll 3969a06d (SMC plugin), `CUserWindow::OnNotify` 0x1001D460 (menu
  0x1003B620..0x1003B880)
- Rewrite: `CUserWindow::OnNotify` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/UserWindow.cpp`
- Severity: minor

## What the original does

A right click on the result list builds a popup menu with the items "Copy to Clipboard [<user
ID>]" (command 0) and "Copy to Clipboard [<character>]" (command 1) for the selected row, tracks
it with `TPM_RETURNCMD` and copies the text of the returned command.

## Effect

`TrackPopupMenu` returns 0 when the menu is closed without a choice (Escape or a click outside),
which is the command of the user ID: the user ID replaces the clipboard and the log says "user
data copy to clipboard".

## Fix

Number the commands from 1.
