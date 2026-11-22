#include "GameServer/Transaction.h"

#include "BSNet/IBSNet.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ReferenceData.h"
#include "GameServer/AQItemXChanger.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GObjExtern.h"
#include "GameServer/GObjPC.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/OverlappedJobMgr.h"
#include "GameServer/TradeMgr.h"

namespace
{

// The vf08 of the jobs: the class name and the query type.
void DumpQueryType(const char* pszFormat, BYTE byQueryType)
{
    LogPrintf(0x2000000, pszFormat, byQueryType);
}

// The head of a request to the shard manager: the opcode, the query type and the owner ID.
CMsg* NewShardRequest(const trs_wait_response* pJob, WORD wOpcode)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(wOpcode);
    pMsg->WriteBytes(&pJob->m_byQueryType, 1);
    pMsg->WriteBytes(&pJob->m_dwOwnerID, 4);
    return pMsg;
}

void WriteDWORD(CMsg* pMsg, const DWORD& dwValue)
{
    pMsg->WriteBytes(&dwValue, 4);
}

void WriteBYTE(CMsg* pMsg, DWORD dwValue)
{
    BYTE byValue = (BYTE)dwValue;
    pMsg->WriteBytes(&byValue, 1);
}

// The player of the JID when it is still a player with that JID.
CGObjPC* FindLockablePC(DWORD dwJID)
{
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC || !GObjChar_IsPC((CGObjChar*)pPC) || GObjPC_GetJID(pPC) != dwJID)
        return NULL;
    return pPC;
}

// The checked lock / unlock of the jobs: slot 342 of the player of the JID.
void SetPCLock(DWORD dwJID, BYTE byLock)
{
    CGObjPC* pPC = FindLockablePC(dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, byLock);
}

// The lock of the party job: the player is asserted, then called.
void SetPCLockAsserted(CGObjPC* pPC, BYTE byLock)
{
    if (!pPC)
        BSAssertFail();
    GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, byLock);
}

// The counted unlock of the guild and training camp jobs (the requester): unlocked while the
// lock count of the player is positive, logged otherwise.
void UnlockCounted(const trs_wait_response* pJob, DWORD dwJID, const char* pszFormat)
{
    CGObjPC* pPC = FindLockablePC(dwJID);
    if (!pPC)
        return;
    if (pPC->m_nLockCount > 0)
    {
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 0);
        return;
    }
    BOOL bRegistered =
        GetSingleton_COverlappedJobMgr()->Find(pJob->m_dwOwnerID, 0) != NULL;
    // BUG(GS-310): the lock count is printed as the query type and the query type as the count.
    LogPrintf(0x2000000, pszFormat, pPC->m_nLockCount, pJob->m_byQueryType,
              bRegistered);
}

}   // namespace

// ---------------------------------------------------------------------------------------------
// transaction

transaction::transaction(DWORD dwOwnerID, WORD wOpcode)
{
    m_fTimeout = 30.0f;
    m_fElapsed = 0.0f;
    m_wOpcode = wOpcode;
    m_dwOwnerID = dwOwnerID;
}

transaction::~transaction()
{
}

void transaction::OnTimeout()
{
    CGObjChar* pOwner = GetOwner();
    if (pOwner && GObjChar_IsPC(pOwner) && GObjChar_GetObjectID(pOwner) == m_dwOwnerID)
    {
        LogPrintf(0x1000000, "DISCONNECT FROM transaction::OnTimeout() ");
        GObjPC_Disconnect((CGObjPC*)pOwner, 4);
    }
}

void transaction::OnFailure(WORD /*wError*/)
{
    CGObjChar* pOwner = GetOwner();
    if (pOwner)
        GObjPC_SendError((CGObjPC*)pOwner, m_wOpcode, 0x1811);
}

CGObjChar* transaction::GetOwner()
{
    return Game_FindObjectByID(m_dwOwnerID);
}

void transaction::Dump()
{
    LogPrintf(0x2000000, "unknown");
}

// ---------------------------------------------------------------------------------------------
// trs_wait_response

