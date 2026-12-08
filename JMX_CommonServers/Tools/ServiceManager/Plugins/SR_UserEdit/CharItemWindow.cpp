#include "CharItemWindow.h"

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

// 0x10011620
CCharItemWindow::~CCharItemWindow()
{
}

// 0x100116D0 (inicializacion de la plantilla y de sus controles).
bool CCharItemWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_CHAR_ITEM_WINDOW, parent))
        return false;
    HWND list = GetItem(IDC_1053);
    m_items.Attach(list);
    m_shard = 0;
    m_operation = 0;
    AddAnchor(list, 0x0F);
    InsertMsgHandler(WM_SIZE, &CCharItemWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CCharItemWindow::OnNotify);
    InsertCommandHandler(IDC_1002, &CCharItemWindow::OnQuery);
    InsertCommandHandler(IDC_1003, &CCharItemWindow::OnClear);
    SendMessageA(list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, 33);
    const UserEditColumn columns[] = {
        { "Owner", 100, 2 }, { "SlotType", 60, 2 }, { "Slot", 95, 2 },
        { "ItemID", 45, 2 }, { "ItemName", 100, 2 }, { "Cnt / Dur", 60, 2 },
        { "Serial", 110, 2 }, { "Description", 500, 0 }
    };
    AddUserEditColumns(list, columns, _countof(columns));
    HWND query = GetItem(IDC_1004);
    AddUserEditComboItem(query, "By CharName", 0);
    AddUserEditComboItem(query, "By ItemSerial", 1);
    SendMessageA(query, CB_SETCURSEL, 0, 0);
    HWND slots = GetItem(IDC_1005);
    AddUserEditComboItem(slots, "Equip&Inventory", 0);
    AddUserEditComboItem(slots, "Avatar Inventory", 1);
    AddUserEditComboItem(slots, "Chest", 2);
    SendMessageA(slots, CB_SETCURSEL, 0, 0);
    FillUserEditShards(GetItem(IDC_1000), 0);
    return true;
}

// 0x10011990
void CCharItemWindow::Destroy()
{
    m_shard = 0;
    m_items.Clear();
}

// 0x10011980
void CCharItemWindow::ResetControls()
{
    EnableQuery(true);
}

// 0x100127A0
void CCharItemWindow::EnableQuery(bool enabled)
{
    EnableItem(IDC_1002, enabled);
    EnableItem(IDC_1023, enabled);
    EnableItem(IDC_1000, enabled);
    EnableItem(IDC_1005, enabled);
    EnableItem(IDC_1004, enabled);
    EnableItem(IDC_1053, !enabled);
}

// 0x10011D60
void CCharItemWindow::OnQueryReply(CMassiveMsg& message)
{
    m_items.Load(message, GetStorage());
    EnableQuery(false);
}

// 0x10011E90
void CCharItemWindow::OnUpdateReply(CMassiveMsg& message)
{
    if (!ReadUserEditItemUpdate(message, m_operation))
        return;
    if (m_operation == USER_EDIT_ITEM_DELETE)
        m_items.Remove(m_pendingItem.slot);
    else if (m_operation == USER_EDIT_ITEM_GOLD || m_operation == USER_EDIT_ITEM_UPDATE)
        m_items.Replace(m_pendingItem, GetStorage());
    else if (m_operation == USER_EDIT_ITEM_ADD && !m_items.AddReply(message, m_pendingItem, GetStorage()))
        return;
    m_operation = 0;
}

// 0x10012800
LRESULT CCharItemWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10012850
LRESULT CCharItemWindow::OnQuery(WPARAM, LPARAM)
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
        SMLog(SM_LOG_WARNING, "please type character name");
        return 0;
    }
    else if (query.size() > 32)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", 32);
        return 0;
    }

    CMsg* message = AllocUserEditItemRequest(m_shard, 0, GetUserEditItemEditor(GetStorage()),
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

// 0x10012AC0
LRESULT CCharItemWindow::OnClear(WPARAM, LPARAM)
{
    m_items.Clear();
    EnableQuery(true);
    return 0;
}

// 0x10012B30
LRESULT CCharItemWindow::OnNotify(WPARAM control, LPARAM data)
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

// 0x10012D60
void CCharItemWindow::OnContextMenu()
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

// 0x10013490
void CCharItemWindow::AddItem()
{
    if (ComboBox_GetCurSelData(GetItem(IDC_1004)) != 0)
    {
        SMLog(SM_LOG_WARNING, "Adding an Item is only available when [query by CharName]");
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

// 0x10012ED0 y 0x100130C0.
void CCharItemWindow::UpdateItem(const UserEditItemRecord& item, BYTE operation)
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
        // 0x10012ED0: the gold row is never deleted (its menu item is grayed as well).
        SMLog(SM_LOG_WARNING, "Gold in chest cannot be removed!");
        return;
    }
    else if (MessageBoxA(NULL, "CAUTION: Are you want to delete this item permanantly?",
                          "Item delete", MB_YESNO | MB_ICONWARNING) != IDYES)
        return;

    const BYTE editor = GetUserEditItemEditor(gold ? USER_EDIT_CHEST : GetStorage());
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
        *message << item.refItemID << item.serial;
    }
    m_pendingItem = updated;
    m_operation = operation;
    g_pSMNet->SendMsg(message);
}

UserEditItemStorage CCharItemWindow::GetStorage()
{
    return static_cast<UserEditItemStorage>(ComboBox_GetCurSelData(GetItem(IDC_1005)));
}
