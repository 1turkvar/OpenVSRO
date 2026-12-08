# SMCUP-010: SR_UserPunishment looks up the texts of a failed punishment job without checking the codes

- Original: SR_UserPunishment.dll 79bb1ac6 (SMC plugin), `CPunishmentWindow` 0x10006310 (answer 0xB408)
- Rewrite: `CPunishmentWindow::OnPunishmentJobAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/PunishmentWindow.cpp`
- Severity: crash

## What the original does

The failure line "punishment job[%s] is failed : %s" takes the job name from a local table {"register", "update", "db error", "user already blocked", "invalid serialno", "invalid job"} at the index job and the error text at the index error + 1, without checking them.

## Effect

The GlobalManager sends job 0 or 1 and error 1..4, so the texts are right. Any other value (error 0 gives "update") reads outside the table; a wild pointer as "%s" takes the console down.

## Fix

Check the job (0, 1) and the error (1..4).