trs_wait_response::trs_wait_response(DWORD dwOwnerID, WORD wOpcode)
    : transaction(dwOwnerID, wOpcode)
{
    m_fTimeout = 30.0f;
    m_dwSubjectID = 0;
    m_dwRequester = 0;
    m_dwTarget = 0;
    m_byQueryType = 0xFF;
    m_dwParam3 = 0;
    m_dwParam2 = 0;
    m_dwParam1 = 0;
    m_GuildJob.m_b00 = 0;
    m_GuildJob.m_b01 = 0;
    m_GuildJob.m_dw04 = 0;
    m_GuildJob.m_dw08 = 0;
}

void trs_wait_response::Fail(WORD wError)
{
    switch (m_byQueryType)
    {
    case 1:
        GetSingleton_CTradeMgr()->CloseTradeSession(0, m_dwSubjectID, wError);
        break;
    case 2:
    case 3:
        PartyManager_OnTrsFailed(GetSingleton_CPartyManager(), this, wError);
        break;
    case 4:
    case 7:
    case 8:
        break;
    case 5:
    case 6:
    case 10:
        GuildManager_OnTrsFailed(GetSingleton_CGuildManager(), this, wError);
        break;
    case 9:
        // BUG(GS-311): the error is cut to its low byte (0x680E of the timeout becomes 0x0E).
        TrainingCampManager_OnTrsFailed(GetSingleton_CTrainingCampManager(), this,
                                        (WORD)(BYTE)wError);
        break;
    default:
        BSAssertFail();
        break;
    }
}

void trs_wait_response::OnTimeout()
{
    switch (m_byQueryType)
    {
    case 1:
        Fail(0x1826);
        break;
    case 2:
    case 3:
        Fail(0x2C10);
        break;
    case 4:
    case 7:
    case 8:
        break;
    case 5:
    case 6:
    case 10:
        Fail(0x4C10);
        break;
    case 9:
        Fail(0x680E);
        break;
    default:
        BSAssertFail();
        break;
    }
}

void trs_wait_response::OnFailure(WORD wError)
{
    Fail(wError);
}

void trs_wait_response::OnSuccess(CMsg* pMsg)
{
    CGObjChar* pTarget = Game_FindObjectByID(m_dwTarget);
    if (!pTarget)
    {
        switch (m_byQueryType)
        {
        case 1:
            GetSingleton_CTradeMgr()->CloseTradeSession(0, m_dwSubjectID, 0x1820);
            break;
        case 2:
        case 3:
            PartyManager_OnTrsFailed(GetSingleton_CPartyManager(), this, 3);
            break;
        case 4:
        case 8:
            break;
        case 5:
        case 6:
        case 10:
            GuildManager_OnTrsFailed(GetSingleton_CGuildManager(), this, 3);
            break;
        case 7:
            GameWorldMgr_OnTrsFailed(GetSingleton_CGameWorldMgr(), this);
            break;
        case 9:
            TrainingCampManager_OnTrsFailed(GetSingleton_CTrainingCampManager(), this, 3);
            break;
        default:
            BSAssertFail();
            break;
        }
        pMsg->SkipRemaining();
        return;
    }

    BYTE byAnswer = pMsg->ReadForwardOnly<BYTE>();
    switch (m_byQueryType)
    {
    case 1:
        if (GObjChar_GetState(pTarget) != 1)
        {
            GetSingleton_CTradeMgr()->CloseTradeSession(0, m_dwSubjectID, 0x1840);
            return;
        }
        if (byAnswer != 1)
        {
            GetSingleton_CTradeMgr()->CloseTradeSession(0, m_dwSubjectID, 0x1828);
            return;
        }
        if (!m_dwTarget || !m_dwSubjectID)
            BSAssertFail();
        GetSingleton_CTradeMgr()->EstablishTradeSession(m_dwTarget, m_dwSubjectID);
        break;
    case 2:
    case 3:
        PartyManager_OnWaitResponse(GetSingleton_CPartyManager(), this, byAnswer);
        break;
    case 4:
    case 8:
        // The resurrection: the target accepted and is dead.
        if (byAnswer && GObjChar_GetState(pTarget) == 2)
        {
            GetSingleton_CLogBuilder()->LogChar(NULL, (CGObjPC*)pTarget, 0x15, 3,
                                                m_dwRequester);
            GObjChar_ReturnToTown(pTarget, 1);
            if (m_dwParam1)
                GObjChar_OffsetExpPoint(pTarget, 0, m_dwParam1, 0, 0, 0, 0);
            if (m_dwParam2 || m_dwParam3)
                GObjChar_Recover(pTarget, (int)m_dwParam2, (int)m_dwParam3, 8);
            if (m_dwParam4)
            {
                // sub_46C1F0: find in the skill map +0x888 (STL_tree_LowerBound_3 compares the
                // key, an unknown ID gives NULL).
                const CReferenceData::RefSkillMap& skills =
                    reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())
                        ->m_mapSkill;
                CReferenceData::RefSkillMap::const_iterator it = skills.find(m_dwParam4);
                const RefSkill* pSkill = it == skills.end() ? NULL : it->second;
                if (pSkill)
                    pTarget->m_SkillBlock.UseSkill(reinterpret_cast<const CSkillData*>(pSkill), 0, 0);
                else
                    BSAssertFail();
            }
            CTrainingCampCommon* pCamp = static_cast<CGObjPC*>(pTarget)->m_pTrainingCamp;
            if (pCamp && pCamp->IsMemberLeader(GObjPC_GetCharID((CGObjPC*)pTarget)) == 1)
                TrainingCamp_5DD8B0(pCamp);
        }
        break;
    case 5:
    case 6:
    case 10:
        GuildManager_OnWaitResponse(GetSingleton_CGuildManager(), this, byAnswer);
        break;
    case 7:
        GameWorldMgr_OnWaitResponse(GetSingleton_CGameWorldMgr(), this, byAnswer);
        break;
    case 9:
        TrainingCampManager_OnWaitResponse(GetSingleton_CTrainingCampManager(), this, byAnswer);
        break;
    default:
        BSAssertFail();
        break;
    }
}

