#include "ItemWindow.h"

#include <commctrl.h>

using namespace ServerFramework;

// 0x10013210
CItemWindow::CItemWindow() : m_hShard(NULL), m_hTarget(NULL), m_hItems(NULL)
{
}

// 0x100132B0
CItemWindow::~CItemWindow()
{
}

// 0x10013340
bool CItemWindow::Create(HINSTANCE instance, CWindowBase* parent)
{
    if (!CWin32Dialog::Create(instance, 110, parent))
        return false;

    InsertMsgHandler(WM_SIZE, &CItemWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CItemWindow::OnNotify);
    InsertCommandHandler(UD_QUERY, &CItemWindow::OnQuery);
    m_hItems = UserDataSetupList(*this, 1047, 0x0F, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES,
                                    g_itemColumns, _countof(g_itemColumns));
    m_hShard = GetItem(UD_SHARD);
    UserDataFillShards(m_hShard);

    m_hTarget = GetItem(1004);
    UserDataAddComboEntry(m_hTarget, 2, "Equip");
    UserDataAddComboEntry(m_hTarget, 3, "Inventory");
    UserDataAddComboEntry(m_hTarget, 14, "Avatar Inventory");
    UserDataAddComboEntry(m_hTarget, 4, "COS Inventory");
    UserDataAddComboEntry(m_hTarget, 7, "Chest");
    return true;
}

// 0x10013530
void CItemWindow::Clear()
{
    if (m_hItems)
        SendMessageA(m_hItems, LVM_DELETEALLITEMS, 0, 0);
    m_serials.clear();
    m_bindOptions.clear();
}

// 0x100135B0
LRESULT CItemWindow::OnSize(WPARAM, LPARAM)
{
    return UserDataLayout(*this);
}

// 0x100135C0
LRESULT CItemWindow::OnQuery(WPARAM, LPARAM)
{
    BYTE target = (BYTE)UserDataSelection(m_hTarget);
    if (!target)
    {
        SMLog(SM_LOG_WARNING, "please type char name or select shard or select target");
        return 0;
    }
    if (UserDataQueryName(*this, 1044, target, "please type char name or select shard or select target",
                          "character name must be under %d bytes"))
    {
        SendMessageA(m_hItems, LVM_DELETEALLITEMS, 0, 0);
        UserDataEnableQuery(*this, 1044, false);
        EnableItem(1004, false);
    }
    return 0;
}

// 0x100137E0
void CItemWindow::EnableQuery()
{
    UserDataEnableQuery(*this, 1044, true);
    EnableItem(1004, true);
}

// 0x10013DB0
void CItemWindow::ReadItems(ServerFramework::CMassiveMsg& message, BYTE selector)
{
    EnableQuery();
    UserDataReadItems(m_hItems, message, selector, m_serials);
}

// 0x10013830
LRESULT CItemWindow::OnNotify(WPARAM, LPARAM notification)
{
    return UserDataItemNotification(*this, m_hItems, notification);
}
