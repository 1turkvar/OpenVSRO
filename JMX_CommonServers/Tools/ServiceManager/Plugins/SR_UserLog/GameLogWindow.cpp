#include "SR_UserLog.h"

#include <commctrl.h>
#include <vector>
#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "resource.h"

using namespace ServerFramework;

namespace
{
const WORD GameRelay = 0x7203;
const WORD GameRequest = 0x4001;
const WORD GameReply = 0x8001;
const DWORD GamePageSize = 50;
enum GameCategory { CharacterLog = 1, ItemLog = 2, QuestLog = 3, SerialLog = 4 };

struct QueryOption { BYTE byID; const char* pszLabel; };
const QueryOption CharacterOptions[] =
{
    {0, "Create_n_Delete"}, {1, "Login_n_Out"}, {2, "Dead_or_Alive"}, {3, "Level_or_EXP"},
    {4, "State Change"}, {6, "Triangle JOB"}, {7, "Guild"}, {8, "Skill"}, {13, "TrainingCamp"},
    {14, "SiegeFortress"}, {9, "SMC Operation"}, {18, "Event Skill Point"}, {255, "All"}
};
const QueryOption ItemOptions[] =
{
    {0, "Inventory"}, {23, "Avatar Inventory"}, {1, "Drop_n_Pick"}, {2, "Shop"},
    {3, "FleaMarket"}, {13, "FleaMarket Network"}, {4, "Exchange"}, {5, "Gold"}, {6, "Chest"},
    {7, "Cos"}, {8, "Alchemy"}, {9, "Premium Exp"}, {16, "Query By Codename"},
    {17, "SMC Operation"}, {12, "Guild Chest"}, {18, "Gacha"}, {19, "CompositeItem"},
    {20, "RestoredSoldItem"}, {24, "ParamKeeperItem"}, {25, "AvatarSpecialItem"},
    {26, "Socket"}, {255, "All"}
};

struct CharacterLogRow
{
    TIMESTAMP_STRUCT time;
    BYTE byEvent;
    DWORD dwData1, dwData2;
    std::string strPosition, strDescription;
};

// 0x10014990: common row fields. Individual event descriptions use reference tables.
void AppendCharacterRow(HWND hList, const CharacterLogRow& row)
{
    const int n = (int)ListView_AppendItemText(hList, "", 0);
    ListView_SetItemTextF(hList, n, 0, "%d", row.byEvent);
    ListView_SetItemTextF(hList, n, 1, "%s", row.strDescription.c_str());
    ListView_SetItemTextF(hList, n, 2, "%s", row.strPosition.c_str());
    ListView_SetItemTextF(hList, n, 3, "%s", Timestamp_Format(&row.time).c_str());
}
}

// 0x10011600
CGameLogWindow::CGameLogWindow()
    : m_hPlugin(NULL), m_wManagerID(0), m_byCategory(0), m_byOption(0), m_nColumns(0),
      m_byColumnsCategory(0), m_bSerialFromMenu(false)
{
}

// 0x10011750
CGameLogWindow::~CGameLogWindow()
{
}

// 0x100119E0 (template and static controls).
bool CGameLogWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, 102, hParent))
        return false;
    m_hPlugin = hInstance;

    const HWND hList = GetItem(IDC_1007);
    const HWND hShard = GetItem(IDC_1008);
    const HWND hCategory = GetItem(IDC_1009);
    SendMessageA(hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_HEADERDRAGDROP);
    const CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::const_iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        const CERT_SHARD& shard = **it;
        ComboBox_AddStringFmtWithData(hShard, shard.wID, "%s", (const char*)shard.ab3 + 1);
    }
    SendMessageA(hShard, CB_SETCURSEL, 0, 0);
    ComboBox_AddStringFmtWithData(hCategory, 1, "%s", "Character");
    ComboBox_AddStringFmtWithData(hCategory, 2, "%s", "Item");
    ComboBox_AddStringFmtWithData(hCategory, 3, "%s", "Quest");
    ComboBox_AddStringFmtWithData(hCategory, 4, "%s", "Item by Serial");
    EnableItem(IDC_1006, false);
    EnableItem(IDC_1012, false);
    EnableItem(IDC_1014, false);
    SetItemInt(IDC_1013, 1, true);
    AddAnchor(hList, 0xF);
    InsertMsgHandler(WM_SIZE, &CGameLogWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CGameLogWindow::OnNotify);
    InsertCommandHandler(IDC_1010, &CGameLogWindow::OnQuery);
    InsertCommandHandler(IDC_1006, &CGameLogWindow::OnMore);
    InsertCommandHandler(IDC_1011, &CGameLogWindow::OnCopy);
    InsertCommandHandler(IDC_1000, &CGameLogWindow::OnSetDuration);
    InsertCommandHandlerWithCode(this, IDC_1009, CBN_SELCHANGE, &CGameLogWindow::OnCategoryChanged);
    InsertCommandHandlerWithCode(this, IDC_1012, CBN_SELCHANGE, &CGameLogWindow::OnItemFilterChanged);
    return true;
}

