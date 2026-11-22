#include "SR_GameServer/SiegeFortressCommon.h"
#include "SR_GameServer/SiegeFortressMgr.h"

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

namespace
{

// The record of the fortress (+0x04; the callers assert it before each read).
inline CInstanceSiegeFortress* AssertedRecord(CInstanceSiegeFortress* pRecord)
{
    if (!pRecord)
        BSAssertFail();
    return pRecord;
}

}  // namespace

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
    CAlliance* pAlliance = pGuildMgr->FindAlliance(pGuild->GetAllianceIDChecked());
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

// sub_5C32D0
CSiegeFortress* CSiegeFortressMgr::FindFortressOfGuild(DWORD dwGuildID)
{
    for (FortressMap::iterator it = m_mapFortress.begin(); it != m_mapFortress.end(); ++it)
    {
        CSiegeFortress* pFortress = it->second;
        CInstanceSiegeFortress* pRecord = pFortress->GetRecord();
        if (!pRecord)
            BSAssertFail();
        BOOL bMatch;
        if (pFortress->GetRecord()->TempGuildID)
        {
            if (!pFortress->GetRecord())
                BSAssertFail();
            bMatch = (DWORD)pFortress->GetRecord()->TempGuildID == dwGuildID;
        }
        else
        {
            if (!pFortress->GetRecord())
                BSAssertFail();
            bMatch = (DWORD)pFortress->GetRecord()->GuildID == dwGuildID;
        }
        if (bMatch)
            return pFortress;
    }
    return NULL;
}
