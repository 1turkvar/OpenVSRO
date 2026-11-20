#include "GameServer/LogBuilder.h"

#include "BSLib/Util/DateTimeUtil.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/AQGameJobs.h"
#include "GameServer/AQLogWriter.h"
#include "GameServer/AQOpenMarket.h"
#include "GameServer/AQTimedJob.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GObjExtern.h"
#include "GameServer/MainProcess.h"
#include "GameServer/StorageUpdate.h"

#include <strsafe.h>

CLogBuilder* g_pLogBuilder = NULL;

// The object 0xCC4CAC.
CLogBuilder g_LogBuilder;

CLogBuilder::CLogBuilder()
{
    if (g_pLogBuilder)
        BSAssertFail();
    g_pLogBuilder = this;
}

CLogBuilder::~CLogBuilder()
{
    g_pLogBuilder = NULL;
}

// ---------------------------------------------------------------------------------------------
// Names

void CLogBuilder::GetJobName(CGObjChar* pChar, std::string* pstrName)
{
    switch (GObjChar_GetSlot71(pChar))
    {
    case 1:
        pstrName->assign("Trader", 6);
        break;
    case 2:
        pstrName->assign("Robber", 6);
        break;
    case 3:
        pstrName->assign("Hunter", 6);
        break;
    default:
        pstrName->assign("no job", 6);
        break;
    }
}

void CLogBuilder::GetMurderStateName(BYTE byState, std::string* pstrName)
{
    switch (byState)
    {
    case 0:
        pstrName->assign("Neutral", 7);
        break;
    case 1:
        pstrName->assign("Assaulter", 9);
        break;
    case 2:
        pstrName->assign("Murderer", 8);
        break;
    default:
        pstrName->assign("Unknown", 7);
        break;
    }
}

void CLogBuilder::GetFreeBattleTeamName(CGObjPC* pPC, std::string* pstrName)
{
    pstrName->assign("no freebattle team", 0x12);
    if (!pPC)
        return;
    switch (*((BYTE*)pPC + 0x21EC))
    {
    case 1:
        *pstrName = "JuJak";
        break;
    case 2:
        *pstrName = "HyeonMu";
        break;
    case 3:
        *pstrName = "CheongRyong";
        break;
    case 4:
        *pstrName = "BackHo";
        break;
    case 5:
        *pstrName = "Kirin";
        break;
    }
}

void CLogBuilder::FormatPosition(std::string* pstrPos, CGObj* pObj)
{
    void* pRegion = GObj_GetRegion(pObj);
    if (!pRegion)
        return;
    const float* pPos = GObj_GetPos(pObj);
    char szPos[0x200];
    if (StringCchPrintfA(szPos, sizeof(szPos), "%s(0x%x) (%d, %d)",
                         GObjRegion_GetName(pRegion).c_str(), GObj_GetRegionID(pObj),
                         (int)pPos[0], (int)pPos[2]) != S_OK)
        BSAssertFail();
    pstrPos->assign(szPos, strlen(szPos));
}

