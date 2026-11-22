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
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"          // GObjPC_GetGuildID
#include "SR_GameServer/Game.h"                // Game_GetGameServerIDByIndex
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "SR_GameServer/GameNet.h"             // GameMsg_Alloc
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GObj.h"                // GObj_Cast
#include "SR_GameServer/GObjPC.h"              // AllocMsgForPeer / SendMsgToPeer
#include "SR_GameServer/GObjSiegeStruct.h"
#include "ServerCommon/Guild.h"               // Guild_GetAllianceID
#include "SR_GameServer/LogBuilder.h"          // GetSingleton_CLogBuilder
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/MsgStream.h"

namespace
{

// The record of the fortress (+0x04; the callers assert it before each read).
inline CInstanceSiegeFortress* AssertedRecord(CInstanceSiegeFortress* pRecord)
{
    if (!pRecord)
        BSAssertFail();
    return pRecord;
}

} // namespace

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

// sub_62E550
void SiegeQuestAccumulateDamage_Release(sSiegeQuestAccumulateDamage** ppEntry)
{
    sSiegeQuestAccumulateDamage* pEntry = *ppEntry;
    if (!pEntry)
        return;
    if (pEntry->m_bInUse)
    {
        pEntry->m_bInUse = 0;
        pEntry->m_dw04 = 0;
        pEntry->m_dw08 = 0;
        pEntry->m_by0C = 0;
        g_SiegeQuestAccumulateDamagePool.Free(pEntry);
    }
    *ppEntry = NULL;
}

