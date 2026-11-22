#include "SR_GameServer/SiegeFortressCommon.h"

#include <map>
#include <string>
#include <string.h>
#include <strsafe.h>
#include "ServerCommon/RefDataObj.h"            // RefObjItem
#include "SR_GameServer/EventArg.h"             // CGameWorldMgr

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

// sub_620FE0
RefSiegeDungeonData* CReferenceData::FindSiegeDungeon(DWORD dwFortressID)
{
    RefSiegeDungeonMap::iterator it = m_mapSiegeDungeon.find(dwFortressID);
    if (it == m_mapSiegeDungeon.end())
        return NULL;
    return it->second;
}

// sub_6279D0
RefSiegeBlessBuffData* CReferenceData::FindSiegeBlessBuff(DWORD dwBlessID)
{
    RefSiegeBlessBuffMap::iterator it = m_mapSiegeBlessBuff.find(dwBlessID);
    if (it == m_mapSiegeBlessBuff.end())
        return NULL;
    return it->second;
}

// sub_627780
bool CReferenceData::HasSiegeFortressRewards(int nFortressID)
{
    if (!m_mmapSiegeFortressRewards.size())
        return false;
    return m_mmapSiegeFortressRewards.find(nFortressID) != m_mmapSiegeFortressRewards.end();
}

// ---------------------------------------------------------------------------------------------
// Record getters and column setters (chunk 44)

// sub_61C9D0
BYTE SiegeFortressRequest::GetRequestType()
{
    if (!m_pRecord)
        BSAssertFail();
    return GetRecord()->RequestType;
}

// sub_61CA30
BYTE SiegeFortressItemForge::GetFinished()
{
    if (!m_pRecord)
        BSAssertFail();
    return GetRecord()->Finished;
}

// sub_61CA50
TIMESTAMP_STRUCT* SiegeFortressItemForge::GetFinishDate()
{
    if (!m_pRecord)
        BSAssertFail();
    return &GetRecord()->FinishDate;
}

// sub_627B80
DWORD CSiegeFortressCommon::GetFortressID()
{
    return (DWORD)AssertedRecord(m_pRecord)->FortressID;
}

// sub_61C9F0
DWORD CSiegeFortressCommon::GetGuildID()
{
    return (DWORD)AssertedRecord(m_pRecord)->GuildID;
}

// sub_61CA10
WORD CSiegeFortressCommon::GetTaxRatio()
{
    return (WORD)AssertedRecord(m_pRecord)->TaxRatio;
}

// sub_61CB00
BYTE CSiegeFortressCommon::GetNPCHired()
{
    return AssertedRecord(m_pRecord)->NPCHired;
}

// sub_5C32B0
DWORD CSiegeFortressCommon::GetTempGuildID()
{
    return (DWORD)AssertedRecord(m_pRecord)->TempGuildID;
}

// sub_61CB20
void CSiegeFortressCommon::UpdateTaxRatio(short nTaxRatio)
{
    AssertedRecord(m_pRecord)->SetColumn(&InstanceSiegeFortressData::TaxRatio, nTaxRatio);
}

// sub_61CB60
void CSiegeFortressCommon::UpdateGuildID(DWORD dwGuildID)
{
    AssertedRecord(m_pRecord)->SetColumn(&InstanceSiegeFortressData::GuildID, (int)dwGuildID);
}

// sub_6211E0
void CSiegeFortressCommon::UpdateTempGuildID(DWORD dwTempGuildID)
{
    AssertedRecord(m_pRecord)->SetColumn(&InstanceSiegeFortressData::TempGuildID,
                                         (int)dwTempGuildID);
}

// sub_623240
void CSiegeFortressCommon::UpdateNPCHired(BYTE byNPCHired)
{
    AssertedRecord(m_pRecord)->SetColumn(&InstanceSiegeFortressData::NPCHired, byNPCHired);
}

// sub_6277E0
void CInstanceSiegeFortressStruct::SetMakeDateColumn(TIMESTAMP_STRUCT tsMakeDate)
{
    SetColumn(&InstanceSiegeFortressStructData::MakeDate, tsMakeDate);
}

// sub_627890
void CInstanceSiegeFortressStruct::SetRefObjIDColumn(int nRefObjID)
{
    SetColumn(&InstanceSiegeFortressStructData::RefObjID, nRefObjID);
}