void CLogBuilder::GetStorageLogOperation(BYTE* pbyLogOp, BYTE* pby1C, BYTE byKind,
                                         BYTE byOperation)
{
    *pbyLogOp = 0xFF;
    *pby1C = 0xFF;
    switch (byOperation)
    {
    case 0:
    case 1:
    case 16:
        if (byOperation)
            *pby1C = (byOperation != 16) + 2;
        else
            *pby1C = 0;
        switch (byKind)
        {
        case 0: *pbyLogOp = 10; break;
        case 1: *pbyLogOp = 11; break;
        case 2: *pbyLogOp = 13; break;
        case 3: *pbyLogOp = 14; break;
        case 4: *pbyLogOp = 15; break;
        }
        break;
    case 2:
        *pbyLogOp = 20;
        *pby1C = 3;
        break;
    case 3:
        *pbyLogOp = 21;
        *pby1C = 0;
        break;
    case 4:
        *pbyLogOp = 54;
        break;
    case 5:
        *pbyLogOp = 55;
        break;
    case 6:
    case 17:
    case 28:
        if (byOperation == 6 || byOperation == 28)
        {
            *pby1C = 0;
            *pbyLogOp = byOperation == 6 ? 30 : 114;
        }
        else
        {
            *pby1C = 2;
            *pbyLogOp = 114;
        }
        break;
    case 7:
    case 18:
        *pby1C = byOperation == 7 ? 0 : 2;
        *pbyLogOp = 31;
        break;
    case 8:
    case 19:
    case 43:
        // 24 cannot reach this case (it has its own).
        if (byOperation == 8 || byOperation == 24 || byOperation == 43)
            *pby1C = 0;
        else
            *pby1C = 2;
        *pbyLogOp = 32;
        break;
    case 9:
    case 20:
        *pby1C = byOperation == 9 ? 0 : 2;
        *pbyLogOp = 33;
        break;
    case 10:
        *pbyLogOp = 34;
        break;
    case 11:
        *pbyLogOp = 23;
        break;
    case 12:
        *pbyLogOp = 22;
        break;
    case 13:
        *pbyLogOp = 56;
        break;
    case 14:
    case 21:
        *pby1C = byOperation == 14 ? 0 : 2;
        *pbyLogOp = 40;
        break;
    case 15:
    case 22:
        *pby1C = byOperation == 15 ? 0 : 2;
        *pbyLogOp = 41;
        break;
    case 24:
        *pby1C = 0;
        *pbyLogOp = 35;
        break;
    case 29:
        *pby1C = 4;
        switch (byKind)
        {
        case 0: *pbyLogOp = 10; break;
        case 1: *pbyLogOp = 11; break;
        case 3: *pbyLogOp = 14; break;
        }
        break;
    case 30:
        *pbyLogOp = 119;
        *pby1C = 4;
        break;
    case 31:
        *pbyLogOp = 120;
        *pby1C = 0;
        break;
    case 32:
        *pbyLogOp = 117;
        break;
    case 33:
        *pbyLogOp = 118;
        break;
    case 34:
        *pbyLogOp = 42;
        break;
    case 35:
        *pbyLogOp = 0x92;
        *pby1C = 0;
        break;
    case 36:
        *pbyLogOp = 0x93;
        *pby1C = 5;
        break;
    case 39:
        if (byKind <= 1)
        {
            *pbyLogOp = 0x9B;
            *pby1C = 6;
        }
        else
        {
            *pbyLogOp = 0x9A;
            *pby1C = 0;
        }
        break;
    case 40:
        if (byKind <= 2)
        {
            *pbyLogOp = 0x9C;
            *pby1C = 0;
        }
        else
        {
            *pbyLogOp = 0x9A;
            *pby1C = 0;
        }
        break;
    case 41:
        *pbyLogOp = 0x9E;
        *pby1C = 6;
        break;
    case 42:
        *pbyLogOp = 0x9D;
        *pby1C = 0;
        break;
    }
}

// ---------------------------------------------------------------------------------------------
// Posting

bool CLogBuilder::PostCharLog(_LogChar* pLog)
{
    AQ_LogWriter* pJob = AQ_LogWriter::Alloc();
    if (!pJob->InitChar(*pLog))
    {
        pJob->ReturnToPool();
        return false;
    }
    CMainProcess* pMain = GetSingleton_CMainProcess();
    CTask* pTask = pMain->m_apOverlapTask[2];
    if (!pTask)
    {
        pJob->ReturnToPool();
        return false;
    }
    return pMain->PostJobToTask(pJob, pTask);
}

bool CLogBuilder::PostItemLog(_LogItem* pLog)
{
    AQ_LogWriter* pJob = AQ_LogWriter::Alloc();
    if (!pJob->InitItem(*pLog))
    {
        pJob->ReturnToPool();
        return false;
    }
    CMainProcess* pMain = GetSingleton_CMainProcess();
    CTask* pTask = pMain->m_apOverlapTask[3];
    if (!pTask)
    {
        pJob->ReturnToPool();
        return false;
    }
    return pMain->PostJobToTask(pJob, pTask);
}

bool CLogBuilder::PostSiegeFortressLog(_LogSiegeFortress* pLog)
{
    AQ_LogWriter* pJob = AQ_LogWriter::Alloc();
    if (!pJob->InitSiegeFortress(*pLog))
    {
        pJob->ReturnToPool();
        return false;
    }
    CMainProcess* pMain = GetSingleton_CMainProcess();
    CTask* pTask = pMain->m_apOverlapTask[4];
    if (!pTask)
    {
        pJob->ReturnToPool();
        return false;
    }
    return pMain->PostJobToTask(pJob, pTask);
}

bool CLogBuilder::PostServerEventLog(_LogServerEvent* pLog)
{
    AQ_LogWriter* pJob = AQ_LogWriter::Alloc();
    if (!pJob->InitServerEvent(*pLog))
    {
        pJob->ReturnToPool();
        return false;
    }
    CMainProcess* pMain = GetSingleton_CMainProcess();
    CTask* pTask = pMain->m_apOverlapTask[5];
    if (!pTask)
    {
        pJob->ReturnToPool();
        return false;
    }
    return pMain->PostJobToTask(pJob, pTask);
}

// ---------------------------------------------------------------------------------------------
// Fortress, server event and schedule logs