// sub_6353A0: the binary returns the WORD in ax; the upper half of eax is that of the fortress
// pointer (0 without a fortress).
DWORD CSiegeFortressMgr::Sub6353A0(DWORD dwID)
{
    CSiegeFortress* pFortress = FindFortress(dwID);
    if (!pFortress)
        return 0;
    return ((DWORD)(DWORD_PTR)pFortress & 0xFFFF0000) | pFortress->GetWord10();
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
    return Guild_GetAllianceID(pGuild) == dwAllianceID;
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
    if (GObjPC_GetGuildID(pPC) != dwGuildID)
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

// sub_62E540
sSiegeQuestAccumulateDamage* SiegeQuestAccumulateDamage_New()
{
    sSiegeQuestAccumulateDamage* pEntry = g_SiegeQuestAccumulateDamagePool.Alloc();
    pEntry->m_bInUse = 1;
    return pEntry;
}

// sub_62EBE0. The stream asserts and throws when it is full (CByteStream::Write).
void CSiegeFortressMgr::WriteGuildInfo(CMsgStream* pStream, DWORD dwGuildID)
{
    DWORD dwCollected = 0;
    pStream->Write<BYTE>(0);
    pStream->Write<BYTE>((BYTE)m_mapFortress.size());
    for (FortressMap::iterator it = m_mapFortress.begin(); it != m_mapFortress.end(); ++it)
    {
        if (!it->second)
            BSAssertFail();
        it->second->WriteGuildInfo(pStream, dwGuildID, &dwCollected);
    }
    DWORD dwFlags = IsSiegeRunning();
    if (IsRequestPeriod())
        dwFlags |= 2;
    if (IsTaxPeriod())
        dwFlags |= 4;
    pStream->Write<BYTE>((BYTE)dwFlags);
    pStream->Write<DWORD>(dwCollected);
}

// sub_62ED60
int CSiegeFortressMgr::HasStruct(DWORD dwSpotID)
{
    for (FortressMap::iterator it = m_mapFortress.begin(); it != m_mapFortress.end(); ++it)
    {
        if (!it->second)
            BSAssertFail();
        if (it->second->FindStruct(dwSpotID))
            return 1;
    }
    return 0;
}

// sub_62EDF0: the state is tested as a WORD (ax).
int CSiegeFortressMgr::HasActiveStruct(DWORD dwSpotID)
{
    for (FortressMap::iterator it = m_mapFortress.begin(); it != m_mapFortress.end(); ++it)
    {
        if (!it->second)
            BSAssertFail();
        CGObj* pStruct = it->second->FindStruct(dwSpotID);
        if (pStruct && ((CGObjSiegeStruct*)pStruct)->GetState())
            return 1;
    }
    return 0;
}

// sub_62EB50
BOOL CSiegeFortressMgr::IsSiegeRunning()
{
    return GetSingleton_CMainProcess()->GetShardInfo().bSiegeRunning == 1;
}

// sub_62EB80
BOOL CSiegeFortressMgr::IsRequestPeriod()
{
    return GetSingleton_CMainProcess()->GetShardInfo().bRequestPeriod == 1;
}

// sub_62EBB0
BOOL CSiegeFortressMgr::IsTaxPeriod()
{
    return GetSingleton_CMainProcess()->GetShardInfo().bTaxPeriod == 1;
}

// sub_61E5A0
BOOL CSiegeFortress::IsOnThisServer()
{
    return *g_pThisServerID == Game_GetGameServerIDByIndex((BYTE)m_dwServerIndex);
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

// sub_62E1B0 (with sub_63C280, the record's Introduction setter: compare, assign, dirty group 7;
// the copy is passed by value and freed there).
void CSiegeFortress::SetIntroduction(const std::string* pText)
{
    if (m_pRecord)
    {
        std::string strText(*pText, 0, std::string::npos);
        m_pRecord->SetColumn(&InstanceSiegeFortressData::Introduction, strText);
    }
}

// sub_631FE0: IntroductionModificationPermission is the column of the dirty group 10.
void CSiegeFortressMgr::SetIntroductionPermission(DWORD dwID, BYTE byValue)
{
    CSiegeFortress* pFortress = FindFortress(dwID);
    if (!pFortress)
    {
        BSAssertFail();
        return;
    }
    CInstanceSiegeFortress* pRecord = pFortress->GetRecord();
    if (!pRecord)
    {
        BSAssertFail();
        return;
    }
    pRecord->SetColumn(&InstanceSiegeFortressData::IntroductionModificationPermission, byValue);
}

// sub_631FB0
void CSiegeFortressMgr::SetIntroduction(DWORD dwID, const std::string* pText)
{
    CSiegeFortress* pFortress = FindFortress(dwID);
    if (pFortress)
        pFortress->SetIntroduction(pText);
    else
        BSAssertFail();
}

// NoOp_11 (0x62ED40)
void CSiegeFortressMgr::Broadcast(CMsg* pMsg)
{
    GetSingleton_CGameWorldMgr()->Broadcast(pMsg);
}

// sub_632020 (the job of the kind 3, 0xB05E): {3, 1, NPCHired} for a fortress, else {3, 2, WORD
// 3}. The record is asserted. eax: the send's result.
int CSiegeFortressMgr::Sub632020(CGObjPC* pPC, CMsg* pMsg, CGObjChar* /*pNPC*/)
{
    CMsg* pAck = pPC->AllocMsgForPeer(0xB05E);
    BYTE byValue = 3;
    pAck->WriteBytes(&byValue, 1);
    DWORD dwFortressID;
    *pMsg >> dwFortressID;
    CSiegeFortress* pFortress = FindFortress(dwFortressID);
    if (pFortress)
    {
        BYTE byHired = AssertedRecord(pFortress->GetRecord())->NPCHired;
        byValue = 1;
        pAck->WriteBytes(&byValue, 1);
        pAck->WriteBytes(&byHired, 1);
    }
    else
    {
        WORD wError = 3;
        byValue = 2;
        pAck->WriteBytes(&byValue, 1);
        pAck->WriteBytes(&wError, 2);
    }
    return pPC->SendMsgToPeer(pAck);
}

// sub_630E50 (the callers: sub_5F7B50 / sub_5F80B0, CGameWorldMgr, for the worlds of the kind 8)
void CSiegeFortressMgr::CloseDungeon(DWORD dwFortressID)
{
    CSiegeFortress* pFortress = FindFortress(dwFortressID);
    if (!pFortress)
    {
        BSAssertFail();
        return;
    }
    SiegeFortressDungeon& dungeon = pFortress->GetDungeon();
    if (!dungeon.m_by40)
        return;
    dungeon.m_by40 = 0;
    if (pFortress->IsOnThisServer() == TRUE)
    {
        pFortress->PostQuery7();
        dungeon.m_by41 = 0;
        GetSingleton_CLogBuilder()->LogSiegeFortress(dwFortressID, NULL, 13, 0, 0, 0);
    }
    DWORD dwGuildID = (DWORD)AssertedRecord(pFortress->GetRecord())->GuildID;
    CGuild* pGuild = GetSingleton_CGuildManager()->FindGuild(dwGuildID);
    if (!pGuild)
    {
        BSAssertFail();
        LogPrintf(0x2000001, "Close dungeon. Not found Guild[%d]",
                  AssertedRecord(pFortress->GetRecord())->GuildID);
        return;
    }
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    if (!pMsg)
        return;
    pMsg->SetOpcode(0x385F);
    BYTE byKind = 22;
    pMsg->WriteBytes(&byKind, 1);
    CGuildManager* pGuildMgr = GetSingleton_CGuildManager();
    CAlliance* pAlliance = pGuildMgr->FindAlliance(Guild_GetAllianceID(pGuild));
    if (pAlliance)
        pAlliance->BroadcastMsg(pMsg);
    else
        pGuild->BroadcastToLocalMember(pMsg, 0);
}

// sub_6322A0 (the job of the kind 5, 0xB05E). The schedule is the shard information's
// SYSTEMTIME +0x28 (the previous siege begin) and +0x38 (the next one); each WORD goes as its low
// byte.
int CSiegeFortressMgr::Sub6322A0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* /*pNPC*/)
{
    CMsg* pAck = pPC->AllocMsgForPeer(0xB05E);
    BYTE byValue = 5;
    pAck->WriteBytes(&byValue, 1);
    DWORD dwFortressID;
    *pMsg >> dwFortressID;
    CSiegeFortress* pFortress = FindFortress(dwFortressID);
    if (pFortress)
    {
        const sShardInfo& info = GetSingleton_CMainProcess()->GetShardInfo();
        BYTE abySchedule[10];
        abySchedule[0] = (BYTE)info.stPrevSiegeBegin.wMonth;
        abySchedule[1] = (BYTE)info.stPrevSiegeBegin.wDay;
        abySchedule[2] = (BYTE)info.stPrevSiegeBegin.wDayOfWeek;
        abySchedule[3] = (BYTE)info.stPrevSiegeBegin.wHour;
        abySchedule[4] = (BYTE)info.stPrevSiegeBegin.wMinute;
        abySchedule[5] = (BYTE)info.stSiegeBegin.wMonth;
        abySchedule[6] = (BYTE)info.stSiegeBegin.wDay;
        abySchedule[7] = (BYTE)info.stSiegeBegin.wDayOfWeek;
        abySchedule[8] = (BYTE)info.stSiegeBegin.wHour;
        abySchedule[9] = (BYTE)info.stSiegeBegin.wMinute;
        byValue = 1;
        pAck->WriteBytes(&byValue, 1);
        for (int i = 0; i < 10; ++i)
            pAck->WriteBytes(&abySchedule[i], 1);   // one byte per write, like the binary
        pFortress->WriteHasOpenRequest(pAck);
    }
    else
    {
        DWORD dwError = 3;
        byValue = 2;
        pAck->WriteBytes(&byValue, 1);
        pAck->WriteBytes(&dwError, 2);
    }
    return pPC->SendMsgToPeer(pAck);
}
