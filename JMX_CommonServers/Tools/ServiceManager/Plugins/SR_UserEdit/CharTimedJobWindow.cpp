#include "CharTimedJobWindow.h"

#include <commctrl.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "GameRefData.h"
#include "SR_UserEdit.h"
#include "resource.h"

using namespace ServerFramework;

namespace
{
    enum
    {
        EDIT_TIMED_JOB = 12,
        MAX_CHARACTER_NAME = 32,
        MENU_REMOVE_TIMED_JOB = 1
    };

    // 0x100D4AD8
    const char* const TimedJobCategories[] =
    {
        "TIMEDJOB_CATEGORY_KEEP_SKILL",
        "TIMEDJOB_CATEGORY_RESTRICTION",
        "TIMEDJOB_CATEGORY_PENALTY",
        "TIMEDJOB_CATEGORY_PREMIUM_EXP_ITEM",
        "TIMEDJOB_CATEGORY_EXPDATE_LIMITED_JOB",
        "TIMEDJOB_CATEGORY_COMPOSITE_ITEM",
        "TIMEDJOB_CATEGORY_COOLTIME",
        "TIMEDJOB_CATEGORY_SPECIAL_TRADE",
        "TIMEDJOB_CATEGORY_PET_SKILL_ITEM",
        "TIMEDJOB_CATEGORY_PREMIUM_SP_ITEM",
        "TIMEDJOB_CATEGORY_CHAR_PARAM_KEEPER"
    };

    // 0x100D4F98
    const char* const TimedJobPenalties[] =
    {
        "PENALTY_TYPE_PK",
        "PENALTY_TYPE_GUILD_ENTRY",
        "PENALTY_TYPE_TRIJOB_ENTRY",
        "PENALTY_TYPE_COOLTIME_BY_CALL_GUILDMEMBERS_ITEM",
        "PENALTY_TYPE_MERCENARY_SUMMON_DISABLE",
        "PENALTY_TYPE_USE_SIEGE_PORTAL",
        "",
        "PENALTY_TYPE_TRAINING_CAMP_TIME_PENALTY_DISSOLVATION",
        "PENALTY_TYPE_TRAINING_CAMP_TIME_PENALTY_BAN_MEMBER",
        "PENALTY_TYPE_TRAINING_CAMP_TIME_PENALTY_APPRENTICE_SECEDE",
        "PENALTY_TYPE_TRAINING_CAMP_TIME_PENALTY_SUB_MENTOR_SECEDE",
        "PENALTY_TYPE_ERROR_COUPON"
    };
}

// 0x10018810
CCharTimedJobWindow::CCharTimedJobWindow()
    : m_shards(NULL), m_jobs(NULL), m_shard(0)
{
}

// 0x10018990
CCharTimedJobWindow::~CCharTimedJobWindow()
{
}

// 0x10018A40
bool CCharTimedJobWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_CHAR_TIMED_JOB_WINDOW, parent))
        return false;
    InsertMsgHandler(WM_SIZE, &CCharTimedJobWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CCharTimedJobWindow::OnNotify);
    InsertCommandHandler(IDC_1002, &CCharTimedJobWindow::OnQuery);
    m_shards = GetItem(IDC_1000);
    m_jobs = GetItem(IDC_1086);
    AddAnchor(m_jobs, 0x8F);
    SendMessageA(m_jobs, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    FillUserEditShards(m_shards, 1);
    const UserEditColumn columns[] = {
        { "ID", 50, 0 }, { "Category", 150, 0 }, { "JobID", 150, 0 },
        { "TimeToKeep", 100, 0 }, { "Data1", 50, 0 }, { "Data2", 50, 0 },
        { "Data3", 50, 0 }, { "Data4", 50, 0 }, { "Data5", 50, 0 },
        { "Data6", 50, 0 }, { "Data7", 50, 0 }, { "Data8", 50, 0 }
    };
    AddUserEditColumns(m_jobs, columns, _countof(columns));
    return true;
}

// 0x10018CB0
void CCharTimedJobWindow::Destroy()
{
    Clear();
}

// 0x10018CC0
LRESULT CCharTimedJobWindow::OnQuery(WPARAM, LPARAM)
{
    Clear();
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    m_character = GetItemText(IDC_1001);
    if (m_character.empty() || !m_shard)
    {
        SMLog(SM_LOG_WARNING, "please type char name or select shard");
        return 0;
    }
    if (m_character.size() > MAX_CHARACTER_NAME)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", MAX_CHARACTER_NAME);
        return 0;
    }
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "Cannot find shard information");
        return 0;
    }
    CMsg* message = g_pSMNet->AllocMsg(0x7203);
    *message << shard->wManagerID << WORD(0x4007) << BYTE(0) << BYTE(EDIT_TIMED_JOB)
             << m_character;
    g_pSMNet->SendMsg(message);
    EnableQuery(false);
    return 0;
}