void CLogBuilder::LogSiegeFortress(DWORD dwFortressID, const char* pszDesc, BYTE byOperation,
                                   DWORD dw10, DWORD dw14, DWORD dw18)
{
    if (!dwFortressID)
        return;
    _LogSiegeFortress log;
    log.m_by0C = byOperation;
    log.m_dwFortressID = dwFortressID;
    log.m_dw10 = dw10;
    log.m_dw14 = dw14;
    log.m_dw18 = dw18;
    if (pszDesc)
        log.m_str1C.assign(pszDesc, strlen(pszDesc));
    PostSiegeFortressLog(&log);
}

void CLogBuilder::LogServerEvent(DWORD dwEventID, const char* pszDesc)
{
    if (!dwEventID)
        return;
    _LogServerEvent log;
    log.m_dwEventID = dwEventID;
    log.m_by0C = 4;
    if (pszDesc)
        log.m_str10.assign(pszDesc, strlen(pszDesc));
    PostServerEventLog(&log);
}

void CLogBuilder::LogSchedule(std::string str08, DWORD dw24, std::string str28, DWORD dw44,
                              std::string str48)
{
    AQ_LogWriter* pJob = AQ_LogWriter::Alloc();
    _LogSchedule log;
    log.m_str08.assign(str08, 0, std::string::npos);
    log.m_dw24 = dw24;
    log.m_str28.assign(str28, 0, std::string::npos);
    log.m_dw44 = dw44;
    log.m_str48.assign(str48, 0, std::string::npos);
    if (!pJob->InitSchedule(log))
    {
        pJob->ReturnToPool();
        return;
    }
    CMainProcess* pMain = GetSingleton_CMainProcess();
    CTask* pTask = pMain->m_apOverlapTask[6];
    if (pTask)
        pMain->PostJobToTask(pJob, pTask);
    else
        pJob->ReturnToPool();
}

// ---------------------------------------------------------------------------------------------
// Char logs

void CLogBuilder::LogChar(const char* pszDesc, CGObjPC* pPC, BYTE byOperation, DWORD dw10,
                          DWORD dw14)
{
    if (!pPC)
        return;
    _LogChar log;
    log.m_dwCharID = GObjPC_GetCharID(pPC);
    log.m_by0C = byOperation;
    log.m_dw10 = dw10;
    log.m_dw14 = dw14;
    FillCharLog(&log, pszDesc, pPC);
    PostCharLog(&log);
}

void CLogBuilder::LogCharByID(const char* pszDesc, DWORD dwCharID, BYTE byOperation, DWORD dw10,
                              DWORD dw14)
{
    if (!dwCharID)
        return;
    _LogChar log;
    log.m_by0C = byOperation;
    log.m_dw10 = dw10;
    log.m_dwCharID = dwCharID;
    log.m_dw14 = dw14;
    FillCharLog(&log, pszDesc, NULL);
    PostCharLog(&log);
}

// ---------------------------------------------------------------------------------------------
// Char log details: the text (+34) and the position of the player (+18) by operation. Without
// a text of its own the record takes the description. +10 / +14 are object IDs, pointers or
// values depending on the operation.

namespace
{

// The job, murder state and free battle team names of a character, as the kill logs print
// them.
struct LOG_CHAR_TEXTS
{
    std::string strJob;
    std::string strMurder;
    std::string strTeam;

    void Fill(CGObjChar* pChar)
    {
        CLogBuilder::GetJobName(pChar, &strJob);
        CLogBuilder::GetMurderStateName(GObjChar_GetMurderState(pChar), &strMurder);
        CLogBuilder::GetFreeBattleTeamName((CGObjPC*)pChar, &strTeam);
    }
};

// The "[My: ...] [His(name): ...]" text of a fight between two players.
HRESULT FormatPlayerVsPlayer(char* pszText, CGObjChar* pMine, CGObjChar* pHis)
{
    LOG_CHAR_TEXTS mine;
    LOG_CHAR_TEXTS his;
    mine.Fill(pMine);
    his.Fill(pHis);
    return StringCchPrintfA(pszText, 0x400, "[My: %s, %s, %s] [His(%s): %s, %s, %s]",
                            mine.strJob.c_str(), mine.strMurder.c_str(), mine.strTeam.c_str(),
                            GObj_GetName((CGObj*)pHis), his.strJob.c_str(),
                            his.strMurder.c_str(), his.strTeam.c_str());
}

} // namespace

