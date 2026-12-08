#include "ItemVarianceDlg.h"

#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "ItemUtil.h"
#include "RefRecords.h"
#include "resource.h"

// 0x10023960
const char* GetUserEditVarianceName(const RefObjItem& item, BYTE slot)
{
    static const char* const armor[] =
    {
        "IVS_ARMOR_DURABILITY", "IVS_ARMOR_PHY_SPECIALIZE", "IVS_ARMOR_MAG_SPECIALIZE",
        "IVS_ARMOR_PHY_DEFENSE", "IVS_ARMOR_MAG_DEFENSE", "IVS_ARMOR_EVASION_RATIO"
    };
    static const char* const weapon[] =
    {
        "IVS_WEAPON_DURABILITY", "IVS_WEAPON_PHY_SPECIALIZE", "IVS_WEAPON_MAG_SPECIALIZE",
        "IVS_WEAPON_HIT_RATIO", "IVS_WEAPON_PHY_DMG", "IVS_WEAPON_MAG_DMG",
        "IVS_WEAPON_CRITICAL_HITRATIO"
    };
    static const char* const shield[] =
    {
        "IVS_SHIELD_DURABILITY", "IVS_SHIELD_PHY_SPECIALIZE", "IVS_SHIELD_MAG_SPECIALIZE",
        "IVS_SHIELD_BLOCK_RATIO", "IVS_SHIELD_PHY_DEFENSE", "IVS_SHIELD_MAG_DEFENSE"
    };
    static const char* const accessory[] =
    {
        "IVS_ACCESSORY_PHY_ABSORB_RATIO", "IVS_ACCESSORY_MAG_ABSORB_RATIO"
    };
    const RefTypeID& type = item.TypeID;
    if (type.Bionic || type.TypeID1 != 3 || type.TypeID2 != 1)
        return "";
    switch (type.TypeID3)
    {
    case 1: case 2: case 3: case 9: case 10: case 11:
        return slot < _countof(armor) ? armor[slot] : "";
    case 4:
        if (type.TypeID4 == 1 || type.TypeID4 == 2)
            return slot < _countof(shield) ? shield[slot] : "";
        break;
    case 5: case 12:
        return slot < _countof(accessory) ? accessory[slot] : "";
    case 6:
        return slot < _countof(weapon) ? weapon[slot] : "";
    }
    return "";
}

// 0x100235E0
CItemVarianceDlg::CItemVarianceDlg(const RefObjItem& item, BYTE slot, BYTE value)
    : m_item(item), m_slot(slot), m_value(value)
{
    m_dwParam = 109;
}

// 0x10023700 (0x100236A0, destructor con borrado)
CItemVarianceDlg::~CItemVarianceDlg()
{
}

// 0x1002BE50
LRESULT CItemVarianceDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    SetItemText(IDC_1076, GetUserEditItemName(m_item.ID).c_str());
    const HWND slots = GetItem(IDC_1073);
    for (BYTE slot = 0; slot < 12; ++slot)
    {
        const char* name = GetUserEditVarianceName(m_item, slot);
        if (*name)
            AddUserEditComboItem(slots, name, slot);
    }
    if (SendMessageA(slots, CB_GETCOUNT, 0, 0) <= 0)
    {
        SMLog(SM_LOG_WARNING, "Invalid Equip Item");
        return 0;
    }
    SendMessageA(slots, CB_SETCURSEL, m_slot == 255 ? 0 : m_slot, 0);
    SetItemInt(IDC_1074, m_value, true);
    if (m_slot != 255)
        EnableItem(IDC_1073, false);
    return 0;
}

// 0x1002C950
LRESULT CItemVarianceDlg::OnOK(WPARAM wParam, LPARAM lParam)
{
    BYTE value;
    if (!ReadUserEditNumber(GetItemText(IDC_1074), value))
        return 0;
    if (!value || value > 31)
    {
        SMLog(SM_LOG_WARNING, "Invalid Value Range. 1 ~ 31");
        return 0;
    }
    const HWND slots = GetItem(IDC_1073);
    if (SendMessageA(slots, CB_GETCURSEL, 0, 0) == CB_ERR)
        return 0;
    m_slot = static_cast<BYTE>(ComboBox_GetCurSelData(slots));
    m_value = value;
    return CWin32Dialog::OnOK(wParam, lParam);
}