// sub_6278D0
void CInstanceSiegeFortressStruct::SetOwnerGuildIDColumn(int nOwnerGuildID)
{
    SetColumn(&InstanceSiegeFortressStructData::OwnerGuildID, nOwnerGuildID);
}

// sub_627930
void CInstanceSiegeFortressObject::SetOwnerLevelColumn(BYTE byOwnerLevel)
{
    SetColumn(&InstanceSiegeFortressObjectData::OwnerLevel, byOwnerLevel);
}

// sub_627950
void CInstanceSiegeFortressObject::SetRefObjIDColumn(int nRefObjID)
{
    SetColumn(&InstanceSiegeFortressObjectData::RefObjID, nRefObjID);
}

// sub_627970
void CInstanceSiegeFortressObject::SetIDColumn(int nID)
{
    SetColumn(&InstanceSiegeFortressObjectData::ID, nID);
}

// sub_6279B0
void CInstanceSiegeFortressObject::SetFortressIDColumn(int nFortressID)
{
    SetColumn(&InstanceSiegeFortressObjectData::FortressID, nFortressID);
}

// ---------------------------------------------------------------------------------------------
// CSiegeFortress (chunk 44)

// sub_61D280: the record is asserted before each read.
CGuild* CSiegeFortress::GetOwnerGuild()
{
    DWORD dwGuildID;
    if (AssertedRecord(m_pRecord)->TempGuildID)
        dwGuildID = (DWORD)AssertedRecord(m_pRecord)->TempGuildID;
    else
        dwGuildID = (DWORD)AssertedRecord(m_pRecord)->GuildID;
    if (!dwGuildID)
        return NULL;
    return GetSingleton_CGuildManager()->FindGuild(dwGuildID);
}

// sub_61D2E0
DWORD CSiegeFortress::GetOwnerAllianceID()
{
    CGuild* pGuild = GetOwnerGuild();
    if (!pGuild)
        return 0;
    return pGuild->GetAllianceIDChecked();
}

// sub_61E1D0 / sub_61E280: a missing record is asserted twice, then read anyway.
static BOOL SiegeFortress_BuildFinishedCall(CInstanceSiegeFortress* pRecord,
                                            const char* pszFormat, std::string* pstrQuery)
{
    if (!pRecord)
    {
        BSAssertFail();
        if (!pRecord)
            BSAssertFail();
    }
    char szQuery[0xC00];
    if (FAILED(StringCchPrintfA(szQuery, 0xC00, pszFormat, pRecord->FortressID)))
    {
        BSAssertFail();
        return 0;
    }
    pstrQuery->assign(szQuery, strlen(szQuery));
    return 1;
}

// sub_61E1D0
BOOL CSiegeFortress::BuildFinished(std::string* pstrQuery)
{
    return SiegeFortress_BuildFinishedCall(m_pRecord, "{?=CALL _SiegeFortressFinished(%d)}",
                                           pstrQuery);
}

// sub_61E280
BOOL CSiegeFortress::BuildTempFinished(std::string* pstrQuery)
{
    return SiegeFortress_BuildFinishedCall(m_pRecord, "{?=CALL _SiegeFortressTempFinished(%d)}",
                                           pstrQuery);
}

// The world / layer key of the fortress's game world (layer 1); 0xFFFF is asserted and used.
static DWORD SiegeFortress_WorldLayer(WORD wWorldID)
{
    if (wWorldID == 0xFFFF)
        BSAssertFail();
    return MAKELONG(wWorldID, 1);
}

// sub_61D140
BOOL CSiegeFortress::CallWorldSlot33(DWORD dwArg1, DWORD dwArg2)
{
    DWORD dwKey = SiegeFortress_WorldLayer(m_w10);
    return GetSingleton_CGameWorldMgr()->Sub5F8700(dwKey, dwArg1, dwArg2);
}

// sub_61D190
BOOL CSiegeFortress::CallWorldSlot34(DWORD dwArg1, DWORD dwArg2)
{
    DWORD dwKey = SiegeFortress_WorldLayer(m_w10);
    return GetSingleton_CGameWorldMgr()->Sub5F8740(dwKey, dwArg1, dwArg2);
}

