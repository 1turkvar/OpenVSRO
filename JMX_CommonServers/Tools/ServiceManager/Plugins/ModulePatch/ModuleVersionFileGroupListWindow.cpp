#include "ModuleVersionFileGroupListWindow.h"
#include "ServerFramework/GdiUtil.h"

#include <commctrl.h>

// 0x10014F40
CModuleVersionFileGroupListWindow::CModuleVersionFileGroupListWindow()
{
}

// Deleting destructor 0x10014FB0
CModuleVersionFileGroupListWindow::~CModuleVersionFileGroupListWindow()
{
}

// 0x10015090
bool CModuleVersionFileGroupListWindow::Create(HINSTANCE module, HWND parent)
{
    m_hWnd = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, NULL,
                            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
                            0, 0, 100, 100, parent, reinterpret_cast<HMENU>(102), module, NULL);
    if (!m_hWnd)
        return false;
    SendMessageA(m_hWnd, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_HEADERDRAGDROP | LVS_EX_FLATSB);
    ServerFramework::ListView_InsertColumnA_2(m_hWnd, 0, "Group Name", 150, LVCFMT_LEFT);
    Reset();
    return true;
}

// 0x100151D0 / 0x10015090, initial virtual groups
void CModuleVersionFileGroupListWindow::Reset()
{
    ListView_DeleteAllItems(m_hWnd);
    AddGroup(255, "All(*.*)");
    AddGroup(0, "Unknown");
}

// 0x10015210
void CModuleVersionFileGroupListWindow::AddGroup(DWORD id, const char* name)
{
    LVFINDINFOA find = {0};
    find.flags = LVFI_PARAM;
    find.lParam = id;
    if (SendMessageA(m_hWnd, LVM_FINDITEMA, -1, reinterpret_cast<LPARAM>(&find)) != -1)
        return;
    ServerFramework::ListView_AppendItemText(m_hWnd, name, id);
}

// Selection used by CModulePatchWindow notification 0x100029C0.
bool CModuleVersionFileGroupListWindow::SelectedGroup(DWORD& id)
{
    if (ListView_GetSelectedCount(m_hWnd) != 1)
        return false;
    const int row = ListView_GetNextItem(m_hWnd, -1, LVNI_SELECTED);
    if (row == -1)
        return false;
    id = static_cast<DWORD>(ServerFramework::ListView_GetItemParam(m_hWnd, row));
    return true;
}
