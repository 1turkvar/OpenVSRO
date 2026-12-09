#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

class CServerEvent;

// The log rows of the server events (_LogServerEvent) and the schedules (_LogSchedule). Each
// call fills an admin query job (AQ_ServerEventLog / AQ_ScheduleInsertLog) and posts it to the
// DB task of the main process.

// _LogServerEvent LogType
enum
{
    SERVER_EVENT_LOG_DETECTING  = 1,
    SERVER_EVENT_LOG_COMPLETION = 2,
    SERVER_EVENT_LOG_REWARD     = 3,
};

// Schedule_InsertLogAsync (0x473880): a _LogSchedule row with the current time.
void Schedule_InsertLogAsync(std::string strModule, int nServerID, std::string strDefine,
                             DWORD dwScheduleID, std::string strState);