void CLogBuilder::FillCharLog(_LogChar* pLog, const char* pszDesc, CGObjPC* pPC)
{
    CGObjChar* pChar = (CGObjChar*)pPC;
    char szText[0x400];
    szText[0] = 0;
    switch (pLog->m_by0C)
    {
    case 9:
        if (StringCchPrintfA(szText, sizeof(szText), "%I64d",
                             GObjPC_GetRecord(pPC)->RemainGold) != S_OK)
            BSAssertFail();
        pLog->m_str34 = szText;
        FormatPosition(&pLog->m_str18, (CGObj*)pPC);
        break;
    case 11:
        if (StringCchPrintfA(szText, sizeof(szText), "%I64d",
                             GObjPC_GetRecord(pPC)->RemainGold) != S_OK)
            BSAssertFail();
        pLog->m_str34 = szText;
        break;
    case 19:
    {
        // +10 is the other player itself.
        CGObjChar* pOther = (CGObjChar*)pLog->m_dw10;
        if (!pOther || !GObjChar_IsPC(pOther))
        {
            BSAssertFail();
            return;
        }
        if (pLog->m_dw14 == 5)
        {
            std::string strMyGuild("unknown guild");
            std::string strHisGuild("unknown guild");
            GObjChar_GetGuildName(pChar, &strMyGuild);
            GObjChar_GetGuildName(pOther, &strHisGuild);
            if (StringCchPrintfA(szText, sizeof(szText), "[%s vs %s(victim: %s)]",
                                 strMyGuild.c_str(), strHisGuild.c_str(),
                                 GObj_GetName((CGObj*)pOther)) != S_OK)
                BSAssertFail();
        }
        else
        {
            if (FormatPlayerVsPlayer(szText, pChar, pOther) != S_OK)
                BSAssertFail();
        }
        FormatPosition(&pLog->m_str18, (CGObj*)pPC);
        pLog->m_str34 = szText;
        break;
    }
    case 20:
    case 101:
    {
        CGObjChar* pObj = Game_FindObjectByID(pLog->m_dw10);
        if (!pObj || !GObj_IsChar((CGObj*)pObj))
        {
            pLog->m_str34 = "By Unknown Object";
        }
        else if (GObjChar_IsPC(pObj))
        {
            if (FormatPlayerVsPlayer(szText, pChar, pObj) != S_OK)
                BSAssertFail();
            pLog->m_str34 = szText;
        }
        else if (GObj_Slot15((CGObj*)pObj) != 1)
        {
            LOG_CHAR_TEXTS mine;
            mine.Fill(pChar);
            if (StringCchPrintfA(szText, sizeof(szText), "[My: %s, %s, %s] vs [Monster: %s]",
                                 mine.strJob.c_str(), mine.strMurder.c_str(),
                                 mine.strTeam.c_str(), GObj_GetName((CGObj*)pObj)) != S_OK)
                BSAssertFail();
            pLog->m_str34 = szText;
        }
        else
        {
            std::string strName("Unknown");
            std::string strGuild("Unknown");
            CGObjChar* pOwner = GObjCOS_GetOwner((CGObj*)pObj);
            if (pOwner)
            {
                strName = GObj_GetName((CGObj*)pOwner);
                GObjChar_GetGuildName(pOwner, &strGuild);
            }
            // BUG(GS-300): asserts when the text was written, not when it failed.
            if (StringCchPrintfA(szText, sizeof(szText), "[His(%s) guild:[%s]", strName.c_str(),
                                 strGuild.c_str()) == S_OK)
                BSAssertFail();
            pLog->m_str34 = szText;
        }
        FormatPosition(&pLog->m_str18, (CGObj*)pPC);
        break;
    }
    case 21:
        if (pLog->m_dw10 == 3 && pLog->m_dw14)
        {
            pLog->m_str34 = "Unknown(^^;)";
            CGObjChar* pObj = Game_FindObjectByID(pLog->m_dw14);
            if (pObj)
                pLog->m_str34 = GObj_GetName((CGObj*)pObj);
        }
        break;
    case 60:
    case 103:
    case 61:
    case 104:
        if (pszDesc && lstrlenA(pszDesc) > 0)
            pLog->m_str34 = pszDesc;
        else
            BSAssertFail();
        break;
    case 67:
    case 107:
        if (pszDesc && lstrlenA(pszDesc) > 0)
        {
            pLog->m_str34 = pszDesc;
        }
        else
        {
            pLog->m_str34 = "unknown";
            BSAssertFail();
        }
        break;
    case 73:
    {
        std::string strGuild;
        GObjChar_GetGuildName(pChar, &strGuild);
        if (StringCchPrintfA(szText, sizeof(szText), "Invested %d SP to guild [%s]",
                             pLog->m_dw10, strGuild.c_str()) != S_OK)
            BSAssertFail();
        pLog->m_str34 = szText;
        break;
    }
    case 75:
    {
        const CInstanceGuildWar* pWar = (const CInstanceGuildWar*)pLog->m_dw10;
        if (!pWar)
        {
            BSAssertFail();
            return;
        }
        if (StringCchPrintfA(szText, sizeof(szText),
                             "GuildWar Guild[%d,%d] Due[%d-%d-%d %d:%d:%d] Lodged[%d] VPoint[%d]",
                             pWar->Guild[0], pWar->Guild[1], (int)pWar->WarEndTime.year,
                             pWar->WarEndTime.month, pWar->WarEndTime.day,
                             pWar->WarEndTime.hour, pWar->WarEndTime.minute,
                             pWar->WarEndTime.second, pWar->LodgedGold,
                             g_adwGuildWarVictoryPoint[pWar->VictoryPointIndex]) != S_OK)
            BSAssertFail();
        pLog->m_str34 = szText;
        break;
    }
    case 76:
    {
        const CInstanceGuildWar* pWar = (const CInstanceGuildWar*)pLog->m_dw10;
        if (!pWar)
        {
            BSAssertFail();
            return;
        }
        if (StringCchPrintfA(szText, sizeof(szText), "GuildWar Guild[%d,%d] Surrendered Guild[%d]",
                             pWar->Guild[0], pWar->Guild[1], pLog->m_dw14) != S_OK)
            BSAssertFail();
        pLog->m_str34 = szText;
        break;
    }
    case 77:
    {
        // +14 is the name of the winner.
        const CInstanceGuildWar* pWar = (const CInstanceGuildWar*)pLog->m_dw10;
        if (!pWar)
        {
            BSAssertFail();
            return;
        }
        HRESULT hr;
        if (pLog->m_dw14)
        {
            hr = StringCchPrintfA(szText, sizeof(szText), "GuildWar Guild[%d,%d] Winner[%s]",
                                  pWar->Guild[0], pWar->Guild[1], (const char*)pLog->m_dw14);
        }
        else
        {
            BSAssertFail();
            hr = StringCchPrintfA(szText, sizeof(szText), "GuildWar Guild[%d,%d] Winner[Unknown]",
                                  pWar->Guild[0], pWar->Guild[1]);
        }
        if (hr != S_OK)
            BSAssertFail();
        pLog->m_str34 = szText;
        break;
    }
    case 80:
        pLog->m_str34 = pszDesc;
        break;
    case 82:
        StringCchPrintfA(szText, sizeof(szText), "Mercenary Count[%d]", pLog->m_dw14);
        pLog->m_str34 = szText;
        break;
    case 85:
        pLog->m_str34 = pszDesc;
        break;
    case 93:
    case 94:
    case 95:
        if (!pszDesc)
            BSAssertFail();
        pLog->m_str34 = pszDesc;
        break;
    case 96:
        if (StringCchPrintfA(szText, sizeof(szText), "Trijob Reward Received: %u gold",
                             pLog->m_dw10) != S_OK)
            BSAssertFail();
        pLog->m_str34 = szText;
        break;
    case 97:
        if (StringCchPrintfA(szText, sizeof(szText),
                             "Trader Contributed to hunter guild: %u gold", pLog->m_dw10) != S_OK)
            BSAssertFail();
        pLog->m_str34 = szText;
        break;
    case 100:
        FormatPosition(&pLog->m_str18, (CGObj*)pPC);
        break;
    case 106:
    {
        char szCamp[0x400];
        memset(szCamp, 0, sizeof(szCamp));
        if (StringCchPrintfA(szCamp, sizeof(szCamp), "CampID : %d", pLog->m_dw10) != S_OK)
            BSAssertFail();
        pLog->m_str34 = szCamp;
        break;
    }
    case 210:
    case 214:
    case 216:
    case 217:
    case 218:
    case 219:
        // The (empty) text buffer; the description follows below.
        if (pszDesc && lstrlenA(pszDesc) > 0)
            pLog->m_str34 = szText;
        break;
    case 211:
    case 212:
        if (pszDesc && lstrlenA(pszDesc))
            StringCchPrintfA(szText, sizeof(szText), "%s,%d", pszDesc, pLog->m_dw10);
        else
            StringCchPrintfA(szText, sizeof(szText), "##Nonamed##,%d", pLog->m_dw10);
        pLog->m_str34 = szText;
        break;
    case 215:
    {
        // A pet (+14, the object) was killed by the object +10; both values are cleared.
        CGObjChar* pPet = (CGObjChar*)pLog->m_dw14;
        CGObjChar* pKiller = Game_FindObjectByID(pLog->m_dw10);
        pLog->m_dw14 = 0;
        pLog->m_dw10 = 0;
        if (!pPet || GObjChar_Slot271(pPet) == 1)
            return;
        if (!GObjChar_GetSlot270(pPet))
        {
            LogPrintf(0x2000000, "who are you ? -_-+");
            return;
        }
        if (!GObjCOS_GetHGP((CGObj*)pPet))
        {
            StringCchPrintfA(szText, sizeof(szText), "Starvation");
        }
        else if (!pKiller || !GObj_IsChar((CGObj*)pKiller))
        {
            StringCchPrintfA(szText, sizeof(szText), "By Unknown Obj[HP: %d, HGP: %d]",
                             GObjChar_GetHP(pPet), (int)GObjCOS_GetHGP((CGObj*)pPet));
        }
        else
        {
            LOG_CHAR_TEXTS mine;
            LOG_CHAR_TEXTS his;
            if (GObjChar_IsPC(pKiller))
            {
                mine.Fill(pChar);
                his.Fill(pKiller);
                StringCchPrintfA(szText, sizeof(szText), "%s,%s,%s,%s vs %s(PC),%s,%s,%s",
                                 mine.strJob.c_str(), mine.strMurder.c_str(),
                                 mine.strTeam.c_str(), GObj_GetName((CGObj*)pPet),
                                 GObj_GetName((CGObj*)pKiller), his.strJob.c_str(),
                                 his.strMurder.c_str(), his.strTeam.c_str());
            }
            else if (GObj_IsCOS((CGObj*)pKiller))
            {
                // A pet of another player: its owner's names.
                CGObjChar* pOwner = GObjCOS_GetOwner((CGObj*)pKiller);
                if (pOwner)
                {
                    mine.Fill(pChar);
                    his.Fill(pOwner);
                    StringCchPrintfA(szText, sizeof(szText), "%s,%s,%s,%s vs %s(PET),%s,%s,%s",
                                     mine.strJob.c_str(), mine.strMurder.c_str(),
                                     mine.strTeam.c_str(), GObj_GetName((CGObj*)pPet),
                                     GObj_GetName((CGObj*)pKiller), his.strJob.c_str(),
                                     his.strMurder.c_str(), his.strTeam.c_str());
                }
            }
            else if (GObjChar_IsMob(pKiller))
            {
                mine.Fill(pChar);
                StringCchPrintfA(szText, sizeof(szText), "%s,%s,%s vs %s", mine.strJob.c_str(),
                                 mine.strMurder.c_str(), mine.strTeam.c_str(),
                                 GObj_GetName((CGObj*)pKiller));
            }
            else
            {
                StringCchPrintfA(szText, sizeof(szText), "By Unknown Obj[RefID: %d]",
                                 GObj_Slot1((CGObj*)pKiller));
            }
        }
        pLog->m_str34 = szText;
        FormatPosition(&pLog->m_str18, (CGObj*)pPC);
        break;
    }
    case 235:
    case 236:
    {
        // +10 is the fortress ID; the description is the item name.
        RefSiegeFortress* pFortress = GameReferenceData_FindSiegeFortress(
            GetSingleton_CGameReferenceData(), (int)pLog->m_dw10);
        if (!pFortress)
        {
            BSAssertFail();
            if (pLog->m_by0C == 235)
                LogPrintf(0x2000001, "[LOG_CHAREVENT_SIEGE_FORTRESS_REWARD_ADD_SUCCESS_ITEM] Not "
                          "found SiegeFortress information!!. FortressID : %d", pLog->m_dw10);
            else
                LogPrintf(0x2000001, "[LOG_CHAREVENT_SIEGE_FORTRESS_REWARD_ADD_FAILED_ITEM] Not "
                          "found SiegeFortress information!!. FortressID : %d", pLog->m_dw10);
            break;
        }
        if (StringCchPrintfA(szText, sizeof(szText), "FortressName : %s, ItemName : %s",
                             pFortress->CodeName128.c_str(), pszDesc) != S_OK)
            BSAssertFail();
        else
            pLog->m_str34 = szText;
        break;
    }
    case 237:
        pLog->m_str34 = szText;
        break;
    case 243:
        if (pszDesc && lstrlenA(pszDesc) > 0)
            pLog->m_str34 = pszDesc;
        else
            BSAssertFail();
        FormatPosition(&pLog->m_str18, (CGObj*)pPC);
        break;
    }
    if (!pLog->m_str34.size() && pszDesc && lstrlenA(pszDesc) > 0)
        pLog->m_str34 = pszDesc;
}

