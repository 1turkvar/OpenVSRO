#include "ItemMagOptDlg.h"

#include <stdio.h>
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "GameRefData.h"
#include "ItemUtil.h"
#include "resource.h"

// 0x10029360
bool IsUserEditMagicOption(const RefMagicOption& option, const char* name)
{
    return option.MOptName128 == name;
}

namespace
{
    struct OptionRange
    {
        LONG minimum;
        LONG maximum;
    };

    // 0x10029660
    bool SpecialLevel(const RefMagicOption& option)
    {
        return IsUserEditMagicOption(option, "MATTR_REINFORCE_ITEM")
            || IsUserEditMagicOption(option, "MATTR_DEC_MAXDUR")
            || IsUserEditMagicOption(option, "MATTR_NOT_REPARABLE");
    }

    // 0x10029700
    OptionRange GetRange(const RefMagicOption* option)
    {
        OptionRange range = {0, 0};
        if (!option)
            return range;
        if (IsUserEditMagicOption(*option, "MATTR_DEC_MAXDUR"))
        {
            range.minimum = option->Param[2];
            range.maximum = option->Param[3];
            return range;
        }
        if (SpecialLevel(*option))
            return range;
        static const char* const boundedNames[] =
        {
            "MATTR_STR", "MATTR_INT", "MATTR_ATHANASIA", "MATTR_SOLID", "MATTR_LUCK",
            "MATTR_RESIST_FROSTBITE", "MATTR_RESIST_ESHOCK", "MATTR_RESIST_BURN",
            "MATTR_RESIST_POISON", "MATTR_RESIST_ZOMBIE", "MATTR_DUR", "MATTR_HR",
            "MATTR_EVADE_BLOCK", "MATTR_EVADE_CRITICAL", "MATTR_ER", "MATTR_HP",
            "MATTR_MP", "MATTR_ASTRAL", "MATTR_REPAIR", "MATTR_AVATAR_STR", "MATTR_AVATAR_INT",
            "MATTR_AVATAR_HR", "MATTR_AVATAR_ER", "MATTR_AVATAR_HP", "MATTR_AVATAR_MP",
            "MATTR_STR_AVATAR", "MATTR_INT_AVATAR"
        };
        for (size_t index = 0; index < _countof(boundedNames); ++index)
        {
            if (!IsUserEditMagicOption(*option, boundedNames[index]))
                continue;
            range.minimum = 100000;
            for (size_t param = 1; param <= 3; ++param)
            {
                const DWORD pair = option->Param[param];
                const WORD values[] = { LOWORD(pair), HIWORD(pair) };
                for (size_t half = 0; half < _countof(values); ++half)
                {
                    const LONG value = values[half];
                    if (value && value < range.minimum)
                        range.minimum = value;
                    if (value > range.maximum)
                        range.maximum = value;
                }
            }
            return range;
        }
        SMLog(SM_LOG_WARNING, "Unknown Magic Option Code!!");
        return range;
    }

    // 0x100299E0
    bool MatchesGroup(const std::string& group, const RefObjItem& item)
    {
        const RefTypeID& type = item.TypeID;
        const WORD subtype = type.TypeID3;
        const WORD kind = type.TypeID4;
        const bool armor = subtype == 1 || subtype == 2 || subtype == 3
                           || subtype == 9 || subtype == 10 || subtype == 11;
        const bool accessory = subtype == 5 || subtype == 12;
        struct GroupMatch
        {
            const char* name;
            bool matches;
        };
        const GroupMatch groups[] =
        {
            {"weapon", subtype == 6}, {"armor", armor}, {"accessory", accessory},
            {"sword", subtype == 6 && kind == 2}, {"blade", subtype == 6 && kind == 3},
            {"spear", subtype == 6 && kind == 4}, {"tblade", subtype == 6 && kind == 5},
            {"bow", subtype == 6 && kind == 6}, {"helm", armor && kind == 1},
            {"shoulderguard", armor && kind == 2}, {"mail", armor && kind == 3},
            {"pants", armor && kind == 4}, {"gauntlet", armor && kind == 5},
            {"boots", armor && kind == 6}, {"shield", subtype == 4 && (kind == 1 || kind == 2)},
            {"earring", accessory && kind == 1}, {"necklace", accessory && kind == 2},
            {"ring", accessory && kind == 3}, {"avatar_helm", subtype == 13 && kind == 1},
            {"avatar_mail", subtype == 13 && kind == 2},
            {"avatar_mail_addon", subtype == 13 && kind == 3},
            {"avatar_extra", subtype == 13 && kind == 4}
        };
        for (size_t index = 0; index < _countof(groups); ++index)
        {
            if (group == groups[index].name)
                return groups[index].matches;
        }
        return group == item.CodeName128;
    }