// sub_61D1E0
int CSiegeFortress::CallWorldSlot39()
{
    WORD wWorldID = m_w10;
    if (wWorldID == 0xFFFF)
        BSAssertFail();
    return GetSingleton_CGameWorldMgr()->Sub5F8810(wWorldID);
}

// sub_61D230
int CSiegeFortress::CallWorldSlot40()
{
    WORD wWorldID = m_w10;
    if (wWorldID == 0xFFFF)
        BSAssertFail();
    return GetSingleton_CGameWorldMgr()->Sub5F8850(wWorldID);
}

// sub_61F230
int CSiegeFortress::CallWorldSlot10Kind4()
{
    DWORD dwWorldID = m_w10;
    return GetSingleton_CGameWorldMgr()->Sub5F7400(dwWorldID, 4, 0);
}

// sub_61F920
void CSiegeFortress::GiveExpToOwnerGuild(__int64 nMultiplier)
{
    DWORD dwKey = SiegeFortress_WorldLayer(m_w10);
    DWORD dwGuildID = (DWORD)AssertedRecord(m_pRecord)->GuildID;
    GetSingleton_CGameWorldMgr()->GiveExpToGuildMembers(dwKey, dwGuildID, nMultiplier);
}

// sub_61F990
void CSiegeFortress::GiveExpToOwnerAlliance(__int64 nMultiplier)
{
    DWORD dwKey = SiegeFortress_WorldLayer(m_w10);
    CGuild* pGuild = GetOwnerGuild();
    if (!pGuild)
        return;
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    DWORD dwAllianceID = pGuild->GetAllianceIDChecked();
    pMgr->GiveExpToAllianceMembers(dwKey, dwAllianceID, nMultiplier);
}

// sub_6201A0 (flag 0: the tax since the last save above 10000; flag 1: the tax collect).
void CSiegeFortress::Save(BYTE byFlag)
{
    if (byFlag == 0)
    {
        __int64 nDiff = AssertedRecord(m_pRecord)->Tax - m_nTaxIncome;
        if (nDiff >= 0 && nDiff > 10000)
        {
            // BUG(GS-2075): the saved amount moves on even when the statement was not posted.
            if (!PostTaxAccumulate())
                LogPrintf(0x2000001, "Failed Update Accumulated Tax[ACCUMUlATE_TAX]");
            m_nTaxIncome = AssertedRecord(m_pRecord)->Tax;
        }
    }
    else if (byFlag == 1)
    {
        if (!PostTaxAccumulate())
            LogPrintf(0x2000000, "Failed Update Accumulated Tax[COLLECT_TAX]");
        m_nTaxIncome = AssertedRecord(m_pRecord)->Tax;
    }
    else
    {
        BSAssertFail();
    }
}

// The common tail of the posts: AQ_Siege::Init, then the overlap task 1. The posts that log
// (pszInitLog) give the job back without an assert; the others (bAsserting) assert after
// giving it back. PostModifyIntroduction logs a failed Init and asserts a failed post first.
static int SiegeFortress_InitAndPost(AQ_Siege* pJob, CSiegeFortress* pFortress, CGObjPC* pPC,
                                     int nKind, DWORD dwFortressID, __int64 nValue,
                                     const char* pszInitLog, BOOL bAsserting)
{
    if (!pJob->Init(pFortress, pPC, nKind, dwFortressID, nValue, 0))
    {
        if (pszInitLog)
            LogPrintf(0x2000000, pszInitLog);
        pJob->ReturnToPool();
        if (!pszInitLog)
            BSAssertFail();
        return 0;
    }
    CMainProcess* pMain = GetSingleton_CMainProcess();
    if (!pMain->PostJobToTask(pJob, pMain->m_apOverlapTask[1]))
    {
        if (bAsserting && pszInitLog)
            BSAssertFail();
        pJob->ReturnToPool();
        if (bAsserting && !pszInitLog)
            BSAssertFail();
        return 0;
    }
    return 1;
}

