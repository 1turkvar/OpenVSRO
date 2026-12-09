# SMCSN-002: SR_Notice logs the shard of the notice answer without looking at it

- Original: SR_Notice.dll 61fd10c9 (SMC plugin), `CMainWindow` 0x10001570 (answer 0x8004 of
  the shard manager, unwrapped by the console from 0xB203)
- Rewrite: `CMainWindow::OnNoticeAck` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Notice/MainWindow.cpp`
- Severity: low (crash on an unexpected answer)

## What the original does

The answer is {BYTE result, WORD shard ID, string notice if the result is 1}. Both the success
("successfully sent notice [%s] : %s") and the failure log ("failed to send notice [%s]") take
the shard name from `ISMServerArchitecture::FindShard(shard ID) + 4` without checking that the
shard exists.

## Effect

An answer with a shard ID the console does not know is an access violation in the console. The
shard manager's failure answer is such a case: it is sent only when the shard manager has no
body of its own. The original shard manager then reads the shard ID through that missing body
and crashes first; the rewrite sends shard ID 0, which the console does not know.

## Fix

Check the result of `FindShard` and log the ID when the shard is unknown.
