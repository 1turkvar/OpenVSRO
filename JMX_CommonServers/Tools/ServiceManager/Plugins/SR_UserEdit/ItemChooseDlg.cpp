#include "ItemChooseDlg.h"

#include <stdio.h>
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "GameRefData.h"
#include "ItemUtil.h"
#include "resource.h"

// 0x10011260
CItemChooseDlg::CItemChooseDlg() : m_cash(0), m_type(0), m_subtype(0), m_itemID(0)
{
    m_dwParam = 111;
}

// 0x10011360 (0x10011300, destructor con borrado)
CItemChooseDlg::~CItemChooseDlg()
{
}

// 0x100112F0
DWORD CItemChooseDlg::GetItemID() const
{
    return m_itemID;
}

// 0x10022A60 (incluye las listas de 0x10022C80 y 0x10022CC0).
LRESULT CItemChooseDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    m_payment = GetItem(IDC_1077);
    m_types = GetItem(IDC_1081);
    m_subtypes = GetItem(IDC_1079);
    m_items = GetItem(IDC_1078);
    InsertCommandHandlerWithCode(this, IDC_1077, CBN_SELCHANGE, &CItemChooseDlg::OnCash);
    InsertCommandHandlerWithCode(this, IDC_1081, CBN_SELCHANGE, &CItemChooseDlg::OnType);
    InsertCommandHandlerWithCode(this, IDC_1079, CBN_SELCHANGE, &CItemChooseDlg::OnSubtype);
    InsertCommandHandlerWithCode(this, IDC_1078, CBN_SELCHANGE, &CItemChooseDlg::OnItem);
    SendMessageA(m_payment, CB_RESETCONTENT, 0, 0);
    AddUserEditComboItem(m_payment, "Free Item", 0);
    AddUserEditComboItem(m_payment, "Cash Item", 1);
    SendMessageA(m_types, CB_RESETCONTENT, 0, 0);
    AddUserEditComboItem(m_types, "Equip Item", 1);
    AddUserEditComboItem(m_types, "Container Item", 2);
    AddUserEditComboItem(m_types, "Expendable Item", 3);
    SendMessageA(m_items, CB_SETDROPPEDWIDTH, 450, 0);
    return 0;
}

// 0x10022B50
LRESULT CItemChooseDlg::OnOK(WPARAM wParam, LPARAM lParam)
{
    if (m_itemID)
        return CWin32Dialog::OnOK(wParam, lParam);
    SMLog(SM_LOG_WARNING, "Invalid Item id 0!");
    return 0;
}

// 0x10022B80
LRESULT CItemChooseDlg::OnCash(WPARAM, LPARAM)
{
    m_cash = static_cast<WORD>(ComboBox_GetCurSelData(m_payment));
    return 0;
}

// 0x10022BA0
LRESULT CItemChooseDlg::OnType(WPARAM, LPARAM)
{
    m_type = static_cast<WORD>(ComboBox_GetCurSelData(m_types));
    FillSubtypes();
    return 0;
}

// 0x10022BD0
LRESULT CItemChooseDlg::OnSubtype(WPARAM, LPARAM)
{
    m_subtype = static_cast<WORD>(ComboBox_GetCurSelData(m_subtypes));
    FillItems();
    return 0;
}

// 0x10022C00
LRESULT CItemChooseDlg::OnItem(WPARAM, LPARAM)
{
    m_itemID = static_cast<WORD>(ComboBox_GetCurSelData(m_items));
    char text[256];
    sprintf_s(text, sizeof(text), "Selected ITEM, Index: %d, ID: %d\n",
              static_cast<int>(SendMessageA(m_items, CB_GETCURSEL, 0, 0)), m_itemID);
    OutputDebugStringA(text);
    return 0;
}

// 0x10022D20
void CItemChooseDlg::FillSubtypes()
{
    static const struct Subtype
    {
        WORD type;
        WORD id;
        const char* text;
    } subtypes[] =
    {
        {1, 9, "Robe (European)"}, {1, 1, "Robe (Chinese)"}, {1, 2, "Armor (Chinese)"},
        {1, 10, "Armor (European)"}, {1, 3, "Heavy Armor (Chinese)"},
        {1, 11, "Heavy Armor (European)"}, {1, 12, "Accessory (European)"},
        {1, 5, "Accessory (Chinese)"}, {1, 4, "Shield"}, {1, 6, "Weapon"}, {1, 7, "Extra"},
        {3, 1, "Recovery Potion"}, {3, 2, "Cure Potion"}, {3, 3, "Scroll"}, {3, 4, "Bullet"},
        {3, 5, "Gold"}, {3, 6, "Firework"}, {3, 7, "CampFire"}, {3, 8, "Specialty"},
        {3, 9, "Quest&Event"}, {3, 10, "Alchemy-Reinforce"}, {3, 11, "Alchemy-Enchant"},
        {3, 13, "Special"}, {3, 14, "Gamble"}, {3, 15, "Event Scripter"}
    };
    SendMessageA(m_subtypes, CB_RESETCONTENT, 0, 0);
    for (size_t index = 0; index < _countof(subtypes); ++index)
    {
        const Subtype& subtype = subtypes[index];
        if (m_type == subtype.type)
            AddUserEditComboItem(m_subtypes, subtype.text, subtype.id);
    }
}

// 0x10022FA0 (etiquetas de 0x10022910 y 0x100229B0).
void CItemChooseDlg::FillItems()
{
    SendMessageA(m_items, CB_RESETCONTENT, 0, 0);
    CGameRefData* data = CGameRefData::GetInstance();
    if (!data)
        return;
    std::vector<RefObjItem*> items;
    data->GetItemList(items, m_cash == 1, m_type, m_subtype);
    static const char* const genders[] = { "F", "M", "A" };
    static const char* const countries[] = { "C", "I", "E", "A" };
    for (size_t index = 0; index < items.size(); ++index)
    {
        const RefObjItem& item = *items[index];
        const char* gender = static_cast<unsigned>(item.ReqGender) < _countof(genders)
                             ? genders[item.ReqGender] : "";
        const char* country = item.Country < _countof(countries) ? countries[item.Country] : "";
        char text[1024];
        sprintf_s(text, sizeof(text), "%s%s %s [%d][%s]", country, gender,
                  GetUserEditItemName(item.ID).c_str(), item.ID, item.CodeName128.c_str());
        AddUserEditComboItem(m_items, text, item.ID);
    }
}
