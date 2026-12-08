#include "GuildItemWindow.h"

#include <commctrl.h>

#include "BSNet/Msg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "ChestGoldDlg.h"
#include "DialogControls.h"
#include "ItemChooseDlg.h"
#include "ItemEditDlg.h"
#include "SR_UserEdit.h"
#include "resource.h"

using namespace ServerFramework;

// 0x1001C880
CGuildItemWindow::~CGuildItemWindow()
{
}

// 0x1001C930 (inicializacion de la plantilla y de sus controles).
bool CGuildItemWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_GUILD_ITEM_WINDOW, parent))
        return false;
    HWND list = GetItem(IDC_1053);
    m_items.Attach(list);
    m_shard = 0;
    m_operation = 0;
    AddAnchor(list, 0x0F);
    InsertMsgHandler(WM_SIZE, &CGuildItemWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CGuildItemWindow::OnNotify);
    InsertCommandHandler(IDC_1002, &CGuildItemWindow::OnQuery);
    InsertCommandHandler(IDC_1003, &CGuildItemWindow::OnClear);
    SendMessageA(list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, 33);
    const UserEditColumn columns[] = {
        { "Owner", 100, 2 }, { "SlotType", 60, 2 }, { "Slot", 95, 2 },
        { "ItemID", 45, 2 }, { "ItemName", 100, 2 }, { "ItemCode", 100, 2 },
        { "Cnt / Dur", 60, 2 }, { "Serial", 110, 2 }, { "Description", 500, 0 }
    };
    AddUserEditColumns(list, columns, _countof(columns));
    HWND query = GetItem(IDC_1004);
    AddUserEditComboItem(query, "By GuildName", 0);
    AddUserEditComboItem(query, "By ItemSerial", 1);
    SendMessageA(query, CB_SETCURSEL, 0, 0);
    FillUserEditShards(GetItem(IDC_1000), 0);
    return true;
}

// 0x1001CB90
void CGuildItemWindow::Destroy()
{
    m_shard = 0;
    m_items.Clear();
}

// 0x1001CB80
void CGuildItemWindow::ResetControls()
{
    EnableQuery(true);
}

// 0x1001D9C0
void CGuildItemWindow::EnableQuery(bool enabled)
{
    EnableItem(IDC_1002, enabled);
    EnableItem(IDC_1023, enabled);
    EnableItem(IDC_1000, enabled);
    EnableItem(IDC_1004, enabled);
    EnableItem(IDC_1053, !enabled);
}

// 0x1001CFD0
void CGuildItemWindow::OnQueryReply(CMassiveMsg& message)
{
    m_items.Load(message, USER_EDIT_GUILD_CHEST);
    EnableQuery(false);
}

// 0x1001D0E0
void CGuildItemWindow::OnUpdateReply(CMassiveMsg& message)
{
    if (!ReadUserEditItemUpdate(message, m_operation))
        return;
    if (m_operation == USER_EDIT_ITEM_DELETE)
        m_items.Remove(m_pendingItem.slot);
    else if (m_operation == USER_EDIT_ITEM_GOLD || m_operation == USER_EDIT_ITEM_UPDATE)
        m_items.Replace(m_pendingItem, USER_EDIT_GUILD_CHEST);
    else if (m_operation == USER_EDIT_ITEM_ADD && !m_items.AddReply(message, m_pendingItem, USER_EDIT_GUILD_CHEST))
        return;
    m_operation = 0;
}

// 0x1001DA20
LRESULT CGuildItemWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x1001DA30
LRESULT CGuildItemWindow::OnQuery(WPARAM, LPARAM)
{
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(GetItem(IDC_1000)));
    if (!m_shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return 0;
    }
    const bool bySerial = ComboBox_GetCurSelData(GetItem(IDC_1004)) != 0;
    const std::string query = GetItemText(IDC_1023);
    __int64 serial = 0;
    if (bySerial)
    {
        if (!ReadUserEditNumber(query, serial))
        {
            SMLog(SM_LOG_WARNING, "ItemSerial must be numeric");
            return 0;
        }
    }
    else if (query.empty())
    {
        SMLog(SM_LOG_WARNING, "please type guild name");
        return 0;
    }
    else if (query.size() > 32)
    {
        SMLog(SM_LOG_WARNING, "guild name is under %d bytes", 32);
        return 0;
    }

    CMsg* message = AllocUserEditItemRequest(m_shard, 0, GetUserEditItemEditor(USER_EDIT_GUILD_CHEST),
                                           bySerial ? 3 : 1);
    if (!message)
        return 0;
    if (bySerial)
        *message << serial;
    else
        *message << query;
    g_pSMNet->SendMsg(message);
    EnableQuery(false);
    return 0;
}

