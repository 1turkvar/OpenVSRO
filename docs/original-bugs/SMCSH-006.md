# SMCSH-006: SR_Scheduler copies the "Param" and "Desc" texts of a new schedule without a size limit

- Original: SR_Scheduler.dll 688981b4 (SMC plugin), `CScheduleControler::OnAdd` 0x100034E0 (the two inlined strcpy at 0x10003B4F and 0x10003BC2)
- Rewrite: `CScheduleControler::OnAdd` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Scheduler/ScheduleControler.cpp`
- Severity: crash

## What the original does

The texts of the "Param" (1037) and "Desc" (1034) boxes (up to 4095 characters through `GetItemText`) are copied with a plain strcpy into the 256-byte ScheduleName and the 2000-byte Param of the row, a local of the function. The edit boxes have no length limit.

## Effect

A "Param" longer than 255 characters runs into Param (cut by the second copy); a "Desc" longer than 1999 characters runs past the row on the stack: the /GS check ends the console when "Add" returns.

## Fix

Copy with strncpy_s / StringCchCopy into the field sizes (or limit the edit boxes).
