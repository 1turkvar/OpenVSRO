# SMCUP-009: SR_UserPunishment puts the begin time of a punishment into the end time picker

- Original: SR_UserPunishment.dll 79bb1ac6 (SMC plugin), `CPunishmentWindow` 0x10004ED0 (called when a log row is selected, 0x100064E0)
- Rewrite: `CPunishmentWindow::ShowPunishment` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/PunishmentWindow.cpp`
- Severity: wrong

## What the original does

The begin of the punishment is sent to the date picker 1030 and to the time picker 1033 (the end's) instead of 1031; the end then goes to 1032 and 1033.

## Effect

The begin time picker keeps the time it had (the time of "Set Duration" or of a previous row). An operator who updates the selected punishment sends that time as the begin of the block.

## Fix

Use the begin time picker (1031).
