# SMCSH-003: SR_Scheduler returns the weekday value itself as the name of an unknown weekday

- Original: SR_Scheduler.dll 688981b4 (SMC plugin), `Schedule_GetDayOfWeekName` 0x10001CA0 (called by `Schedule_Describe` 0x10001710)
- Rewrite: `Schedule_GetDayOfWeekName` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Scheduler/ScheduleData.cpp`
- Severity: crash

## What the original does

The weekday name is a switch on the value minus one; for 1..7 it returns "Sunday" .. "Saturday", for any other value the switch value (n - 1) itself, which the schedule text prints with "%s".

## Effect

A _Schedule row of type 3, 4, 5 or 7 with DayOfWeek 0 or above 7 (the plugin refuses to send 0, but a row made in the database or by another tool) makes the console read address 0xFFFFFFFF or a low address when the define's schedules are listed: the console goes down.

## Fix

Return an empty text (or "?") for a value outside 1..7.
