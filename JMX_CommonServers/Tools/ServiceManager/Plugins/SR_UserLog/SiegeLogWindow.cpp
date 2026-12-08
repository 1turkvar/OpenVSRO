#include "SR_UserLog.h"

#include <commctrl.h>
#include <map>
#include <stdlib.h>
#include "BSLib/Util/DateTimeUtil.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "Tools/ServiceManager/Plugins/Common/RefDataParser2.h"
#include "resource.h"

using namespace ServerFramework;

namespace
{
const WORD SiegeRelay = 0x7203;
const WORD SiegeRequest = 0x400E;
const WORD SiegeReply = 0x800E;
const int SiegePageSize = 50;

// 0x10030090 (fields) and 0x10030F80 (enabled fortress records, in ID order).
void PopulateFortresses(HWND hCombo)
{
    CRefDataParser2 parser;
    if (!parser.Open("SR_GameRefData\\SiegeFortress.txt"))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load SR_GameRefData\\SiegeFortress.txt");
        return;
    }

    std::map<DWORD, std::string> fortresses;
    CLineParser line;
    while (parser.Next(line))
    {
        if (atol(line.Field(0)))
            fortresses.insert(std::make_pair((DWORD)atol(line.Field(1)), line.Field(2)));
    }
    for (std::map<DWORD, std::string>::const_iterator it = fortresses.begin(); it != fortresses.end(); ++it)
        ComboBox_AddStringFmtWithData(hCombo, it->first, "%s", it->second.c_str());
    SendMessageA(hCombo, CB_SETCURSEL, 0, 0);
}

struct SiegeLogRow
{
    DWORD dwFortress;
    TIMESTAMP_STRUCT time;
    BYTE byEvent;
    DWORD dwCharacter;
    int nData1;
    int nData2;
    std::string strDescription;
};

// 0x100244D0
void AppendSiegeRow(HWND hList, const SiegeLogRow& row)
{
    const char* pszEvent = "";
    const char* pszSource = row.strDescription.c_str();
    char szEvent[64] = "";
    char szDetails[1024] = "";
    switch (row.byEvent)
    {
    case 1: pszEvent = "Siege Start!"; break;
    case 2: pszEvent = "Siege End!"; break;
    case 3:
        pszEvent = "Result Change Owner!";
        if (row.nData1 == 1 || row.nData1 == 2)
            sprintf_s(szDetails, "%s Success! Guild Name : ^2%s^0",
                      row.nData1 == 1 ? "Defense" : "Offense", pszSource);
        break;
    case 4:
        pszEvent = "Result Change Temporary Owner";
        sprintf_s(szDetails, "Temporary Fortress Occupy! Guild Name : ^2%s^0", pszSource);
        break;
    case 5: case 6: case 7: case 8:
    {
        const char* const events[] = {"Add Struct", "Upgrade Struct", "Repair Struct", "Remove Struct"};
        pszEvent = events[row.byEvent - 5];
        sprintf_s(szDetails, "Siege Struct Name : ^2%s^0", pszSource);
        break;
    }
    case 9: case 0x10:
        pszEvent = row.byEvent == 9 ? "Enroll Siege Request!" : "Cancel Siege Request!";
        sprintf_s(szDetails, "%s %s Siege Request! Guild Name : ^2%s^0",
                  row.byEvent == 9 ? "Enroll" : "Cancel", row.nData1 ? "Defense" : "Offense", pszSource);
        break;
    case 0x11: case 0x13:
        pszEvent = row.byEvent == 0x11 ? "Forge Siege Item" : "Collect Forge Siege Item";
        sprintf_s(szDetails, "Item Name : ^2%s^0, Item Num : ^2%d^0", pszSource, row.nData1);
        break;
    case 0x12:
        pszEvent = "Cancel Forge Siege Item";
        sprintf_s(szDetails, "Item Name : ^2%s^0", pszSource);
        break;
    case 0x14: case 0x15: case 0x16:
    {
        const char* const events[] = {"Add Siege Object", "Dead Siege Object", "Remove Siege Object"};
        pszEvent = events[row.byEvent - 0x14];
        sprintf_s(szDetails, "Object Name : ^2%s^0", pszSource);
        break;
    }
    case 0x17: case 0x18:
        pszEvent = row.byEvent == 0x17 ? "Success to add reward" : "Failed to add reward";
        sprintf_s(szDetails, "%s", pszSource);
        break;
    default:
        sprintf_s(szEvent, "Unknown Event Log [^2%d^0]", row.byEvent);
        pszEvent = szEvent;
        break;
    }
    const int nItem = (int)ListView_AppendItemText(hList, "", 0);
    ListView_SetItemTextF(hList, nItem, 0, "%s", pszEvent);
    ListView_SetItemTextF(hList, nItem, 1, "%s", szDetails);
    ListView_SetItemTextF(hList, nItem, 2, "%s", Timestamp_Format(&row.time).c_str());
}
}

// 0x100236A0
CSiegeLogWindow::CSiegeLogWindow() : m_bWaiting(false), m_byCategory(0)
{
}

// 0x10023780
CSiegeLogWindow::~CSiegeLogWindow()
{
}

