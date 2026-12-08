# SMCCAS-005: CAS never clears the form of the GM who dropped a CAS item

- Original: CAS.dll 114f6433 (SMC plugin), 0x1000D260 (`CProcessWindow::OnUpdateItemNotify`, 0x3415 with update 3, "Move To Wait List")
- Rewrite: `CProcessWindow::OnUpdateItemNotify` in `JMX_CommonServers/Tools/ServiceManager/Plugins/CAS/ProcessWindow.cpp`
- Severity: wrong

## What the original does

When an item goes back to the waiting list the plugin clears the item's GM name and charge time, refreshes its row, and then compares the logged-in user with the item's GM name to clear the "Process" form of that GM.

## Effect

The GM name was just cleared, so the comparison only matches an empty user ID: the form of the GM who moved the item back keeps showing it (with "Confirm" already off).

## Fix

Compare before clearing the name.
