# SMCSH-004: SR_Scheduler adds the shard names to its two shard combo boxes as format strings

- Original: SR_Scheduler.dll 688981b4 (SMC plugin), `CScheduleControler::FillShardCombo` 0x10002810 and `CScheduleLog::FillShardCombo` 0x10006FB0 (calls of the combo box helper 0x10014410)
- Rewrite: `FillShardCombo` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Scheduler/ScheduleControler.cpp` and `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Scheduler/ScheduleLog.cpp`
- Severity: low

## What the original does

Both pages add every shard of the architecture with `ComboBox_AddStringFmtWithData(combo, wShardID, name)`: the shard name is the format, with no arguments (as SMCSN-001).

## Effect

A "%" in a shard name gives a wrong item text, or an access violation for "%s" while the plugin loads.

## Fix

Pass the name as the argument of "%s".
