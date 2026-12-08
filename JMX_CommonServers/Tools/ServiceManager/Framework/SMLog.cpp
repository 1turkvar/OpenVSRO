#include "SMLog.h"

#include <stdarg.h>
#include <stdio.h>

PFN_SM_LOG g_pfnSMLog = NULL;

// 0x45EF10
void SMLog(DWORD dwFlags, const char* pszFormat, ...)
{
    char szText[1024];
    va_list args;
    va_start(args, pszFormat);
    vsprintf_s(szText, sizeof(szText), pszFormat, args);
    va_end(args);
    if (g_pfnSMLog)
        g_pfnSMLog(dwFlags, szText);
}
