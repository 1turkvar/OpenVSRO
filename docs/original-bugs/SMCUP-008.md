# SMCUP-008: SR_UserPunishment checks the serial number of a new punishment against 1

- Original: SR_UserPunishment.dll 79bb1ac6 (SMC plugin), `CPunishmentWindow` 0x10005480 ("Register")
- Rewrite: `CPunishmentWindow::OnRegister` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/PunishmentWindow.cpp`
- Severity: minor

## What the original does

Before it sends a new punishment the page refuses it with "SerialNo is not 0" when the serial number field is 1, not when it is any value other than 0.

## Effect

A serial number other than 0 and 1 goes to the GlobalManager with the register job. In practice the field is empty after "New" (the only way to enable "Register"), so the check does not matter.

## Fix

Compare with 0.