    // 0x10029DC0
    bool MatchesItem(const RefMagicOption& option, const RefObjItem& item)
    {
        const int degree = (static_cast<int>(item.ItemClass) - 1) / 3 + 1;
        if (option.Service != 1 || (option.MLevel != degree && !SpecialLevel(option)))
            return false;
        for (size_t index = 0; index < _countof(option.AvailItemGroup); ++index)
        {
            if (item.ItemClass >= option.ReqClass[index]
                && MatchesGroup(option.AvailItemGroup[index], item))
                return true;
        }
        return false;
    }
}

// 0x10023750 y 0x100237E0
CItemMagOptDlg::CItemMagOptDlg(const RefObjItem& item, const UserEditMagicOption& option,
                               const std::vector<UserEditMagicOption>& existing)
    : m_item(item), m_existing(existing), m_option(option)
{
    m_dwParam = 110;
}

// 0x100238F0 (0x10023850, destructor con borrado)
CItemMagOptDlg::~CItemMagOptDlg()
{
}

// 0x10029E50
LRESULT CItemMagOptDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    InsertCommandHandlerWithCode(this, IDC_1075, CBN_SELCHANGE, &CItemMagOptDlg::OnSelection);
    SetItemText(IDC_1079, GetUserEditItemName(m_item.ID).c_str());
    m_options = GetItem(IDC_1075);
    FillOptions();
    if (m_option.id)
    {
        EnableItem(IDC_1075, false);
        ShowRange(static_cast<WORD>(m_option.id), m_option.value);
    }
    return 0;
}

// 0x10029FF0
LRESULT CItemMagOptDlg::OnOK(WPARAM wParam, LPARAM lParam)
{
    const WORD id = static_cast<WORD>(ComboBox_GetCurSelData(m_options));
    if (!id)
    {
        SMLog(SM_LOG_WARNING, "No Magic Option Selected!");
        return 0;
    }
    LONG value;
    if (!ReadUserEditNumber(GetItemText(IDC_1077), value))
        return 0;
    CGameRefData* data = CGameRefData::GetInstance();
    const OptionRange range = GetRange(data ? data->GetRefMagicOption(id) : NULL);
    if (static_cast<DWORD>(value) < static_cast<DWORD>(range.minimum)
        || static_cast<DWORD>(value) > static_cast<DWORD>(range.maximum))
    {
        MessageBoxA(m_options, "Insert Invalid data", "error", MB_ICONERROR);
        return 0;
    }
    m_option.id = id;
    m_option.value = value;
    return CWin32Dialog::OnOK(wParam, lParam);
}

// 0x1002A130
LRESULT CItemMagOptDlg::OnSelection(WPARAM, LPARAM)
{
    ShowRange(static_cast<WORD>(ComboBox_GetCurSelData(m_options)), -1);
    return 0;
}

// 0x1002A160
void CItemMagOptDlg::ShowRange(WORD id, LONG initial)
{
    CGameRefData* data = CGameRefData::GetInstance();
    const OptionRange range = GetRange(data ? data->GetRefMagicOption(id) : NULL);
    SetItemInt(IDC_1076, range.minimum, true);
    SetItemInt(IDC_1078, range.maximum, true);
    SetItemInt(IDC_1077, initial == -1 ? range.minimum : initial, true);
    EnableItem(IDC_1076, false);
    EnableItem(IDC_1078, false);
    EnableItem(IDC_1077, range.maximum != range.minimum);
}

// 0x1002A200
void CItemMagOptDlg::FillOptions()
{
    CGameRefData* data = CGameRefData::GetInstance();
    std::set<WORD> ids;
    if (!data || !data->GetMagicOptionSet(m_item.Country, ids))
    {
        SMLog(SM_LOG_WARNING, "Cannot find MagicOptAssign By Country");
        return;
    }
    std::set<int> used;
    for (size_t index = 0; index < m_existing.size(); ++index)
    {
        const RefMagicOption* option = data->GetRefMagicOption(m_existing[index].id);
        if (option)
            used.insert(option->Param[0]);
    }
    for (std::set<WORD>::const_iterator it = ids.begin(); it != ids.end(); ++it)
    {
        const RefMagicOption* option = data->GetRefMagicOption(*it);
        if (!option || (*it != m_option.id
            && (!MatchesItem(*option, m_item) || used.count(option->Param[0]))))
            continue;
        char title[256];
        if (SpecialLevel(*option) || *it == m_option.id)
            sprintf_s(title, sizeof(title), "%s [+ %d]", option->MOptName128.c_str(), option->MLevel);
        else
            sprintf_s(title, sizeof(title), "%s", option->MOptName128.c_str());
        AddUserEditComboItem(m_options, title, *it);
        if (*it == m_option.id)
            SelectUserEditComboString(m_options, title);
    }
}
