# SMCSH-009: SR_Scheduler does not enable "Query" again when the log answer reports a failure

- Original: SR_Scheduler.dll 688981b4 (SMC plugin), `CScheduleLog::OnScheduleLogAck` 0x10007450 (jump at 0x10007505)
- Rewrite: `CScheduleLog::OnScheduleLogAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_Scheduler/ScheduleLog.cpp`
- Severity: minor

## What the original does

"Query" disables itself until the answer 0x8020; the answer enables it again only after reading the rows of a successful result. A result other than 1 logs "^2Result is Failed !! " and returns before that.

## Effect

After one failed log query (an SR_ShardManager without the log table, for example) the schedule log page cannot query again until the console is restarted.

## Fix

Enable "Query" on the failure path too.