int trs_wait_response::Request()
{
    CGObjChar* pTarget = Game_FindObjectByID(m_dwTarget);
    if (!pTarget)
        return 0;
    if (m_byQueryType == 0xFF)
        BSAssertFail();
    CMsg* pMsg = GObjPC_AllocClientMsg((CGObjPC*)pTarget, 0x3080);
    pMsg->WriteBytes(&m_byQueryType, 1);
    pMsg->WriteBytes(&m_dwRequester, 4);
    switch (m_byQueryType)
    {
    case 1:
    case 5:
    case 6:
        break;
    case 2:
    case 3:
        WriteBYTE(pMsg, m_dwParam1);
        break;
    case 4:
    case 8:
        if (GObjChar_GetState(pTarget) != 2)
        {
            g_pBSNet->ReleaseMsg(pMsg);
            return 0;
        }
        break;
    case 7:
        ((const sGameWorldCreateParam*)m_dwParam1)->WriteToMsg(pMsg);
        break;
    case 9:
    {
        std::string strName;
        CGObjChar* pRequester = Game_FindObjectByID(m_dwRequester);
        if (pRequester)
            strName = GObjPC_GetName((CGObjPC*)pRequester);
        *pMsg << strName.c_str();
        break;
    }
    case 10:
    {
        std::string strName;
        CGuild* pGuild = GuildManager_FindGuild(GetSingleton_CGuildManager(), m_dwSubjectID);
        if (pGuild)
            Guild_GetName(pGuild, &strName);
        *pMsg << strName.c_str();
        m_GuildJob.Write(pMsg);
        break;
    }
    default:
        BSAssertFail();
        break;
    }
    GObjPC_SendClientMsg((CGObjPC*)pTarget, pMsg);
    return 1;
}

void trs_wait_response::Dump()
{
    DumpQueryType("trs_wait_response [querytype: %d]", m_byQueryType);
}

// ---------------------------------------------------------------------------------------------
// trs_sm_partyjob

trs_sm_partyjob::trs_sm_partyjob(DWORD dwOwnerID)
    : trs_wait_response(dwOwnerID, 0xB866)
{
    m_fTimeout = 30.0f;
}

