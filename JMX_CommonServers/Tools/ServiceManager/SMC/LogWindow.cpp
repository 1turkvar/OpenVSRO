#include "LogWindow.h"

#include <commctrl.h>
#include <stdio.h>
#include <string>
#include <strsafe.h>

#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32Dialog.h"
#include "Tools/ServiceManager/Framework/SMCSetting.h"
#include "Tools/ServiceManager/Framework/SMLog.h"

using namespace ServerFramework;

extern sSMCSetting g_SMCSetting;

// 0x4AA86C
static const char* const s_apszSeverityName[] = { "notify", "warnning", "fatal", "unknown" };

// 0x4042C0
CLogWindow::CLogWindow()
{
}

// 0x404340
CLogWindow::~CLogWindow()
{
}

// 0x404440: the original reads the slot after the table for higher severities (it is 0).
const char* CLogWindow::GetSeverityName(DWORD dwFlags)
{
    BYTE bySeverity = (BYTE)(dwFlags >> 24);
    if (bySeverity <= 3)
        return s_apszSeverityName[bySeverity];
    return NULL;
}

// 0x404390
bool CLogWindow::Create(HWND hParent, HINSTANCE hInstance)
{
    m_hWnd = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, NULL,
                             WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL, 0, 0, 100, 100,
                             hParent, (HMENU)SMC_LOG_LIST_ID, hInstance, NULL);
    if (!m_hWnd)
        return false;
    SendMessageA(m_hWnd, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FLATSB | LVS_EX_FULLROWSELECT | LVS_EX_HEADERDRAGDROP);
    ListView_InsertColumnA_2(m_hWnd, 0, "Type", 60, LVCFMT_LEFT);
    ListView_InsertColumnA_2(m_hWnd, 1, "Log", 360, LVCFMT_LEFT);
    ListView_InsertColumnA_2(m_hWnd, 2, "Time", 150, LVCFMT_LEFT);
    CWin32Dialog::SetLocaleFont(m_hWnd, 11);
    return true;
}

// 0x404460
void CLogWindow::AddLog(DWORD dwFlags, const char* pszText)
{
    LVITEMA item;
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.iSubItem = 0;
    item.state = 0;
    item.stateMask = 0;
    item.iImage = 0;
    item.iIndent = 0;
    item.pszText = (LPSTR)pszText;
    item.cchTextMax = 4;
    item.lParam = dwFlags;
    item.iItem = (int)SendMessageA(m_hWnd, LVM_GETITEMCOUNT, 0, 0);
    int nItem = (int)SendMessageA(m_hWnd, LVM_INSERTITEMA, 0, (LPARAM)&item);

    item.mask = LVIF_TEXT;
    item.iItem = nItem;
    item.iSubItem = 0;
    item.pszText = (LPSTR)GetSeverityName(dwFlags);
    item.cchTextMax = 4;
    SendMessageA(m_hWnd, LVM_SETITEMA, 0, (LPARAM)&item);

    item.pszText = (LPSTR)pszText;
    item.mask = LVIF_TEXT;
    item.iItem = nItem;
    item.iSubItem = 1;
    item.cchTextMax = 4;
    SendMessageA(m_hWnd, LVM_SETITEMA, 0, (LPARAM)&item);

    SYSTEMTIME st;
    char szTime[255];
    GetLocalTime(&st);
    sprintf_s(szTime, sizeof(szTime), "%04d/%02d/%02d - %02d:%02d:%02d %03d", st.wYear, st.wMonth,
              st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    item.mask = LVIF_TEXT;
    item.iItem = nItem;
    item.iSubItem = 2;
    item.pszText = szTime;
    item.cchTextMax = 4;
    SendMessageA(m_hWnd, LVM_SETITEMA, 0, (LPARAM)&item);
    SendMessageA(m_hWnd, LVM_ENSUREVISIBLE, nItem, TRUE);
}

// 0x404620
void CLogWindow::Save()
{
    SYSTEMTIME st;
    char szFileName[MAX_PATH];
    GetLocalTime(&st);
    StringCchPrintfA(szFileName, MAX_PATH, "%s\\SMCReportLog_[%04d-%02d-%02d %02d-%02d-%02d].txt",
                     g_SMCSetting.szCurrentDir, st.wYear, st.wMonth, st.wDay, st.wHour,
                     st.wMinute, st.wSecond);
    FILE* pFile;
    if (fopen_s(&pFile, szFileName, "w"))
        return;
    for (int nItem = (int)ListView_GetFirstItem(m_hWnd); nItem != -1;
         nItem = (int)SendMessageA(m_hWnd, LVM_GETNEXTITEM, nItem, LVNI_ALL))
    {
        std::string strType = ListView_GetItemTextString(m_hWnd, nItem, 0);
        std::string strLog = ListView_GetItemTextString(m_hWnd, nItem, 1);
        std::string strTime = ListView_GetItemTextString(m_hWnd, nItem, 2);
        fprintf(pFile, "%s\t%s\t%s\n", strType.c_str(), strLog.c_str(), strTime.c_str());
    }
    fclose(pFile);
    SMLog(SM_LOG_NOTIFY, "successfully log saved : %s", szFileName);
}

// 0x404A60
void CLogWindow::Clear()
{
    SendMessageA(m_hWnd, LVM_DELETEALLITEMS, 0, 0);
}