RefSiegeFortress* GameReferenceData_FindSiegeFortress(CGameReferenceData* pRef,
                                                      int nFortressID)
{
    const CReferenceData::RefSiegeFortressVector& vec =
        reinterpret_cast<CReferenceData*>(pRef)->m_vecSiegeFortress;
    for (CReferenceData::RefSiegeFortressVector::const_iterator it = vec.begin();
         it != vec.end(); ++it)
    {
        if ((*it)->FortressID == nFortressID)
            return *it;
    }
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// Item logs: an exception of the detail builder still writes the record with the text
// "could not write by exception" (+44).

void CLogBuilder::LogItem(CGObjChar* pChar, CGObjChar* pOther, BYTE byOperation, BYTE byFrom,
                          BYTE byTo, DWORD dw64, __int64 n68, CGItem* pItem, const char* pszDesc,
                          __int64 n70)
{
    if (!pChar || !GObjChar_IsPC(pChar))
        return;
    _LogItem log;
    log.m_ab1C[1] = byOperation;
    log.m_ab1C[0] = 0xFF;
    log.m_dwCharID = GObjPC_GetCharID((CGObjPC*)pChar);
    log.m_ab1C[2] = byFrom;
    log.m_ab1C[3] = byTo;
    log.m_dw64 = dw64;
    log.m_n68 = n68;
    log.m_dw10 = 0;
    log.m_dw14 = 0;
    log.m_n70 = n70;
    BOOL bFilled;
    try
    {
        bFilled = FillItemLog(pItem, pszDesc, &log, pChar, (CGObj*)pChar, pOther, 0);
    }
    catch (...)
    {
        log.m_str44 = "could not write by exception";
        bFilled = TRUE;
    }
    if (bFilled)
        PostItemLog(&log);
}

void CLogBuilder::LogStorageUpdate(STORAGE_UPDATE* pUpdate)
{
    CGObjPC* pPC = pUpdate->m_pPC;
    CGObjPC* pPC2 = pUpdate->m_pPC2;
    CGObjChar* pOwner = NULL;
    if (pUpdate->m_dw34)
        pOwner = Game_FindObjectByID(pUpdate->m_dw34);
    if (!pPC || !pPC2)
        return;
    BYTE byLogOp;
    BYTE by1C;
    GetStorageLogOperation(&byLogOp, &by1C, pUpdate->m_by01, pUpdate->m_byOperation);
    _LogItem log;
    log.m_ab1C[1] = byLogOp;
    log.m_ab1C[0] = by1C;
    log.m_dwCharID = GObjPC_GetCharID(pPC);
    log.m_ab1C[2] = pUpdate->m_by03;
    log.m_ab1C[3] = pUpdate->m_bySlot;
    log.m_dw64 = (int)(short)pUpdate->m_wCount;
    log.m_n68 = pUpdate->m_List.anValue[0];
    log.m_n70 = *(const __int64*)&pUpdate->m_adw38[4];
    log.m_dw18 = (DWORD)(DWORD_PTR)pUpdate;
    log.m_dw78 = pUpdate->m_by08;
    log.m_dw10 = (DWORD)pUpdate->m_nItemSerial;
    log.m_dw14 = (DWORD)(pUpdate->m_nItemSerial >> 32);
    if (pOwner)
        log.m_dw60 = GObjPC_GetCharID((CGObjPC*)pOwner);
    BOOL bFilled;
    try
    {
        bFilled = FillItemLog((CGItem*)pUpdate->m_adw38[1], (const char*)pUpdate->m_adw38[2],
                              &log, (CGObjChar*)pPC, (CGObj*)pPC2, NULL, pUpdate->m_adw38[3]);
    }
    catch (...)
    {
        log.m_str44 = "could not write by exception";
        bFilled = TRUE;
    }
    if (bFilled)
        PostItemLog(&log);
}

void CLogBuilder::LogOpenMarketGoods(BYTE byOperation, CGObjPC* pPC, openmarket_goods* pGoods)
{
    if (!pPC || !GObjChar_IsPC((CGObjChar*)pPC))
        return;
    _LogItem log;
    log.m_ab1C[1] = byOperation;
    log.m_ab1C[0] = 0xFF;
    log.m_dw0C = pGoods->RefItemID;
    log.m_dw18 = pGoods->PersnalID;
    log.m_dw64 = pGoods->SellCnt;
    log.m_dw20 = (DWORD)pGoods->Price;
    log.m_dw24 = (DWORD)(pGoods->Price >> 32);
    log.m_dw10 = (DWORD)pGoods->Serial64;
    log.m_dw14 = (DWORD)(pGoods->Serial64 >> 32);
    log.m_n70 = pGoods->Deposit;
    DWORD dwCharID;
    switch (byOperation)
    {
    case 0xA3:
        dwCharID = GObjPC_GetCharID(pPC);
        log.m_ab1C[2] = pGoods->m_bySlot;
        break;
    case 0xA4:
    case 0xA6:
    case 0xA7:
        dwCharID = GObjPC_GetCharID(pPC);
        log.m_ab1C[3] = pGoods->m_bySlot;
        break;
    case 0xA5:
        log.m_ab1C[3] = pGoods->m_bySlot;
        dwCharID = pGoods->m_dwSellerCharID;
        break;
    default:
        dwCharID = GObjPC_GetCharID(pPC);
        break;
    }
    log.m_dwCharID = dwCharID;
    BOOL bFilled;
    try
    {
        bFilled = FillOpenMarketLog(&log, pGoods, pPC);
    }
    catch (...)
    {
        log.m_str44 = "could not write by exception";
        bFilled = TRUE;
    }
    if (bFilled)
        PostItemLog(&log);
}

// ---------------------------------------------------------------------------------------------
// Open market goods: the registration time and the goods text (+44, unless it has one) and the
// position of the player (+28). Every text that does not fit asserts and returns FALSE (no log).

BOOL CLogBuilder::FillOpenMarketLog(_LogItem* pLog, openmarket_goods* pGoods, CGObjPC* pPC)
{
    char szText[0x400];
    szText[0] = 0;
    std::string strText;
    switch (pLog->m_ab1C[1])
    {
    case 0xA3:
    case 0xA4:
    case 0xA8:
    {
        int nDays = 0;
        GM_FormatTimestamp(&strText, &pGoods->RegDate);
        if (pGoods->UseCash)
            nDays = GObjPC_4F2B10(pPC);
        if (StringCchPrintfA(szText, sizeof(szText), "(+%d Day),", nDays) != S_OK)
            break;
        strText.append(szText, strlen(szText));
        szText[0] = 0;
        HRESULT hr;
        if (pGoods->m_strC4.size())
            hr = StringCchCopyA(szText, sizeof(szText), pGoods->m_strC4.c_str());
        else
            hr = StringCchPrintfA(szText, sizeof(szText), "%d ea", pGoods->SellCnt);
        if (hr != S_OK)
            break;
        strText += szText;
        szText[0] = 0;
        if (StringCchPrintfA(szText, sizeof(szText), "%s", strText.c_str()) != S_OK)
            break;
        FormatPosition(&pLog->m_str28, (CGObj*)pPC);
        return FinishOpenMarketLog(pLog, szText);
    }
    case 0xA5:
        GM_FormatTimestamp(&strText, &pGoods->RegDate);
        if (StringCchPrintfA(szText, sizeof(szText), ",%s", GObjPC_GetName(pPC)) != S_OK)
            break;
        strText += szText;
        szText[0] = 0;
        if (StringCchPrintfA(szText, sizeof(szText), "%s", strText.c_str()) != S_OK)
            break;
        // No position for this operation.
        return FinishOpenMarketLog(pLog, szText);
    case 0xA6:
    {
        GM_FormatTimestamp(&strText, &pGoods->RegDate);
        if (StringCchPrintfA(szText, sizeof(szText), ",%s,", pGoods->CharName16.c_str()) != S_OK)
            break;
        strText += szText;
        szText[0] = 0;
        CInstancePC* pRecord = GObjPC_GetRecord(pPC);
        if (StringCchPrintfA(szText, sizeof(szText), "%I64d,", pRecord->RemainGold) != S_OK)
            break;
        strText += szText;
        szText[0] = 0;
        HRESULT hr;
        if (pGoods->m_strC4.size())
            hr = StringCchCopyA(szText, sizeof(szText), pGoods->m_strC4.c_str());
        else
            hr = StringCchPrintfA(szText, sizeof(szText), "%d ea", pGoods->SellCnt);
        if (hr != S_OK)
            break;
        strText += szText;
        szText[0] = 0;
        if (StringCchPrintfA(szText, sizeof(szText), "%s", strText.c_str()) != S_OK)
            break;
        FormatPosition(&pLog->m_str28, (CGObj*)pPC);
        return FinishOpenMarketLog(pLog, szText);
    }
    case 0xA7:
    {
        __int64 nTotal = pGoods->Price + (pGoods->Deposit - pGoods->SellFee);
        pLog->m_dw20 = (DWORD)nTotal;
        pLog->m_dw24 = (DWORD)(nTotal >> 32);
        if (StringCchPrintfA(szText, sizeof(szText), "%I64d,%I64d,%I64d", pGoods->Price,
                             pGoods->Deposit, pGoods->SellFee) != S_OK)
            break;
        strText += szText;
        szText[0] = 0;
        if (StringCchPrintfA(szText, sizeof(szText), "%s", strText.c_str()) != S_OK)
            break;
        FormatPosition(&pLog->m_str28, (CGObj*)pPC);
        return FinishOpenMarketLog(pLog, szText);
    }
    default:
        BSAssertFail();
        return FinishOpenMarketLog(pLog, szText);
    }
    BSAssertFail();
    return FALSE;
}

BOOL CLogBuilder::FinishOpenMarketLog(_LogItem* pLog, const char* pszText)
{
    if (lstrlenA(pszText) > 0 && !pLog->m_str44.size())
        pLog->m_str44.assign(pszText, strlen(pszText));
    return TRUE;
}