trs_sm_partyjob::~trs_sm_partyjob()
{
    switch (m_byQueryType)
    {
    case 0:
        if (m_dwParam2)
            delete (sPartyMember*)m_dwParam2;
        if (m_dwParam3)
            delete (sPartyMember*)m_dwParam3;
        break;
    case 2:
    case 10:
    case 11:
    case 12:
    case 13:
        break;
    default:
        BSAssertFail();
        break;
    }
    m_dwParam3 = 0;
    m_dwParam2 = 0;
}

void trs_sm_partyjob::OnTimeout()
{
    PartyManager_OnTrsFailed(GetSingleton_CPartyManager(), this, 0x2C10);
}

void trs_sm_partyjob::OnFailure(WORD wError)
{
    PartyManager_OnTrsFailed(GetSingleton_CPartyManager(), this, wError);
}

void trs_sm_partyjob::OnSuccess(CMsg* pMsg)
{
    switch (m_byQueryType)
    {
    case 0:
        *pMsg >> m_dwSubjectID;
        break;
    case 2:
        break;
    case 10:
        *pMsg >> m_Entry.m_dwID;
        m_dwSubjectID = m_Entry.m_dwID;
        pMsg->SkipRemaining();
        break;
    case 11:
    case 12:
        pMsg->SkipRemaining();
        break;
    case 13:
        m_Msg.Reset(0);
        m_Msg.CopyPayloadFrom(pMsg, 1);
        pMsg->SkipRemaining();
        break;
    default:
        BSAssertFail();
        break;
    }
    if (!m_dwSubjectID)
        BSAssertFail();
    PartyManager_OnJobResult(GetSingleton_CPartyManager(), this);
}

int trs_sm_partyjob::Request()
{
    CMsg* pMsg = NewShardRequest(this, 0x7866);
    switch (m_byQueryType)
    {
    case 0:
        WriteBYTE(pMsg, m_dwParam1);
        if (!m_dwParam2 || !m_dwParam3)
            BSAssertFail();
        if (!m_dwParam2)
            BSAssertFail();
        ((sPartyMember*)m_dwParam2)->m_Info.Write(pMsg, PARTY_MEMBER_ALL);
        ((sPartyMember*)m_dwParam3)->m_Info.Write(pMsg, PARTY_MEMBER_ALL);
        break;
    case 2:
    {
        WriteDWORD(pMsg, m_dwSubjectID);
        if (m_dwParam2 || m_dwParam3)
            BSAssertFail();
        CGObjPC* pPC = Game_FindPCByJID(m_dwTarget);
        if (!pPC)
            BSAssertFail();
        sPartyMember member;
        PartyMember_FillFromPC(&member, pPC);
        member.m_Info.Write(pMsg, PARTY_MEMBER_ALL);
        break;
    }
    case 10:
        WriteDWORD(pMsg, m_dwRequester);
        m_Entry.WriteToMsg(pMsg);
        *pMsg << m_strText.c_str();
        break;
    case 11:
        WriteDWORD(pMsg, m_dwRequester);
        m_Entry.WriteToMsg(pMsg);
        break;
    case 12:
        WriteDWORD(pMsg, m_dwRequester);
        WriteDWORD(pMsg, m_dwSubjectID);
        break;
    case 13:
        WriteDWORD(pMsg, m_dwRequester);
        WriteBYTE(pMsg, m_dwParam1);
        break;
    default:
        BSAssertFail();
        break;
    }
    MainProcess_SendToShardManager(pMsg);
    return 1;
}

void trs_sm_partyjob::Lock()
{
    switch (m_byQueryType)
    {
    case 0:
    {
        CGObjPC* pRequester = Game_FindPCByJID(m_dwRequester);
        CGObjPC* pTarget = Game_FindPCByJID(m_dwTarget);
        if (!pRequester || !pTarget)
            BSAssertFail();
        GObjChar_SetAsyncQueryPending((CGObjChar*)pRequester, 1);
        GObjChar_SetAsyncQueryPending((CGObjChar*)pTarget, 1);
        break;
    }
    case 2:
        SetPCLockAsserted(Game_FindPCByJID(m_dwTarget), 1);
        break;
    case 10:
    case 11:
    case 12:
    case 13:
        SetPCLockAsserted(Game_FindPCByJID(m_dwRequester), 1);
        break;
    default:
        BSAssertFail();
        break;
    }
}