// 0x1001DC80
LRESULT CGuildItemWindow::OnClear(WPARAM, LPARAM)
{
    m_items.Clear();
    EnableQuery(true);
    return 0;
}

// 0x1001DCF0
LRESULT CGuildItemWindow::OnNotify(WPARAM control, LPARAM data)
{
    if (control != IDC_1053)
        return 0;
    const NMHDR* notification = reinterpret_cast<const NMHDR*>(data);
    if (notification->code == NM_RCLICK)
        OnContextMenu();
    else if (notification->code == NM_CUSTOMDRAW)
        return m_items.Draw(m_hWnd, data);
    return 0;
}

// 0x1001DF20
void CGuildItemWindow::OnContextMenu()
{
    const UserEditItemRecord* item = m_items.Selected();
    UserEditItemRecord selected = {0};
    if (item)
        selected = *item;
    CWin32Control_PopupMenu menu;
    const bool gold = item && selected.slot == 255;
    menu.AppendItemF(gold ? MF_GRAYED : MF_STRING, USER_EDIT_ITEM_ADD, "Add New Item");
    if (item)
    {
        menu.AppendItemF(gold ? MF_GRAYED : MF_STRING, USER_EDIT_ITEM_DELETE, "Remove Selected Item");
        menu.AppendItemF(MF_STRING, gold ? USER_EDIT_ITEM_GOLD : USER_EDIT_ITEM_UPDATE,
                         "Modify Selected Item");
    }
    const BYTE operation = static_cast<BYTE>(menu.TrackAtCursor(m_hWnd));
    if (operation == USER_EDIT_ITEM_ADD)
        AddItem();
    else if (operation && item)
        UpdateItem(selected, operation);
}

// 0x1001E610
void CGuildItemWindow::AddItem()
{
    if (ComboBox_GetCurSelData(GetItem(IDC_1004)) != 0)
    {
        SMLog(SM_LOG_WARNING, "Adding an Item is only available when [query by GuildName]");
        return;
    }
    const UserEditItemRecord* first = m_items.First();
    if (!first)
    {
        SMLog(SM_LOG_WARNING, "Cannot add item, database mismatch! Ask system manager");
        return;
    }
    UserEditItemRecord item = {0};
    memcpy(item.owner, first->owner, sizeof(item.owner));
    CItemChooseDlg choose;
    choose.m_hInstance = m_hInstance;
    choose.m_hParent = m_hParent;
    if (choose.DoModal() != IDOK)
        return;
    item.refItemID = choose.GetItemID();
    UpdateItem(item, USER_EDIT_ITEM_ADD);
}

// 0x1001E090 y 0x1001E250.
void CGuildItemWindow::UpdateItem(const UserEditItemRecord& item, BYTE operation)
{
    const bool gold = operation == USER_EDIT_ITEM_GOLD;
    UserEditItemRecord updated = item;
    if (gold)
    {
        CChestGoldDlg dialog(static_cast<__int64>(item.id));
        dialog.m_hInstance = m_hInstance;
        dialog.m_hParent = m_hParent;
        if (dialog.DoModal() != IDOK)
            return;
        updated.id = static_cast<unsigned __int64>(dialog.GetGold());
    }
    else if (operation == USER_EDIT_ITEM_UPDATE || operation == USER_EDIT_ITEM_ADD)
    {
        CItemEditDlg dialog;
        dialog.m_item = item;
        dialog.m_hInstance = m_hInstance;
        dialog.m_hParent = m_hParent;
        if (dialog.DoModal() != IDOK)
            return;
        updated = dialog.m_item;
    }
    else if (item.slot == 0xFF)
    {
        // 0x1001E090: the gold row is never deleted (its menu item is grayed as well).
        SMLog(SM_LOG_WARNING, "Gold in guild chest cannot be removed!");
        return;
    }
    else if (MessageBoxA(NULL, "CAUTION: Are you want to delete this item permanantly?",
                          "Item delete", MB_YESNO | MB_ICONWARNING) != IDYES)
        return;

    const BYTE editor = GetUserEditItemEditor(USER_EDIT_GUILD_CHEST);
    CMsg* message = AllocUserEditItemRequest(m_shard, 1, editor, operation);
    if (!message)
        return;
    *message << std::string(item.owner, strnlen(item.owner, sizeof(item.owner)));
    if (gold)
        *message << updated.id;
    else if (operation == USER_EDIT_ITEM_UPDATE || operation == USER_EDIT_ITEM_ADD)
        *message << updated;
    else
    {
        *message << item.slot;
    }
    m_pendingItem = updated;
    m_operation = operation;
    g_pSMNet->SendMsg(message);
}