// 0x10023870 (template and static controls).
bool CSiegeLogWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, 106, hParent))
        return false;

    const HWND hList = GetItem(IDC_1027);
    const HWND hShard = GetItem(IDC_1028);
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
    PopulateFortresses(GetItem(IDC_1029));
    ComboBox_AddStringFmtWithData(hCategory, 0, "%s", "Start And End");
    ComboBox_AddStringFmtWithData(hCategory, 1, "%s", "Result Defense And Offense");
    ComboBox_AddStringFmtWithData(hCategory, 2, "%s", "Temporary Result Change Owner");
    ComboBox_AddStringFmtWithData(hCategory, 3, "%s", "Struct");
    ComboBox_AddStringFmtWithData(hCategory, 4, "%s", "Request");
    ComboBox_AddStringFmtWithData(hCategory, 5, "%s", "Forge Item");
    ComboBox_AddStringFmtWithData(hCategory, 6, "%s", "Object");
    ComboBox_AddStringFmtWithData(hCategory, 7, "%s", "Success And Failed Add Reward");
    ComboBox_AddStringFmtWithData(hCategory, 250, "%s", "All");
    SendMessageA(hCategory, CB_SETCURSEL, 0, 0);
    ListView_InsertColumnA_2(hList, 0, "Event", 200, LVCFMT_LEFT);
    ListView_InsertColumnA_2(hList, 1, "Description", 400, LVCFMT_LEFT);
    ListView_InsertColumnA_2(hList, 2, "Time", 150, LVCFMT_LEFT);
    AddAnchor(hList, 0xF);
    EnableItem(IDC_1036, false);
    InsertMsgHandler(WM_SIZE, &CSiegeLogWindow::OnSize);
    InsertCommandHandler(IDC_1034, &CSiegeLogWindow::OnQuery);
    InsertCommandHandler(IDC_1035, &CSiegeLogWindow::OnCopy);
    InsertCommandHandler(IDC_1036, &CSiegeLogWindow::OnMore);
    return true;
}

// 0x10023D70
LRESULT CSiegeLogWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10023DE0
LRESULT CSiegeLogWindow::OnQuery(WPARAM, LPARAM)
{
    EnableItem(IDC_1036, false);
    ListView_DeleteAllItems(GetItem(IDC_1027));
    const std::string strBegin = DateTimePicker_FormatDateTimeString(GetItem(IDC_1030), GetItem(IDC_1031));
    m_strEnd = DateTimePicker_FormatDateTimeString(GetItem(IDC_1032), GetItem(IDC_1033));
    m_strLastTime.clear();
    m_byCategory = (BYTE)ComboBox_GetCurSelData(GetItem(IDC_1009));
    SendQuery(strBegin);
    return 0;
}

// 0x10024360
LRESULT CSiegeLogWindow::OnMore(WPARAM, LPARAM)
{
    SendQuery(m_strLastTime);
    return 0;
}

void CSiegeLogWindow::SendQuery(const std::string& strBegin)
{
    if (m_bWaiting)
    {
        SMLog(SM_LOG_WARNING, "blocked. wait for response");
        return;
    }
    EnableItem(IDC_1036, false);
    const WORD wShard = (WORD)ComboBox_GetCurSelData(GetItem(IDC_1028));
    const DWORD dwFortress = (DWORD)ComboBox_GetCurSelData(GetItem(IDC_1029));
    const CERT_SHARD* pShard = wShard ? g_pSMArch->FindShard(wShard) : NULL;
    if (!pShard || !dwFortress)
    {
        SMLog(SM_LOG_WARNING, "please type siege fortress name or select shard");
        return;
    }
    CMsg* pRequest = g_pSMNet->AllocMsg(SiegeRelay);
    *pRequest << pShard->wManagerID << SiegeRequest << dwFortress << m_byCategory << strBegin << m_strEnd;
    g_pSMNet->SendMsg(pRequest);
    m_bWaiting = true;
}

// 0x100240A0
LRESULT CSiegeLogWindow::OnCopy(WPARAM, LPARAM)
{
    ListView_CopyAllToClipboard(GetItem(IDC_1027), 3);
    SMLog(SM_LOG_NOTIFY, "log data copy to clipboard");
    return 0;
}

// 0x10023D80
bool CSiegeLogWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg || (pMassive && pMassive->GetOpcode() != SiegeReply))
        return false;
    if (pMassive)
        ReadReply(*pMassive);
    return true;
}

// 0x100240D0
void CSiegeLogWindow::ReadReply(CMassiveMsg& reply)
{
    m_bWaiting = false;
    BYTE byStatus;
    reply >> byStatus;
    if (byStatus == 2)
    {
        SMLog(SM_LOG_WARNING, "query SiegeLog failed");
        return;
    }
    BYTE byCategory;
    WORD wCount;
    reply >> byCategory >> wCount;
    const HWND hList = GetItem(IDC_1027);
    for (unsigned i = 0; i < wCount; ++i)
    {
        SiegeLogRow row;
        reply >> row.dwFortress >> row.time >> row.byEvent >> row.dwCharacter >> row.nData1 >> row.nData2;
        ReadMassiveString(&reply, row.strDescription);
        AppendSiegeRow(hList, row);
    }
    if (wCount)
        ReadMassiveString(&reply, m_strLastTime);
    EnableItem(IDC_1036, wCount >= SiegePageSize);
    SMLog(SM_LOG_NOTIFY, "^2%d^0 log found", (signed char)wCount);
}