// 0x10011EC0
LRESULT CGameLogWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10012BC0
LRESULT CGameLogWindow::OnCategoryChanged(WPARAM, LPARAM)
{
    const BYTE byCategory = (BYTE)ComboBox_GetCurSelData(GetItem(IDC_1009));
    const HWND hOptions = GetItem(IDC_1012);
    if (byCategory == SerialLog)
        return 0;
    SendMessageA(hOptions, CB_RESETCONTENT, 0, 0);
    EnableItem(IDC_1012, byCategory == CharacterLog || byCategory == ItemLog);
    if (byCategory == CharacterLog || byCategory == ItemLog)
    {
        const QueryOption* pOptions = byCategory == CharacterLog ? CharacterOptions : ItemOptions;
        const size_t nOptions = byCategory == CharacterLog ? _countof(CharacterOptions) : _countof(ItemOptions);
        for (size_t i = 0; i < nOptions; ++i)
            ComboBox_AddStringFmtWithData(hOptions, pOptions[i].byID, "%s", pOptions[i].pszLabel);
        SendMessageA(hOptions, CB_SETCURSEL, 0, 0);
    }
    return 0;
}

// 0x10012EE0
LRESULT CGameLogWindow::OnItemFilterChanged(WPARAM, LPARAM)
{
    const bool bFilter = ComboBox_GetCurSelData(GetItem(IDC_1009)) == ItemLog
                      && ComboBox_GetCurSelData(GetItem(IDC_1012)) == 16;
    EnableItem(IDC_1014, bFilter);
    return 0;
}

// 0x10013AB0
LRESULT CGameLogWindow::OnSetDuration(WPARAM, LPARAM)
{
    const int nDays = (int)GetItemInt(IDC_1013, true);
    if (nDays < 0)
    {
        SMLog(SM_LOG_WARNING, "please type days");
        return 0;
    }
    CDateTime now = CDateTime::GetCurrent();
    SYSTEMTIME begin, end;
    now.GetAsSystemTime(end);
    now -= CTimeSpan(nDays, 0, 0, 0);
    now.GetAsSystemTime(begin);
    Dlg_SetDateTimePickers(m_hWnd, IDC_1002, IDC_1003, &begin);
    Dlg_SetDateTimePickers(m_hWnd, IDC_1004, IDC_1005, &end);
    return 0;
}

// 0x10011C50
void CGameLogWindow::ResetColumns(BYTE byCategory)
{
    if (byCategory == SerialLog)
        return;
    const HWND hList = GetItem(IDC_1007);
    ListView_DeleteAllItems(hList);
    if (byCategory == m_byColumnsCategory)
        return;
    while (m_nColumns)
    {
        ListView_DeleteColumn(hList, 0);
        --m_nColumns;
    }
    m_byColumnsCategory = byCategory;
    if (byCategory == ItemLog)
        m_nColumns = ItemHistory_InsertColumns(hList, false);
    else
    {
        const char* const columns[] = {"Event", "Description", "Position", "Time"};
        const int widths[] = {200, 400, 200, 150};
        for (size_t i = 0; i < _countof(columns); ++i)
            ListView_InsertColumnA_2(hList, (int)i, columns[i], widths[i], LVCFMT_LEFT);
        m_nColumns = _countof(columns);
    }
}