// 0x10018E90. Los lectores 0x10019190..0x10019730 leen el mismo cuerpo de 40 bytes.
void CCharTimedJobWindow::OnQueryReply(CMassiveMsg& message)
{
    ResetControls();
    BYTE hasRow;
    message >> hasRow;
    while (hasRow)
    {
        DWORD id;
        Row row;
        message >> id >> row.category;
        if (row.category >= _countof(TimedJobCategories))
            return;
        message >> row.value;
        const int index = static_cast<int>(ListView_AppendItemText(m_jobs, "", id));
        ListView_SetItemTextF(m_jobs, index, 0, "%d", static_cast<LONG>(id));
        ListView_SetItemTextF(m_jobs, index, 1, "[%s]", TimedJobCategories[row.category]);
        const std::string description = DescribeJob(row);
        ListView_SetItemTextF(m_jobs, index, 2, "[%s]", description.c_str());
        ListView_SetItemTextF(m_jobs, index, 3, "%d", row.value.timeToKeep);
        for (size_t column = 0; column < _countof(row.value.data); ++column)
            ListView_SetItemTextF(m_jobs, index, 4 + static_cast<int>(column),
                                  "%d", row.value.data[column]);
        // 0x10019E10: conserva la primera entrada si se repite el ID.
        m_rows.insert(JobRows::value_type(id, row));
        message >> hasRow;
    }
}

// 0x100197C0
std::string CCharTimedJobWindow::DescribeJob(Row& row)
{
    DWORD key = row.value.jobID;
    bool searchSkill = false;
    switch (row.category)
    {
    case 0:
        searchSkill = true;
        break;
    case 2:
        return key < _countof(TimedJobPenalties) ? TimedJobPenalties[key] : "Unknown";
    case 3: case 5: case 8: case 9: case 10:
        break;
    case 6:
        break;
    default:
        return "Unknown";
    }
    CGameRefData* data = CGameRefData::GetInstance();
    if (data)
    {
        if (row.category == 6)
        {
            searchSkill = key != 100;
            if (searchSkill)
                row.value.jobID = 200;
            key = row.value.data[0];
        }
        if (searchSkill)
        {
            const RefSkill* skill = data->GetRefSkill(key);
            if (skill)
                return skill->Basic_Name;
        }
        else
        {
            const RefObjItem* item = data->GetRefObjItem(key);
            if (item)
                return item->ObjName128;
        }
    }
    char fallback[64];
    sprintf_s(fallback, sizeof(fallback), "JOBID[%d]", static_cast<LONG>(row.value.jobID));
    return fallback;
}

// 0x100199B0
LRESULT CCharTimedJobWindow::OnNotify(WPARAM control, LPARAM data)
{
    const NMHDR* notification = reinterpret_cast<const NMHDR*>(data);
    if (control == IDC_1086 && notification->code == NM_RCLICK)
        OnContextMenu(static_cast<int>(control));
    return 0;
}

// 0x100199E0
void CCharTimedJobWindow::OnContextMenu(int control)
{
    if (m_jobs != GetItem(control))
        return;
    CWin32Control_PopupMenu menu;
    const int selected = static_cast<int>(ListView_GetFirstSelectedItem(m_jobs));
    if (selected == -1)
        return;
    menu.AppendItemF(MF_STRING, MENU_REMOVE_TIMED_JOB, "Remove Selected Item");
    LVITEMA item = {0};
    item.mask = LVIF_PARAM;
    item.iItem = selected;
    SendMessageA(m_jobs, LVM_GETITEMA, 0, reinterpret_cast<LPARAM>(&item));
    const DWORD id = static_cast<DWORD>(item.lParam);
    const JobRows::const_iterator row = m_rows.find(id);
    if (menu.TrackAtCursor(m_hWnd) != MENU_REMOVE_TIMED_JOB || row == m_rows.end()
        || MessageBoxA(NULL, "CAUTION: DELETE TimedJob. continue?", "SMC_WARNING",
                       MB_YESNO | MB_ICONWARNING) != IDYES)
        return;
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "Cannot find shard information");
        return;
    }
    CMsg* message = g_pSMNet->AllocMsg(0x7203);
    *message << shard->wManagerID << WORD(0x4007) << BYTE(1) << BYTE(EDIT_TIMED_JOB)
             << BYTE(1) << m_character << id << row->second.category << row->second.value.jobID;
    g_pSMNet->SendMsg(message);
}

// 0x10019BD0
void CCharTimedJobWindow::Clear()
{
    ListView_DeleteAllItems(m_jobs);
    m_rows.clear();
    m_shard = 0;
    m_character.clear();
}

// 0x10019D20
LRESULT CCharTimedJobWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10019D30
void CCharTimedJobWindow::ResetControls()
{
    EnableQuery(true);
}

void CCharTimedJobWindow::EnableQuery(bool enabled)
{
    EnableItem(IDC_1001, enabled);
    EnableItem(IDC_1002, enabled);
    EnableItem(IDC_1000, enabled);
}
