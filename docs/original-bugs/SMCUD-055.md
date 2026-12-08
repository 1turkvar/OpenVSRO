# SMCUD-055: SR_UserData leaks records and parsers when a reference file cannot be read

- Original: SR_UserData.dll 3969a06d (SMC plugin), the loaders of `SR_GameRefData.h` (0x10029200..0x10029AE0, 0x100322A0, 0x100323E0, 0x10032540) and the index loaders 0x100310D0, 0x100313A0, 0x10031670
- Rewrite: `LoadRefData` and `LoadRefDataIndex` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/RefDataMgr.cpp`
- Severity: minor

## What the original does

`LoadRefData` creates a record per row and inserts it with `std::map::insert`; the record of a row that cannot be read (after the assertion of line 894) and the record of an ID that is already in the map are not deleted. `LoadRefDataIndex` creates its parser with `new` and only deletes it when every part file loaded; on every failure path it returns without deleting it.

## Effect

Memory leaks on broken or duplicated reference rows (a duplicated ID keeps the first row). The 1 MB field buffer of the index parser leaks on a failed index.

## Fix

Delete the record when the parse or the insertion fails, and the parser on every return.