// Initialize (0x621220)
int CSiegeFortress::PostTaxRatio(CGObjPC* pPC, short nTaxRatio)
{
    // BUG(GS-2073): the job from the pool is not checked for NULL (also in Initialize_2 .. 5).
    AQ_Siege* pJob = AQ_Siege::Alloc();
    return SiegeFortress_InitAndPost(
        pJob, this, pPC, QUERY_SIEGE_TAX_RATIO, (DWORD)AssertedRecord(m_pRecord)->FortressID,
        (__int64)nTaxRatio, "Initialize(): Failed To Initialize AQ_Siege::QUERY_SIEGE_TAX_RATIO",
        FALSE);
}

// Initialize_2 (0x6212B0)
int CSiegeFortress::PostTaxAccumulate()
{
    AQ_Siege* pJob = AQ_Siege::Alloc();
    __int64 nTax = AssertedRecord(m_pRecord)->Tax;
    return SiegeFortress_InitAndPost(
        pJob, this, NULL, QUERY_SIEGE_TAX_ACCUMULATE,
        (DWORD)AssertedRecord(m_pRecord)->FortressID, nTax,
        "Initialize(): Failed To Initialize AQ_Siege::QUERY_SIEGE_TAX_ACCUMULATE", FALSE);
}

// Initialize_3 (0x621350)
int CSiegeFortress::PostTaxCollect(CGObjPC* pPC, __int64 nOffsetTax)
{
    AQ_Siege* pJob = AQ_Siege::Alloc();
    if (!SiegeFortress_InitAndPost(
            pJob, this, pPC, QUERY_SIEGE_TAX_COLLECT,
            (DWORD)AssertedRecord(m_pRecord)->FortressID, nOffsetTax,
            "Initialize(): Failed To Initialize AQ_Siege::QUERY_SIEGE_TAX_COLLECT", FALSE))
        return 0;
    LogPrintf(0x2000001,
              "Before QUERY_SIEGE_TAX_COLLECT, UpdateTaxCollect:: CurrentTax = %I64d, "
              "OffsetTax = %I64d",
              AssertedRecord(m_pRecord)->Tax, nOffsetTax);
    return 1;
}

// Initialize_4 (0x621420)
int CSiegeFortress::PostHiredNPC(CGObjPC* pPC, BYTE byHired)
{
    AQ_Siege* pJob = AQ_Siege::Alloc();
    return SiegeFortress_InitAndPost(
        pJob, this, pPC, QUERY_SIEGE_HIRED_NPC, (DWORD)AssertedRecord(m_pRecord)->FortressID,
        (__int64)byHired, "Initialize(): Failed To Initialize AQ_Siege::QUERY_SIEGE_HIRED_NPC",
        FALSE);
}

// Initialize_5 (0x6214B0)
int CSiegeFortress::PostTemporalOwner(DWORD dwTempGuildID)
{
    AQ_Siege* pJob = AQ_Siege::Alloc();
    if (!SiegeFortress_InitAndPost(
            pJob, this, NULL, QUERY_SIEGE_TEMPORAL_OWNER,
            (DWORD)AssertedRecord(m_pRecord)->FortressID, (__int64)dwTempGuildID,
            "Initialize(): Failed To Initialize AQ_Siege::QUERY_SIEGE_TEMPORAL_OWNER", FALSE))
        return 0;
    UpdateTempGuildID(dwTempGuildID);
    return 1;
}

// Initialize_6 (0x621550)
int CSiegeFortress::PostModifyIntroduction(CGObjPC* pPC, const std::string* pText)
{
    if (!pText->compare(m_str))
        return 1;
    AQ_Siege* pJob = AQ_Siege::Alloc();
    if (!pJob)
    {
        BSAssertFail();
        return 0;
    }
    // BUG(GS-2074): m_str takes the text before the statement is posted; after a failure the
    // same text is answered with 1 and never saved.
    m_str.assign(*pText, 0, std::string::npos);
    return SiegeFortress_InitAndPost(
        pJob, this, pPC, QUERY_SIEGE_MODIFY_GUILD_INTRODUCTION,
        (DWORD)AssertedRecord(m_pRecord)->FortressID, 0,
        "Initialize(): Failed To Initialize AQ_Siege::QUERY_SIEGE_MODIFY_GUILD_INTRODUCTION",
        TRUE);
}

