# SMCSH-008: SR_Scheduler sets the text of control 10 instead of the day box of the duration

- Original: SR_Scheduler.dll 688981b4 (SMC plugin), `CScheduleControler::FillDurationCombos` 0x10002950 (SetItemText(10, "0") at 0x100029ED)
- Rewrite: `CScheduleControler::FillDurationCombos` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Scheduler/ScheduleControler.cpp`
- Severity: minor

## What the original does

After filling the hour, minute and second combo boxes of the duration the page sets the text of the dialog control 10 to "0"; the dialog has no control 10 (the day box of the duration is 1041).

## Effect

The day box stays empty (counted as 0 days by "Add"): only the empty box looks different from what was meant.

## Fix

Set the text of IDC_SC_DURATION_DAY (1041).
