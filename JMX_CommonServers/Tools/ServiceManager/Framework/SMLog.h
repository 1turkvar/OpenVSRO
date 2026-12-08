#pragma once

#include <windows.h>

// Log of the service manager console. The console's frame window shows the lines in its log list
// (CLogWindow); the plugins get the same receiver as sPluginCreateInfo::pfnLog and keep their own
// copy of SMLog over it. A line may carry colour codes "^<digit>" (the log list draws them).

// Severity in the high byte of the flags (the log list's "notify", "warnning", "fatal",
// "unknown" column).
enum
{
    SM_LOG_NOTIFY   = 0x0000000,
    SM_LOG_WARNING  = 0x1000000,
    SM_LOG_FATAL    = 0x2000000,
};

// Receiver of a log line (the console's is CFrameWindow::PostLog, 0x401010).
typedef void (__cdecl* PFN_SM_LOG)(DWORD dwFlags, const char* pszText);

// dword_4ED004: set by the frame window's constructor.
extern PFN_SM_LOG g_pfnSMLog;

// sub_45EF10: formats the line (1 KB) and passes it to g_pfnSMLog, if set.
void SMLog(DWORD dwFlags, const char* pszFormat, ...);
