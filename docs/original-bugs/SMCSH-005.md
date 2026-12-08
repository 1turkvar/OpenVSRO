# SMCSH-005: SR_Scheduler writes the texts of the database rows into its lists as format strings

- Original: SR_Scheduler.dll 688981b4 (SMC plugin), `CScheduleControler` 0x10003D80 (0x8019) and 0x10003F50 (0x801A), `CScheduleLog` 0x10007450 (0x8020), calls of `ListView_SetItemTextF` 0x10013DA0
- Rewrite: `OnScheduleInitAck`, `OnScheduleDefineAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Scheduler/ScheduleControler.cpp`, `OnScheduleLogAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Scheduler/ScheduleLog.cpp`
- Severity: crash

## What the original does

Every cell goes through `ListView_SetItemTextF(list, item, column, text)` with the text as the format and no argument: the define name and description (_RefScheduleDefine), the schedule text, the "Param" and "Desc" texts of a schedule (_Schedule.ScheduleName / Param), and the server type, define name and occurrence type of the log (_LogSchedule).

## Effect

A "%" in any of these database texts (the "Param" and "Desc" boxes accept anything) gives a wrong cell or an access violation for "%s" when the list is filled: the console goes down every time the define is opened.

## Fix

Write the texts as the argument of "%s".
