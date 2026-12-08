# SMCUD-013: the USER page copies the rows of earlier queries

- Original: SR_UserData.dll 3969a06d (SMC plugin), `CUserWindow::QueryAll` 0x1001C5B0,
  `CUserWindow::ReadUserData` 0x1001CD40, `CUserWindow::CopyUsersToClipboard` 0x1001D130
- Rewrite: the same functions in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/UserWindow.cpp`
- Severity: minor

## What the original does

Every answer row is allocated and kept in the page's row list, and shown in the list view. A new
query empties the list view but not the row list; only "Clear" (and the plugin's Destroy) frees
the rows. "CopyToClipboard" copies the row list.

## Effect

After several queries the list shows only the last results, but the clipboard gets the rows of
every query since the last "Clear", and the rows stay allocated.

## Fix

Call `ClearUsers` (keeping the query flag) before sending a new query.
