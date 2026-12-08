#include "ModuleVersionFileListWindow.h"
#include "ServerFramework/GdiUtil.h"

#include <commctrl.h>
#include <stdio.h>

// 0x10016420
CModuleVersionFileListWindow::CModuleVersionFileListWindow()
{
}

// Deleting destructor 0x10016480
CModuleVersionFileListWindow::~CModuleVersionFileListWindow()
{
}

// 0x100164F0
bool CModuleVersionFileListWindow::Create(HINSTANCE module, HWND parent)
{
    m_hWnd = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, NULL,
                            WS_CHILD | WS_VISIBLE | LVS_REPORT,
                            0, 0, 100, 100, parent, reinterpret_cast<HMENU>(101), module, NULL);
    if (!m_hWnd)
        return false;
    SendMessageA(m_hWnd, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_HEADERDRAGDROP | LVS_EX_FLATSB);
    const char* titles[] = { "Name", "Path", "Size", "Time", "Pack" };
    const int widths[] = { 150, 250, 100, 150, 60 };
    for (int index = 0; index < _countof(widths); ++index)
        ServerFramework::ListView_InsertColumnA_2(m_hWnd, index, titles[index], widths[index], LVCFMT_LEFT);
    return true;
}

// 0x10016990
void CModuleVersionFileListWindow::Clear()
{
    ListView_DeleteAllItems(m_hWnd);
}

// 0x10016730
void CModuleVersionFileListWindow::AddFile(const MODULE_VERSION_FILE& file, const char* packedName)
{
    char size[32];
    sprintf_s(size, "%ld", file.dwSize);
    WORD time[6];
    memcpy(time, file.ab533, sizeof(time));
    char timeText[32];
    sprintf_s(timeText, "%04d/%02d/%02d - %02d:%02d:%02d",
              static_cast<short>(time[0]), time[1], time[2], time[3], time[4], time[5]);
    const int row = static_cast<int>(ServerFramework::ListView_AppendItemText(m_hWnd, file.szName, 0));
    if (row < 0)
        return;
    ListView_SetItemText(m_hWnd, row, 1, const_cast<char*>(file.szPath));
    ListView_SetItemText(m_hWnd, row, 2, size);
    ListView_SetItemText(m_hWnd, row, 3, timeText);
    ListView_SetItemText(m_hWnd, row, 4, const_cast<char*>(packedName));
}