void trs_sm_partyjob::Unlock()
{
    switch (m_byQueryType)
    {
    case 0:
        SetPCLock(m_dwRequester, 0);
        SetPCLock(m_dwTarget, 0);
        break;
    case 2:
        SetPCLock(m_dwTarget, 0);
        break;
    case 10:
    case 11:
    case 12:
    case 13:
        SetPCLock(m_dwRequester, 0);
        break;
    default:
        BSAssertFail();
        break;
    }
}

void trs_sm_partyjob::Dump()
{
    DumpQueryType("trs_sm_partyjob [querytype: %d]", m_byQueryType);
}

// ---------------------------------------------------------------------------------------------
// trs_sm_trainingcampjob

trs_sm_trainingcampjob::trs_sm_trainingcampjob(DWORD dwOwnerID)
    : trs_wait_response(dwOwnerID, 0xBC80)
{
    m_fTimeout = 30.0f;
}

trs_sm_trainingcampjob::~trs_sm_trainingcampjob()
{
    m_dwParam3 = 0;
    m_dwParam2 = 0;
}

void trs_sm_trainingcampjob::OnTimeout()
{
    TrainingCampManager_OnTrsFailed(GetSingleton_CTrainingCampManager(), this, 0x680E);
}

void trs_sm_trainingcampjob::OnFailure(WORD wError)
{
    TrainingCampManager_OnTrsFailed(GetSingleton_CTrainingCampManager(), this, wError);
}

void trs_sm_trainingcampjob::OnSuccess(CMsg* pMsg)
{
    switch (m_byQueryType)
    {
    case 0:
        *pMsg >> m_dwParam2;
        break;
    case 16:
        *pMsg >> m_RegInfo.m_dwID;
        m_dwSubjectID = m_RegInfo.m_dwID;
        pMsg->SkipRemaining();
        break;
    case 17:
    case 18:
        pMsg->SkipRemaining();
        break;
    case 19:
        m_Msg.Reset(0);
        m_Msg.CopyPayloadFrom(pMsg, 1);
        pMsg->SkipRemaining();
        break;
    default:
        break;
    }
    TrainingCampManager_OnJobResult(GetSingleton_CTrainingCampManager(), this);
}

int trs_sm_trainingcampjob::Request()
{
    CMsg* pMsg = NewShardRequest(this, 0x7C80);
    switch (m_byQueryType)
    {
    case 0:
        if (!m_dwParam1)
            BSAssertFail();
        WriteDWORD(pMsg, m_dwRequester);
        WriteDWORD(pMsg, m_dwParam1);
        break;
    case 1:
        WriteDWORD(pMsg, m_dwSubjectID);
        WriteDWORD(pMsg, m_dwParam1);
        break;
    case 2:
        WriteDWORD(pMsg, m_dwSubjectID);
        WriteDWORD(pMsg, m_dwTarget);
        break;
    case 3:
    case 4:
        WriteDWORD(pMsg, m_dwSubjectID);
        WriteDWORD(pMsg, m_dwParam1);
        WriteBYTE(pMsg, m_dwParam2);
        WriteDWORD(pMsg, m_dwParam3);
        break;
    case 7:
        // Two strings of the caller; the pointers are dropped after the request.
        WriteDWORD(pMsg, m_dwSubjectID);
        *pMsg << (const char*)m_dwParam1;
        *pMsg << (const char*)m_dwParam2;
        m_dwParam2 = 0;
        m_dwParam1 = 0;
        break;
    case 16:
    case 17:
        WriteDWORD(pMsg, m_dwRequester);
        m_RegInfo.WriteToMsg(pMsg);
        break;
    case 18:
        WriteDWORD(pMsg, m_dwRequester);
        WriteDWORD(pMsg, m_dwSubjectID);
        break;
    case 19:
        WriteDWORD(pMsg, m_dwRequester);
        WriteBYTE(pMsg, m_dwParam1);
        break;
    default:
        BSAssertFail();
        break;
    }
    MainProcess_SendToShardManager(pMsg);
    return 1;
}

