# SMCSH-007: SR_Scheduler clears the schedule log row, which holds std::string members, with memset

- Original: SR_Scheduler.dll 688981b4 (SMC plugin), `CScheduleLog::OnScheduleLogAck` 0x10007450 (memset of 0x70 bytes at 0x10007529)
- Rewrite: `CScheduleLog::OnScheduleLogAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Scheduler/ScheduleLog.cpp`
- Severity: minor

## What the original does

For every row of the 0x8020 answer the page sets the whole 0x70-byte row to zero, including the server type, define name and occurrence type strings, and then reads them again.

## Effect

A text of 16 characters or more (the define names usually are) has its heap buffer forgotten at the next row: memory is lost on every query. The cleared capacity makes the next read allocate again; the strings stay usable.

## Fix

Assign the fields (or clear the strings) instead of memset.
