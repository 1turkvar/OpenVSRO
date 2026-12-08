# SMCUD-012: the Trijob Ranking query does not check the shard

- Original: SR_UserData.dll 3969a06d (SMC plugin), `CTrijobRankingWindow::OnQuery` 0x1001C000
- Rewrite: `CTrijobRankingWindow::OnQuery` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/TrijobRankingWindow.cpp`
- Severity: crash

## What the original does

"Query" looks up the shard of the selected combo item (`ComboBox_GetCurSelData`, 0 when nothing
is selected) with `FindShard` and writes its manager ID (CERT_SHARD +0x226) into the request
0x400C without checking the result. The other pages check the selection (or a name) first.

## Effect

With no shard in the combo box (a division without shards), `FindShard(0)` returns NULL and the
read of +0x226 takes the console down.

## Fix

Return when the shard is not found.

## Port status

The port stops the query when no shard is selected.