void trs_sm_trainingcampjob::Lock()
{
    switch (m_byQueryType)
    {
    case 0:
    case 1:
    case 3:
    case 4:
    case 7:
    case 16:
    case 17:
    case 18:
    case 19:
        SetPCLock(m_dwRequester, 1);
        break;
    case 2:
        SetPCLock(m_dwTarget, 1);
        break;
    default:
        BSAssertFail();
        break;
    }
}

void trs_sm_trainingcampjob::Unlock()
{
    switch (m_byQueryType)
    {
    case 0:
    case 1:
    case 3:
    case 4:
    case 7:
        UnlockCounted(this, m_dwRequester,
                      "trs_sm_trainingcampjob::Unlock() - QueryType: %d, RefCount: %d, "
                      "Registered: %d");
        break;
    case 2:
        SetPCLock(m_dwTarget, 0);
        break;
    case 16:
    case 17:
    case 18:
    case 19:
        SetPCLock(m_dwRequester, 0);
        break;
    default:
        BSAssertFail();
        break;
    }
}

void trs_sm_trainingcampjob::Dump()
{
    DumpQueryType("trs_sm_trainingcampjob [querytype: %d]", m_byQueryType);
}

// ---------------------------------------------------------------------------------------------
// trs_sm_guildjob

trs_sm_guildjob::trs_sm_guildjob(DWORD dwOwnerID)
    : trs_wait_response(dwOwnerID, 0xB8F7)
{
    m_WarData.m_b00 = 0;
    m_WarData.m_b01 = 0;
    m_WarData.m_dw04 = 0;
    m_WarData.m_dw08 = 0;
    m_fTimeout = 30.0f;
}

trs_sm_guildjob::~trs_sm_guildjob()
{
    m_dwParam3 = 0;
    m_dwParam2 = 0;
}

void trs_sm_guildjob::OnTimeout()
{
    GuildManager_OnTrsFailed(GetSingleton_CGuildManager(), this, 0x4C10);
}

void trs_sm_guildjob::OnFailure(WORD wError)
{
    GuildManager_OnTrsFailed(GetSingleton_CGuildManager(), this, wError);
}

void trs_sm_guildjob::OnSuccess(CMsg* pMsg)
{
    if (m_byQueryType == 0)
        *pMsg >> m_dwParam2;
    else if (m_byQueryType == 43)
        *pMsg >> m_dwParam1;
    GuildManager_OnJobResult(GetSingleton_CGuildManager(), this);
}

int trs_sm_guildjob::Request()
{
    CMsg* pMsg = NewShardRequest(this, 0x78F7);
    switch (m_byQueryType)
    {
    case 0:
        if (m_strName.empty() || !m_dwParam1)
            BSAssertFail();
        WriteDWORD(pMsg, m_dwRequester);
        *pMsg << m_strName.c_str();
        WriteDWORD(pMsg, m_dwParam1);
        break;
    case 1:
    case 16:
    case 19:
    case 30:
        WriteDWORD(pMsg, m_dwSubjectID);
        WriteDWORD(pMsg, m_dwParam1);
        break;
    case 2:
        WriteDWORD(pMsg, m_dwSubjectID);
        WriteDWORD(pMsg, m_dwTarget);
        break;
    case 3:
    case 36:
    case 43:
    case 46:
        WriteDWORD(pMsg, m_dwSubjectID);
        WriteDWORD(pMsg, m_dwParam1);
        WriteBYTE(pMsg, m_dwParam2);
        break;
    case 9:
    case 21:
    case 39:
    case 41:
        WriteDWORD(pMsg, m_dwSubjectID);
        break;
    case 10:
        // Two strings of the caller; the pointers are dropped after the request.
        WriteDWORD(pMsg, m_dwSubjectID);
        *pMsg << (const char*)m_dwParam1;
        *pMsg << (const char*)m_dwParam2;
        m_dwParam2 = 0;
        m_dwParam1 = 0;
        break;
    case 11:
    case 17:
    case 42:
        WriteDWORD(pMsg, m_dwSubjectID);
        WriteDWORD(pMsg, m_dwParam1);
        WriteDWORD(pMsg, m_dwParam2);
        break;
    case 20:
    {
        // The pairs of the vector of the caller (+34), at most 255.
        const GuildJobPairVector* pVec = (const GuildJobPairVector*)m_dwParam1;
        WriteDWORD(pMsg, m_dwSubjectID);
        if (pVec->size() > 0xFF)
            BSAssertFail();
        WriteBYTE(pMsg, (DWORD)pVec->size());
        for (GuildJobPairVector::const_iterator it = pVec->begin(); it != pVec->end(); ++it)
        {
            WriteDWORD(pMsg, it->dw0);
            WriteDWORD(pMsg, it->dw4);
        }
        break;
    }
    case 33:
        WriteDWORD(pMsg, m_dwSubjectID);
        *pMsg << (const char*)m_dwParam1;
        break;
    case 37:
        WriteDWORD(pMsg, m_dwSubjectID);
        WriteDWORD(pMsg, m_dwTarget);
        *pMsg << m_strText.c_str();
        break;
    case 38:
    case 40:
        WriteDWORD(pMsg, m_dwSubjectID);
        pMsg->WriteBytes(m_abData, sizeof(m_abData));
        break;
    case 44:
        WriteDWORD(pMsg, m_dwSubjectID);
        WriteDWORD(pMsg, m_dwParam2);
        break;
    case 50:
        WriteDWORD(pMsg, m_dwParam1);
        WriteDWORD(pMsg, m_dwParam2);
        m_WarData.Write(pMsg);
        break;
    default:
        BSAssertFail();
        break;
    }
    MainProcess_SendToShardManager(pMsg);
    return 1;
}

