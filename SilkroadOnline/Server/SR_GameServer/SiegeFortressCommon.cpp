#include "SR_GameServer/SiegeFortressCommon.h"

#include <map>
#include <string>

#include "BSLib/Util/TimeSpan.h"
#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery_Siege.h"             // AQ_Siege
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"          // CGObjPC::GetGuildID
#include "SR_GameServer/Game.h"                // CGame::GetGameServerIDByIndex
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "SR_GameServer/GObjRelationMgr.h"
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GObj.h"                // GObj_Cast
#include "SR_GameServer/GObjPC.h"              // AllocMsgForPeer / SendMsgToPeer
#include "SR_GameServer/GObjSiegeStruct.h"
#include "SR_GameServer/Guild.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/InstanceItem.h"

#include "SR_GameServer/GObjNPCNPC.h"
#include "ServerCommon/RefDataMisc.h"
#include "ServerCommon/RefDataShop.h"
#include "ServerCommon/RefDataTeleport.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/MapFind.h"
#include "SR_GameServer/ServiceCondition.h"

namespace
{

// The record of the fortress (+0x04; the callers assert it before each read).
inline CInstanceSiegeFortress* AssertedRecord(CInstanceSiegeFortress* pRecord)
{
    if (!pRecord)
        BSAssertFail();
    return pRecord;
}

// sub_6BED10 / sub_6BEDB0: upper_bound of the key, one node back (checked decrement), then the
// rows of that node. The ends 0 and ~0 that LoadByItemOptLevelTables inserts keep the node
// valid, so the end branch is not reached with a loaded table.
BOOL RefData_FindItemOptLevelRows(CReferenceData::RefItemOptLevelMap& map, BYTE byOptLevel,
                                  DWORD dwRefItemID,
                                  CReferenceData::RefItemOptLevelVector& vecRow)
{
    unsigned __int64 qwKey = ((unsigned __int64)dwRefItemID << 32) | byOptLevel;
    CReferenceData::RefItemOptLevelMap::iterator it = map.upper_bound(qwKey);
    // BUG(GS-1610): a key without rows takes the rows of the nearest lower key, which can be
    // another option level or another item.
    --it;
    if (it == map.end())
    {
        BSAssertFail();
        return FALSE;
    }
    vecRow = it->second;
    return TRUE;
}

}  // namespace

// sub_61BE20
WORD CServiceConditionMgr::Check(const SC_CONDITION_HEAD* pCond, CGObjPC** ppPC)
{
    ConditionMap::iterator it = m_mapCondition.find(pCond->dwCode);
    if (it == m_mapCondition.end() || !it->second->IsValid(pCond))
    {
        BSAssertFail();
        return 2;
    }
    return it->second->Check(pCond, ppPC);
}

// sub_61CBA0
const char* CSiegeFortress::GetGuildIntroduction()
{
    if (!m_pRecord)
        return NULL;
    return m_pRecord->Introduction.c_str();
}

// sub_61E000
BOOL CSiegeFortress::WriteStructRemainTimes(CMsg* pMsg)
{
    // The components of now are taken once (the _localtime32_s getters of the date-time).
    CDateTime dtCurrent = CDateTime::GetCurrent();
    WORD wYear = (WORD)dtCurrent.GetYear();
    WORD wMonth = (WORD)dtCurrent.GetMonth();
    WORD wDay = (WORD)dtCurrent.GetDay();
    WORD wHour = (WORD)dtCurrent.GetHour();
    WORD wMinute = (WORD)dtCurrent.GetMinute();
    WORD wSecond = (WORD)dtCurrent.GetSecond();

    // The low byte of the map's size (+0x2C).
    BYTE byCount = (BYTE)m_mapStruct.size();
    pMsg->WriteBytes(&byCount, 1);

    for (StructMap::iterator it = m_mapStruct.begin(); it != m_mapStruct.end(); ++it)
    {
        CGObjSiegeStruct* pStruct = it->second;
        if (!pStruct)
            continue;
        DWORD dwValue = pStruct->GetRefEventStructID();
        pMsg->WriteBytes(&dwValue, 4);

        const TIMESTAMP_STRUCT* pMade = pStruct->GetMakeDate();
        CDateTime dtMade(pMade->year, pMade->month, pMade->day, pMade->hour, pMade->minute,
                         pMade->second);
        CDateTime dtNow((short)wYear, wMonth, wDay, wHour, wMinute, wSecond);
        int nMinutes = (dtNow - dtMade).GetTotalMinutes();
        int nRemain = pStruct->GetRefExcept3() - nMinutes;
        dwValue = nRemain <= 0 ? 0 : (DWORD)nRemain;
        pMsg->WriteBytes(&dwValue, 4);
    }
    return TRUE;
}

// sub_62A270
SiegeFortressRequest* CSiegeFortressCommon::FindRequest(DWORD dwGuildID)
{
    RequestMap::iterator it = m_mapRequest.find(dwGuildID);
    if (it == m_mapRequest.end())
        return NULL;
    return it->second;
}

// sub_61D300
BOOL CSiegeFortress::IsAllianceGuild(DWORD dwGuildID)
{
    DWORD dwAllianceID = GetOwnerAllianceID();
    if (!dwAllianceID)
        return FALSE;
    CGuild* pGuild = GetSingleton_CGuildManager()->FindGuild(dwGuildID);
    if (!pGuild)
        return FALSE;
    return pGuild->GetAllianceIDChecked() == dwAllianceID;
}

