# SMCSC-005: ServerControl trusts the IDs and error codes of the answers

- Original: ServerControl.dll f847dbbf (SMC plugin), `CServerControlWindow` 0x10011660,
  0x100117C0, 0x10011920, 0x10011A80 (error texts), 0x10011BF0 (machine status), 0x100123F0
  (shard service type)
- Rewrite: `CServerControlWindow::OnLaunchAck` / `OnShutdownAck` / `OnShutdownSaveAck` /
  `OnServiceAck` / `OnMachineStatusAck` / `OnSetShardServiceAck` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/ServerControl/ServerControlWindow.cpp`
- Severity: low

## What the original does

- The failure texts of 0xB006 / 0xB007 / 0xB308 / 0xB008 are taken from static tables with
  `table[code - 1]`, without checking the code (the tables have 4, 4, 4 and 3 entries).
- 0xB009 dereferences the body of the answer (`pBody->pMachine`) without checking it, on both
  the success and the failure path.
- 0xB011 logs the name of the shard of the answer without checking that it exists.

## Effect

An error code 0 or past the table reads the neighbouring data (for the launch table, the tail
of an RTTI name: the pointer 0x4040) and the log formatting crashes the console; an answer for
a body or shard the console does not know is an access violation. The port's GlobalManager and
MachineManager only send the known codes and IDs.

## Fix

Check the code range and the lookups before use.