void trs_sm_guildjob::Lock()
{
    switch (m_byQueryType)
    {
    case 0: case 1: case 3: case 9: case 10: case 11: case 16: case 17: case 19: case 20:
    case 21: case 30: case 33: case 36: case 42: case 43: case 44: case 46:
        // BUG(GS-313): the player of the JID is called without a NULL check.
        GObjChar_SetAsyncQueryPending((CGObjChar*)Game_FindPCByJID(m_dwRequester), 1);
        break;
    case 2:
        GObjChar_SetAsyncQueryPending((CGObjChar*)Game_FindPCByJID(m_dwTarget), 1);
        break;
    case 37: case 38: case 39: case 40: case 41: case 50:
        break;
    default:
        BSAssertFail();
        break;
    }
}

void trs_sm_guildjob::Unlock()
{
    switch (m_byQueryType)
    {
    case 0: case 1: case 3: case 9:
        UnlockCounted(this, m_dwRequester,
                      "trs_sm_guildjob::Unlock() - QueryType: %d, RefCount: %d, Registered: %d");
        break;
    case 2:
        SetPCLock(m_dwTarget, 0);
        break;
    case 10: case 11: case 16: case 17: case 19: case 20: case 21: case 30: case 33: case 36:
    case 42: case 43: case 44: case 46:
        SetPCLock(m_dwRequester, 0);
        break;
    case 37: case 38: case 39: case 40: case 41: case 50:
        break;
    default:
        BSAssertFail();
        break;
    }
}

void trs_sm_guildjob::Dump()
{
    DumpQueryType("trs_sm_guildjob [querytype: %d]", m_byQueryType);
}

// ---------------------------------------------------------------------------------------------
// trs_sm_messengerjob

trs_sm_messengerjob::trs_sm_messengerjob(DWORD dwOwnerID)
    : trs_wait_response(dwOwnerID, 0xBB06)
{
}

trs_sm_messengerjob::~trs_sm_messengerjob()
{
    m_dwParam3 = 0;
    m_dwParam2 = 0;
    m_strTo.clear();
    m_strText.clear();
}

void trs_sm_messengerjob::OnTimeout()
{
    Manager_D6A998_OnTrsFailed(GetSingleton_CMessengerMgr(), this, 0x640A);
}

void trs_sm_messengerjob::OnFailure(WORD wError)
{
    Manager_D6A998_OnTrsFailed(GetSingleton_CMessengerMgr(), this, wError);
}