// sub_61D350: the player is asserted, the record is asserted before each read (and once more
// on the TempGuildID path).
BOOL CSiegeFortress::CheckGuildMember(CGObjPC* pPC, WORD* pwError)
{
    if (!pPC)
        BSAssertFail();
    DWORD dwGuildID;
    if (AssertedRecord(m_pRecord)->TempGuildID)
        dwGuildID = (DWORD)AssertedRecord(m_pRecord)->TempGuildID;
    else
        dwGuildID = (DWORD)AssertedRecord(m_pRecord)->GuildID;
    if (pPC->GetGuildID() != dwGuildID)
    {
        *pwError = 0x7C07;
        return FALSE;
    }
    if (GObj_Cast(pPC)->GetJobState() != 4)
    {
        *pwError = 0x7C06;
        return FALSE;
    }
    return TRUE;
}

// sub_61D980
void CSiegeFortress::WriteHasOpenRequest(CMsg* pMsg)
{
    BYTE byResult = 0;
    if (m_mapRequest.size())
    {
        for (RequestMap::iterator it = m_mapRequest.begin(); it != m_mapRequest.end(); ++it)
        {
            CInstanceSiegeFortressRequest* pRecord = it->second->GetRecord();
            if (!pRecord)
                BSAssertFail();
            if (!pRecord->RequestType)
            {
                byResult = 1;
                break;
            }
        }
    }
    pMsg->WriteBytes(&byResult, 1);
}

// sub_61DA40: the record is asserted before each read (Tax, TaxRatio, FortressID).
void CSiegeFortress::WriteTaxInfo(CMsg* pMsg)
{
    __int64 nTax = AssertedRecord(m_pRecord)->Tax;
    DWORD dwTaxRatio = (WORD)AssertedRecord(m_pRecord)->TaxRatio;
    DWORD dwFortressID = (DWORD)AssertedRecord(m_pRecord)->FortressID;
    pMsg->WriteBytes(&dwFortressID, 4);
    pMsg->WriteBytes(&dwTaxRatio, 2);
    pMsg->WriteBytes(&nTax, 8);
}

// sub_61E5A0
BOOL CSiegeFortress::IsOnThisServer()
{
    return *g_pThisServerID == CGame::GetGameServerIDByIndex((BYTE)m_dwServerIndex);
}

// sub_61E970: the record is asserted before the TaxRatio test and before the FortressID read.
void CSiegeFortress::SetTaxRatio(WORD wTaxRatio)
{
    if (!IsOnThisServer())
        AssertedRecord(m_pRecord)->SetColumn(&InstanceSiegeFortressData::TaxRatio,
                                             (short)wTaxRatio);
    CMsg* pMsg = GameMsg_Alloc(0x385F);
    DWORD dwFortressID = (DWORD)AssertedRecord(m_pRecord)->FortressID;
    BYTE byKind = 7;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&dwFortressID, 4);
    pMsg->WriteBytes(&wTaxRatio, 2);
    GetSingleton_CSiegeFortressMgr()->Broadcast(pMsg);
}

// sub_61FA00. A job that cannot be initialised or posted goes back to its pool (slot 3).
int CSiegeFortress::PostQuery7()
{
    AQ_Siege* pJob = AQ_Siege::Alloc();     // sub_456E80
    if (pJob)
    {
        if (pJob->Init(this, NULL, QUERY_SIEGE_7, (DWORD)AssertedRecord(m_pRecord)->FortressID, 0,
                       0))
        {
            CMainProcess* pMain = GetSingleton_CMainProcess();
            if (pMain->PostJobToTask(pJob, pMain->m_apOverlapTask[1]))
                return 1;
        }
        pJob->ReturnToPool();
    }
    BSAssertFail();
    return 0;
}

// sub_62A740
CSiegeFortressCommon* CSiegeFortressCommon::SetDword0C()
{
    m_dw0C = 1;
    return this;
}

// sub_62A750
CGObjSiegeStruct* CSiegeFortressCommon::FindStructType1()
{
    for (StructMap::iterator it = m_mapStruct.begin(); it != m_mapStruct.end(); ++it)
    {
        CGObjSiegeStruct* pStruct = it->second;
        if (pStruct->IsSiegeStructType1())
            return pStruct;
    }
    return NULL;
}

// sub_6BED10
BOOL CReferenceData::FindItemOptLevelRows128(BYTE byOptLevel, DWORD dwRefItemID,
                                             RefItemOptLevelVector& vecRow)
{
    return RefData_FindItemOptLevelRows(m_mapItemOptLevel128, byOptLevel, dwRefItemID, vecRow);
}

// sub_6BEDB0
BOOL CReferenceData::FindItemOptLevelRows134(BYTE byOptLevel, DWORD dwRefItemID,
                                             RefItemOptLevelVector& vecRow)
{
    return RefData_FindItemOptLevelRows(m_mapItemOptLevel134, byOptLevel, dwRefItemID, vecRow);
}

// 0x620F30
RefSiegeFortressBattleRank* CReferenceData::GetSiegeFortressBattleRank(BYTE byRank)
{
    if (byRank == 0)
        return NULL;
    return m_vecSiegeFortressBattleRank.at(byRank - 1);
}
