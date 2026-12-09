# SMCSH-002: SR_Scheduler passes one argument too many to the text of a "Somedays" schedule

- Original: SR_Scheduler.dll 688981b4 (SMC plugin), `Schedule_Describe` 0x10001710 (case 2, format 0x1007DF00)
- Rewrite: `SH_SCHEDULE_ROW::Describe` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Scheduler/ScheduleData.cpp`
- Severity: wrong

## What the original does

For type 2 the schedule list writes "... Every %d days, %02d:%02d:%02d ~ %02d:%02d:%02d ( %d min )" with the day term, the day (byDay), the start hour, minute and second, the end hour, minute and second and the minutes: the format has no place for the day.

## Effect

The "Schedule Type" column of a Somedays schedule shows the day as the start hour, the start time one field to the right, the end second as the minutes; the duration is dropped.

## Fix

Add the day to the format ("Every %d days, %dth day, ...") or drop the argument.
