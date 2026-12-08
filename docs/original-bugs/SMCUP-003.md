# SMCUP-003: SR_UserPunishment copies the selected accounts even when none is selected

- Original: SR_UserPunishment.dll 79bb1ac6 (SMC plugin), `CUserListWindow` 0x1000A910 (modes 1 and 2, from the list's popup menu 0x1000B220)
- Rewrite: `CUserListWindow::CopyToClipboard` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/UserListWindow.cpp`
- Severity: crash

## What the original does

The two "Copy SelectedItem" commands walk the selected rows with a do/while loop that starts with the first selected item (LVM_GETNEXTITEM -1) and reads its item data before checking it.

## Effect

With no row selected the item is -1, LVM_GETITEM fails, the item data is NULL and the plugin reads the account through it: the console goes down on a right click and a copy command over an empty selection.

## Fix

Check the item for -1 before the loop.