// 0x10012000
LRESULT CGameLogWindow::OnQuery(WPARAM, LPARAM)
{
    const WORD wShard = (WORD)ComboBox_GetCurSelData(GetItem(IDC_1008));
    const BYTE byCategory = (BYTE)ComboBox_GetCurSelData(GetItem(IDC_1009));
    const BYTE byOption = (BYTE)ComboBox_GetCurSelData(GetItem(IDC_1012));
    const CERT_SHARD* pShard = g_pSMArch->FindShard(wShard);
    std::string strCharacter = GetItemText(IDC_1001);
    std::string strFilter = GetItemText(IDC_1014);
    const std::string strBegin = DateTimePicker_FormatDateTimeString(GetItem(IDC_1002), GetItem(IDC_1003));
    const std::string strEnd = DateTimePicker_FormatDateTimeString(GetItem(IDC_1004), GetItem(IDC_1005));
    if ((byCategory == CharacterLog && byOption == 9) || (byCategory == ItemLog && byOption == 17))
        strCharacter = "SMC";
    if (!wShard || !pShard || !byCategory || strCharacter.empty() || strBegin.empty() || strEnd.empty())
    {
        SMLog(SM_LOG_WARNING, "some input fields are wrong");
        return 0;
    }
    if (byCategory != SerialLog && strCharacter.size() > 32)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", 32);
        return 0;
    }
    if (byCategory == ItemLog && byOption == 16 && (strFilter.empty() || strFilter.size() > 128))
    {
        SMLog(SM_LOG_WARNING, "invalid codename specified");
        return 0;
    }
    if (byCategory == SerialLog)
    {
        if (strCharacter.find_first_not_of("0123456789") != std::string::npos)
        {
            SMLog(SM_LOG_WARNING, "invalid serial number");
            return 0;
        }
        strFilter = strCharacter;
        strCharacter = "SMC";
    }
    m_wManagerID = pShard->wManagerID;
    m_byCategory = byCategory;
    m_byOption = byOption;
    m_strCharacter = strCharacter;
    m_strFrom = strBegin;
    m_strEnd = strEnd;
    m_strLastTime.clear();
    m_bSerialFromMenu = false;
    SendQuery(m_strFrom, strFilter);
    ResetColumns(byCategory);
    return 0;
}

void CGameLogWindow::SendQuery(const std::string& strBegin, const std::string& strFilter)
{
    CMsg* pRequest = g_pSMNet->AllocMsg(GameRelay);
    *pRequest << m_wManagerID << GameRequest << m_byCategory << m_byOption << m_strCharacter
              << strBegin << m_strEnd << strFilter;
    if (m_byCategory == SerialLog)
        *pRequest << GamePageSize;
    g_pSMNet->SendMsg(pRequest);
    EnableItem(IDC_1010, false);
    EnableItem(IDC_1006, false);
}

// 0x100138C0
LRESULT CGameLogWindow::OnMore(WPARAM, LPARAM)
{
    if (ListView_GetItemCount(GetItem(IDC_1007)))
        SendQuery(m_strLastTime, std::string());
    return 0;
}

// 0x10012540
LRESULT CGameLogWindow::OnCopy(WPARAM, LPARAM)
{
    ListView_CopyAllToClipboard(GetItem(IDC_1007), m_nColumns);
    SMLog(SM_LOG_NOTIFY, "log data copy to clipboard");
    return 0;
}

// 0x10012570 (notification) and 0x100127A0 (item context menu).
LRESULT CGameLogWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    const NMHDR* pHeader = reinterpret_cast<const NMHDR*>(lParam);
    if (wParam != IDC_1007 || pHeader->code != NM_RCLICK || m_byColumnsCategory != ItemLog)
        return 0;
    const HWND hList = GetItem(IDC_1007);
    const int nRow = ListView_GetNextItem(hList, -1, LVNI_SELECTED);
    if (nRow < 0)
        return 0;

    HMENU hMenu = CreatePopupMenu();
    if (!hMenu)
        return 0;
    AppendMenuA(hMenu, MF_STRING, 1, "Show History by Serial");
    AppendMenuA(hMenu, MF_STRING, 2, "Copy Serial To Clipboard");
    POINT point;
    GetCursorPos(&point);
    const int nCommand = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, point.x, point.y,
                                        0, m_hWnd, NULL);
    DestroyMenu(hMenu);
    const std::string strSerial = ListView_GetItemTextString(hList, nRow, 0);
    if (nCommand == 2)
        Clipboard_SetText(strSerial.c_str());
    else if (nCommand == 1 && !strSerial.empty() && strSerial != "0")
    {
        if (m_bSerialFromMenu)
        {
            SMLog(SM_LOG_NOTIFY, "SMC already request serial history.");
            return 0;
        }
        const WORD wShard = (WORD)ComboBox_GetCurSelData(GetItem(IDC_1008));
        const CERT_SHARD* pShard = g_pSMArch->FindShard(wShard);
        if (!pShard)
            return 0;

        const std::string strBegin = DateTimePicker_FormatDateTimeString(GetItem(IDC_1002), GetItem(IDC_1003));
        const std::string strEnd = DateTimePicker_FormatDateTimeString(GetItem(IDC_1004), GetItem(IDC_1005));
        CMsg* pRequest = g_pSMNet->AllocMsg(GameRelay);
        *pRequest << pShard->wManagerID << GameRequest << (BYTE)SerialLog << (BYTE)0
                  << std::string("SMC") << strBegin << strEnd << strSerial << (DWORD)30;
        g_pSMNet->SendMsg(pRequest);
        m_bSerialFromMenu = true;
    }
    return 0;
}