// sub_621640
int CSiegeFortress::PostQuery6(CGObjPC* pPC, DWORD dwValue)
{
    if (!pPC)
    {
        BSAssertFail();
        return 0;
    }
    AQ_Siege* pJob = AQ_Siege::Alloc();
    if (!pJob)
    {
        BSAssertFail();
        return 0;
    }
    return SiegeFortress_InitAndPost(pJob, this, pPC, QUERY_SIEGE_6,
                                     (DWORD)AssertedRecord(m_pRecord)->FortressID,
                                     (__int64)dwValue, NULL, TRUE);
}

// sub_6216D0
int CSiegeFortress::PostQuery8(CGObjPC* pPC)
{
    if (!pPC)
    {
        BSAssertFail();
        return 0;
    }
    AQ_Siege* pJob = AQ_Siege::Alloc();
    if (!pJob)
    {
        BSAssertFail();
        return 0;
    }
    return SiegeFortress_InitAndPost(pJob, this, pPC, QUERY_SIEGE_8,
                                     (DWORD)AssertedRecord(m_pRecord)->FortressID, 0, NULL,
                                     TRUE);
}

// sub_621750
BYTE CSiegeFortress::PostQuery9()
{
    if (!m_pRecord)
    {
        BSAssertFail();
        return 0;
    }
    if (m_pRecord->CreatedDungeonCount)
        m_pRecord->SetColumn(&InstanceSiegeFortressData::CreatedDungeonCount, (BYTE)0);
    AQ_Siege* pJob = AQ_Siege::Alloc();
    if (!pJob)
    {
        BSAssertFail();
        return 0;
    }
    return (BYTE)SiegeFortress_InitAndPost(pJob, this, NULL, QUERY_SIEGE_9,
                                           (DWORD)AssertedRecord(m_pRecord)->FortressID, 0,
                                           NULL, TRUE);
}

// ---------------------------------------------------------------------------------------------
// AQ_Siege (chunk 44)

// sub_61CF10 (the job of QUERY_SIEGE_ITEM_FORGE_COLLECT, its item forge as the subject).
BOOL AQ_Siege::InsertCollectForgedItemToInventory()
{
    SiegeFortressItemForge* pForge = (SiegeFortressItemForge*)m_pSubject;
    CGObjPC* pPC = GetPlayer();
    if (!pPC)
        return 1;
    if (!pForge->m_pRecord)
        BSAssertFail();
    int nItemRefID = pForge->GetRecord()->ItemRefID;
    const RefObjItem* pRef = (const RefObjItem*)reinterpret_cast<CReferenceData*>(
        GetSingleton_CGameReferenceData())->FindRefObj(nItemRefID);
    if (!pRef)
    {
        BSAssertFail();
        DWORD dwFortressID = m_dwFortressID;
        if (!pForge->m_pRecord)
            BSAssertFail();
        LogPrintf(0x2000001,
                  "Failed to InsertCollectForgedItemToInventory, RefItemID : %d, FortressID : %d",
                  pForge->GetRecord()->ItemRefID, dwFortressID);
        return 0;
    }
    int nData;
    WORD wTypeID = pRef->TypeID;
    if ((wTypeID & 2) == 0 && (wTypeID & 0x1C) == 0x0C && (wTypeID & 0x60) == 0x60)
    {
        if (!pRef->IsWithinMaxStack(m_wValue))
            return 0;
        nData = m_wValue;
    }
    else
    {
        int nMin;
        pRef->GetDurabilityRange(nMin, nData);
    }
    // The binary tests &pPC->m_Inventory for NULL here; its other branch ("..., ObjDBID : %d,
    // RefItemID : %d, FortressID : %d") cannot be reached.
    BYTE bySlot = m_byOut4;
    if (!pForge->m_pRecord)
        BSAssertFail();
    GOBJ_POSITION pos;
    DWORD dwWorldPos = *(DWORD*)GObj_Cast(pPC)->GetWorldID(&pos);
    if (!pPC->m_Inventory.InsertItemWithCreatedItemInDataBase(dwWorldPos, m_nOut2, m_nOut3,
                                                              pForge->GetRecord()->ItemRefID,
                                                              bySlot, nData))
    {
        LogPrintf(0x2000001,
                  "CSiegeFortress succeeded but AsyncQueryCompleted() error occurred "
                  "[AQ_Siege_Type: %d]",
                  15);
        pPC->Disconnect(4);
        return 0;
    }
    return 1;
}
