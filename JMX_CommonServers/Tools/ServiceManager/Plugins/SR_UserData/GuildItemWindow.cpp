#include "GuildItemWindow.h"

#include <commctrl.h>

using namespace ServerFramework;

// 0x1000FC10
CGuildItemWindow::CGuildItemWindow() : m_hShard(NULL), m_hItems(NULL)
{
}

// 0x1000FCA0
CGuildItemWindow::~CGuildItemWindow()
{
}

// 0x1000FD20
bool CGuildItemWindow::Create(HINSTANCE instance, CWindowBase* parent)
{
    if (!CWin32Dialog::Create(instance, 104, parent))
        return false;

    InsertMsgHandler(WM_SIZE, &CGuildItemWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CGuildItemWindow::OnNotify);
    InsertCommandHandler(UD_QUERY, &CGuildItemWindow::OnQuery);
    m_hItems = UserDataSetupList(*this, 1047, 0x0F, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES,
                                    g_itemColumns, _countof(g_itemColumns));
    m_hShard = GetItem(UD_SHARD);
    UserDataFillShards(m_hShard);
    return true;
}

// 0x1000FEA0
void CGuildItemWindow::Clear()
{
    if (m_hItems)
        SendMessageA(m_hItems, LVM_DELETEALLITEMS, 0, 0);
    m_serials.clear();
}

// 0x1000FEF0
LRESULT CGuildItemWindow::OnSize(WPARAM, LPARAM)
{
    return UserDataLayout(*this);
}

// 0x1000FF00
LRESULT CGuildItemWindow::OnQuery(WPARAM, LPARAM)
{
    if (UserDataQueryName(*this, 1094, 11, "please type guild name or select shard",
                          "guild name must be under %d bytes"))
    {
        SendMessageA(m_hItems, LVM_DELETEALLITEMS, 0, 0);
        UserDataEnableQuery(*this, 1094, false);
    }
    return 0;
}

// 0x10010100
void CGuildItemWindow::EnableQuery()
{
    UserDataEnableQuery(*this, 1094, true);
}

// 0x100106E0
void CGuildItemWindow::ReadItems(ServerFramework::CMassiveMsg& message)
{
    EnableQuery();
    UserDataReadItems(m_hItems, message, 11, m_serials);
}

// 0x10010150
LRESULT CGuildItemWindow::OnNotify(WPARAM, LPARAM notification)
{
    return UserDataItemNotification(*this, m_hItems, notification);
}