// 0x10011ED0
bool CGameLogWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg || (pMassive && pMassive->GetOpcode() != GameReply))
        return false;
    if (pMassive)
        ReadReply(*pMassive);
    return true;
}

// 0x10012F50
void CGameLogWindow::ReadReply(CMassiveMsg& reply)
{
    EnableItem(IDC_1010, true);
    if (!m_bSerialFromMenu)
        EnableItem(IDC_1006, true);
    BYTE byStatus;
    reply >> byStatus;
    if (byStatus == 2)
    {
        BYTE byError;
        reply >> byError;
        const char* const errors[] = {"unknown", "invalid operation", "cannot find target",
            "invalid req msg", "cannot find character", "db query failed", "invalid session id",
            "invalid overlap id"};
        if (byError >= 2 && byError < 2 + _countof(errors))
            SMLog(SM_LOG_FATAL, "query error : ^2%s", errors[byError - 2]);
        return;
    }

    BYTE byCategory, byOption;
    WORD wCount;
    reply >> byCategory >> byOption >> wCount;
    const HWND hList = GetItem(IDC_1007);
    std::vector<ItemHistoryRow> serialRows;
    for (unsigned i = 0; i < wCount; ++i)
    {
        if (byCategory == CharacterLog || byCategory == QuestLog)
        {
            CharacterLogRow row;
            reply >> row.time >> row.byEvent >> row.dwData1 >> row.dwData2;
            ReadMassiveString(&reply, row.strPosition);
            ReadMassiveString(&reply, row.strDescription);
            AppendCharacterRow(hList, row);
        }
        else if (byCategory == ItemLog || byCategory == SerialLog)
        {
            ItemHistoryRow row;
            row.Read(reply);
            if (byCategory == ItemLog)
                row.Append(hList);
            else
                serialRows.push_back(row);
        }
    }
    if (wCount)
        ReadMassiveString(&reply, m_strLastTime);
    if (!m_bSerialFromMenu)
        EnableItem(IDC_1006, wCount >= GamePageSize);
    if (byCategory == SerialLog)
    {
        if (serialRows.empty())
        {
            SMLog(SM_LOG_NOTIFY, "There are no Item History");
            return;
        }
        CItemSerialHistoryDlg dialog(m_hPlugin, this, serialRows);
        if (dialog.DoModal() == CItemSerialHistoryDlg::RequestAll)
        {
            char szSerial[32];
            sprintf_s(szSerial, "%I64d", serialRows.back().nSerial);
            const std::string strEmpty;
            const WORD wShard = (WORD)ComboBox_GetCurSelData(GetItem(IDC_1008));
            const CERT_SHARD* pShard = g_pSMArch->FindShard(wShard);
            if (!pShard)
                return;
            CMsg* pRequest = g_pSMNet->AllocMsg(GameRelay);
            *pRequest << pShard->wManagerID << GameRequest << (BYTE)SerialLog << (BYTE)0
                      << std::string("SMC") << strEmpty << strEmpty << std::string(szSerial) << (DWORD)0;
            g_pSMNet->SendMsg(pRequest);
            EnableItem(IDC_1010, false);
        }
        m_bSerialFromMenu = false;
    }
    SMLog(SM_LOG_NOTIFY, "^4%d^0 records are queried, current log : ^4%d", wCount, ListView_GetItemCount(hList));
}
