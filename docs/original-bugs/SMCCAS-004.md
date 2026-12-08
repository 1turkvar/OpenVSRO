# SMCCAS-004: CAS leaks the massive message of "Confirm" when it gives up

- Original: CAS.dll 114f6433 (SMC plugin), 0x1000BA60 (`CProcessWindow::OnConfirm`)
- Rewrite: `CProcessWindow::OnConfirm` in `JMX_CommonServers/Tools/ServiceManager/Plugins/CAS/ProcessWindow.cpp`
- Severity: minor

## What the original does

"Confirm" allocates the massive message 0x3414 from the plugin's pool before it looks at the action. With "Set Completed" and an empty answer ("You must fill answer to complete item!") or with an unknown action ("Invalid Action!") it returns without sending or freeing it.

## Effect

Each such click loses a massive message (and its first part) of the pool.

## Fix

Allocate the message after the checks, or free it when giving up.