void trs_sm_messengerjob::OnSuccess(CMsg* pMsg)
{
    Manager_D6A998_OnJobResult(GetSingleton_CMessengerMgr(), this, pMsg);
}

int trs_sm_messengerjob::Request()
{
    CMsg* pMsg = NewShardRequest(this, 0x7B06);
    switch (m_byQueryType)
    {
    case 2:
        WriteDWORD(pMsg, m_dwRequester);
        WriteDWORD(pMsg, m_dwParam1);
        break;
    case 3:
        WriteDWORD(pMsg, m_dwRequester);
        WriteDWORD(pMsg, m_dwParam1);
        *pMsg << m_strTo.c_str();
        *pMsg << m_strText.c_str();
        break;
    case 7:
    {
        BYTE byCount = (BYTE)m_vecName.size();
        WriteDWORD(pMsg, m_dwRequester);
        WriteDWORD(pMsg, m_dwParam1);
        pMsg->WriteBytes(&byCount, 1);
        for (size_t i = 0; i < m_vecName.size(); ++i)
            *pMsg << m_vecName.at(i).c_str();
        *pMsg << m_strText.c_str();
        break;
    }
    default:
        BSAssertFail();
        break;
    }
    MainProcess_SendToShardManager(pMsg);
    return 1;
}

void trs_sm_messengerjob::Lock()
{
    if (m_byQueryType < 2 || (m_byQueryType > 3 && m_byQueryType != 7))
        BSAssertFail();
}

void trs_sm_messengerjob::Unlock()
{
    if (m_byQueryType < 2 || (m_byQueryType > 3 && m_byQueryType != 7))
        BSAssertFail();
}

// ---------------------------------------------------------------------------------------------
// trs_sm_gameworldjob

trs_sm_gameworldjob::trs_sm_gameworldjob(DWORD dwOwnerID)
    : trs_wait_response(dwOwnerID, 0xBC14)
{
}

trs_sm_gameworldjob::~trs_sm_gameworldjob()
{
    m_dwParam3 = 0;
    m_dwParam2 = 0;
}

void trs_sm_gameworldjob::OnTimeout()
{
    GameWorldMgr_OnTrsFailed(GetSingleton_CGameWorldMgr(), this);
}

void trs_sm_gameworldjob::OnFailure(WORD /*wError*/)
{
    GameWorldMgr_OnTrsFailed(GetSingleton_CGameWorldMgr(), this);
}

void trs_sm_gameworldjob::OnSuccess(CMsg* pMsg)
{
    GameWorldMgr_OnJobResult(GetSingleton_CGameWorldMgr(), this, pMsg);
}

int trs_sm_gameworldjob::Request()
{
    CMsg* pMsg = NewShardRequest(this, 0x7C14);
    if (m_byQueryType == 1)
    {
        WORD wWorldID = (WORD)m_dwParam1;
        WriteDWORD(pMsg, m_dwRequester);
        pMsg->WriteBytes(&wWorldID, 2);
        ((const sGameWorldCreateParam*)m_dwParam2)->CopyTo(m_Param);
        m_Param.WriteToMsg(pMsg);
    }
    else
    {
        BSAssertFail();
    }
    MainProcess_SendToShardManager(pMsg);
    return 1;
}

void trs_sm_gameworldjob::Lock()
{
    if (m_byQueryType != 1)
    {
        BSAssertFail();
        return;
    }
    CGObjPC* pPC = Game_FindPCByJID(m_dwRequester);
    if (!pPC)
    {
        BSAssertFail();
        return;
    }
    GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 1);
}

void trs_sm_gameworldjob::Unlock()
{
    if (m_byQueryType != 1)
    {
        BSAssertFail();
        return;
    }
    CGObjPC* pPC = Game_FindPCByJID(m_dwRequester);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 0);
}

void trs_sm_gameworldjob::Dump()
{
    DumpQueryType("trs_sm_gameworldjob [querytype: %d]", m_byQueryType);
}

// ---------------------------------------------------------------------------------------------

CMsg* Transaction_NewMsg7C00(DWORD dwID, WORD wValue)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x7C00);
    pMsg->WriteBytes(&dwID, 4);
    pMsg->WriteBytes(&wValue, 2);
    return pMsg;
}
