# SMCUD-051: SR_UserData does not free its reference records

- Original: SR_UserData.dll 3969a06d (SMC plugin), the reference data manager's destructor 0x10003C30 (delete 0x10003B80), called by `CMainWindow::Shutdown` 0x10001660
- Rewrite: `CRefDataMgr` and `CRefDataMap` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/RefDataMgr.h`
- Severity: minor

## What the original does

The maps of the manager own their records (`new` in the loaders), but only their constructors delete them (on maps that are still empty). The manager's destructor destroys the maps without deleting the records.

## Effect

Every item, character, skill and other reference record leaks when the plugin's `Destroy` deletes the manager. The console never calls `Destroy`, so in practice the memory is only given back when the process ends.

## Fix

Delete the records in the destructor of the maps (or of the manager).
