#include "PluginUtil.h"

#include <commctrl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <strsafe.h>

// SR_UserPunishment 0x100175E0, ConcurrentUserLog 0x100109A0, SR_Scheduler 0x10013DA0,
// Security 0x10012130, CAS 0x10020520
LRESULT ListView_SetItemTextF(HWND hList, int nItem, int nSubItem, const char* pszFormat, ...)
{
    char szText[4096];
    va_list args;
    va_start(args, pszFormat);
    int nLen = _vsnprintf_s(szText, sizeof(szText), sizeof(szText) - 1, pszFormat, args);
    va_end(args);
    if (nLen < 0 || nLen >= (int)sizeof(szText) - 1)
        szText[sizeof(szText) - 1] = 0;

    LVITEMA item;
    memset(&item, 0, sizeof(item));
    item.mask = LVIF_TEXT;
    item.iItem = nItem;
    item.iSubItem = nSubItem;
    item.pszText = szText;
    item.cchTextMax = (int)strlen(szText);
    return SendMessageA(hList, LVM_SETITEMA, 0, (LPARAM)&item);
}

// SR_UserPunishment 0x10017D70, ConcurrentUserLog 0x10011120, SR_Scheduler 0x10014510,
// CAS 0x10020CA0
LPARAM ComboBox_GetCurSelData(HWND hCombo)
{
    LRESULT nItem = SendMessageA(hCombo, CB_GETCURSEL, 0, 0);
    if (nItem == CB_ERR)
        return 0;
    return SendMessageA(hCombo, CB_GETITEMDATA, nItem, 0);
}

// SR_UserPunishment 0x10009720, ConcurrentUserLog 0x10005EF0, SR_Scheduler 0x100078C0,
// CAS 0x1000F680 / 0x10004D40 (StringCchPrintfA into 260 characters, 0x10009810 / 0x10005FE0 /
// 0x100079B0)
std::string Timestamp_Format(const TIMESTAMP_STRUCT* pTime)
{
    char szText[MAX_PATH];
    StringCchPrintfA(szText, MAX_PATH, "%d-%02d-%02d %02d:%02d:%02d", pTime->year, pTime->month,
                     pTime->day, pTime->hour, pTime->minute, pTime->second);
    return std::string(szText);
}
