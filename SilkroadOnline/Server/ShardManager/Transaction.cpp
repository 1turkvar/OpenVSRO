#include "ShardManager/Transaction.h"

#include <algorithm>

#include "BSNet/IBSNet.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ShardManager/ClientManager.h"
#include "ShardManager/ShardMainExtern.h"

extern IBSNet* g_pBSNet;

TRANSACTION_JOB_POOL_IMPLEMENT(trs_mentor_job)
TRANSACTION_JOB_POOL_IMPLEMENT(trs_messenger_job)
TRANSACTION_JOB_POOL_IMPLEMENT(trs_guild_job)
TRANSACTION_JOB_POOL_IMPLEMENT(trs_party_job)
TRANSACTION_JOB_POOL_IMPLEMENT(trs_calluser_job)

CChunkAllocatorST<sSummonPartyMemberData> sSummonPartyMemberData::s_Pool(
    NULL, 0, 500, "sSummonPartyMemberData");

namespace
{

enum
{
    TRS_FRIEND_ADD          = 0x7302,
    TRS_MENTOR_APPLY        = 0x747E,
    TRS_PARTY_MATCH_JOIN    = 0x706D,
    TRS_PARTY_SUMMON        = 0x7D1B,

    TRS_ANSWER_TIMEOUT      = 2,
};

template <class T>
T* Asserted(T* p)
{
    if (!p)
        BSAssertFail();
    return p;
}

void SendAndRelease(DWORD dwSessionID, CMsg* pMsg)
{
    g_pBSNet->SendMsg(dwSessionID, pMsg);
    g_pBSNet->ReleaseMsg(pMsg);
}

// The unread request data of the requester behind the 0x7C00 header.
void AppendUnread(CMsg* pOut, CMsg* pMsg)
{
    WORD wUnread = pMsg->GetUnreadSize();
    if (wUnread)
        pOut->WriteBytes(pMsg->m_pData + pMsg->m_wReadPos, wUnread);
}

} // namespace

void Transaction_LogDoubleRelease(const char* pszName)
{
    LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]", pszName);
    BSAssertFail();
}

// ---------------------------------------------------------------------------------------------
// transaction

transaction::transaction()
{
    m_dwJobID = OverlappedJobMgr_AllocJobID(Asserted(g_pOverlappedJobMgr));
    transaction::Reset();
}

void transaction::Init(DWORD dwRequesterJID, WORD wOpcode, DWORD dwTargetJID, float fTimeout,
                       DWORD dwData1, DWORD dwData2)
{
    m_fTimeout = fTimeout;
    m_dwRequesterJID = dwRequesterJID;
    m_dwTargetJID = dwTargetJID;
    m_wOpcode = wOpcode;
    m_dwData1 = dwData1;
    m_dwData2 = dwData2;
}

void transaction::Reset()
{
    m_fTimeout = 0.0f;
    m_dwRequesterJID = 0;
    m_dwTargetJID = 0;
    m_fElapsed = 0.0f;
    m_wOpcode = 0;
    m_dwData2 = 0;
    m_dwData1 = 0;
    m_vecParticipantJID.clear();
}

void transaction::AddParticipantJID(DWORD dwJID)
{
    if (std::find(m_vecParticipantJID.begin(), m_vecParticipantJID.end(), dwJID)
        == m_vecParticipantJID.end())
        m_vecParticipantJID.push_back(dwJID);
    else
        BSAssertFail();
}

void transaction::RemoveParticipantJID(DWORD dwJID)
{
    std::vector<DWORD>::iterator it =
        std::find(m_vecParticipantJID.begin(), m_vecParticipantJID.end(), dwJID);
    if (it != m_vecParticipantJID.end())
        m_vecParticipantJID.erase(it);
}

BOOL transaction::HasParticipantJID(DWORD dwJID) const
{
    return std::find(m_vecParticipantJID.begin(), m_vecParticipantJID.end(), dwJID)
        != m_vecParticipantJID.end();
}

// ---------------------------------------------------------------------------------------------
// trs_messenger_job

trs_messenger_job::trs_messenger_job()
{
    m_dwTargetSessionID = 0;
}

void trs_messenger_job::OnTimeout()
{
    if (m_wOpcode != TRS_FRIEND_ADD)
    {
        BSAssertFail();
        return;
    }
    MessengerMgr_OnFriendAddAnswer(Asserted(g_pMessengerMgr), m_dwRequesterJID, m_dwTargetJID,
                                   TRS_ANSWER_TIMEOUT);
}

void trs_messenger_job::OnAnswer(CMsg* pMsg, DWORD)
{
    if (m_wOpcode != TRS_FRIEND_ADD)
    {
        BSAssertFail();
        return;
    }
    BYTE byAnswer = pMsg->ReadForwardOnly<BYTE>();
    MessengerMgr_OnFriendAddAnswer(Asserted(g_pMessengerMgr), m_dwRequesterJID, m_dwTargetJID,
                                   byAnswer);
}

bool trs_messenger_job::SendRequest(CMsg* pMsg)
{
    if (pMsg && pMsg->GetUnreadSize())
    {
        Asserted(g_pOverlappedJobMgr);
        CMsg* pOut = Transaction_SendAuthorizeReq_7C00(m_wOpcode, m_dwTargetJID, m_dwJobID,
                                                       m_dwRequesterJID);
        if (!m_dwTargetSessionID)
            BSAssertFail();
        pOut->WriteBytes(pMsg->m_pData + pMsg->m_wReadPos, pMsg->GetUnreadSize());
        SendAndRelease(m_dwTargetSessionID, pOut);
    }
    // The original marks the request read without checking it for NULL.
    pMsg->SkipRemaining();
    return true;
}

bool trs_messenger_job::AddPending(CUser* pUser)
{
    if (!pUser)
        return false;
    if (m_wOpcode != TRS_FRIEND_ADD)
    {
        BSAssertFail();
        return false;
    }
    return pUser->AddPendingJob(m_dwTargetJID, TRS_FRIEND_ADD);
}

void trs_messenger_job::RemovePending()
{
    CUser* pUser = GetSingleton_CClientManager()->FindUserByJID(m_dwRequesterJID);
    if (!pUser)
        return;
    if (m_wOpcode == TRS_FRIEND_ADD)
        pUser->RemovePendingJob(TRS_FRIEND_ADD, m_dwTargetJID);
    else
        BSAssertFail();
}

// ---------------------------------------------------------------------------------------------
// trs_mentor_job

trs_mentor_job::trs_mentor_job()
{
    m_dwTargetSessionID = 0;
}

void trs_mentor_job::ResetJobData()
{
    m_Req.m_dwRegID = 0;
    m_Req.m_dw04 = 0;
    m_Req.m_by08 = 0;
    m_Req.m_byLevel = 0;
    m_Req.m_dw0C = 0;
    m_Req.m_strText.clear();
}

void trs_mentor_job::OnTimeout()
{
    if (m_wOpcode != TRS_MENTOR_APPLY)
    {
        BSAssertFail();
        return;
    }
    TrainingCampManager_ProcessMentorJob(Asserted(g_pTrainingCampManager), this,
                                         TRS_ANSWER_TIMEOUT);
}

void trs_mentor_job::OnAnswer(CMsg* pMsg, DWORD)
{
    if (m_wOpcode != TRS_MENTOR_APPLY)
    {
        BSAssertFail();
        return;
    }
    CUser* pUser = GetSingleton_CClientManager()->FindUserByJID(m_dwTargetJID);
    if (!pUser)
        return;
    BYTE byAnswer = pMsg->ReadForwardOnly<BYTE>();
    TrainingCampManager_ProcessMentorJob(Asserted(g_pTrainingCampManager), this, byAnswer);
}

bool trs_mentor_job::SendRequest(CMsg* pMsg)
{
    if (!m_dwTargetSessionID)
        return true;
    Asserted(g_pOverlappedJobMgr);
    CMsg* pOut = Transaction_SendAuthorizeReq_7C00(m_wOpcode, m_dwTargetJID, m_dwJobID,
                                                   m_dwRequesterJID);
    if (m_wOpcode == TRS_MENTOR_APPLY)
        TrainingCampApplyReq_Write(&m_Req, pOut);
    else if (pMsg)
        AppendUnread(pOut, pMsg);
    if (pMsg)
        pMsg->SkipRemaining();
    if (pOut)
        SendAndRelease(m_dwTargetSessionID, pOut);
    return true;
}

bool trs_mentor_job::AddPending(CUser* pUser)
{
    if (!pUser)
        return false;
    if (m_wOpcode != TRS_MENTOR_APPLY)
    {
        BSAssertFail();
        return false;
    }
    return pUser->AddPendingJob(m_dwTargetJID, TRS_MENTOR_APPLY);
}

void trs_mentor_job::RemovePending()
{
    CUser* pUser = GetSingleton_CClientManager()->FindUserByJID(m_dwRequesterJID);
    if (!pUser)
        return;
    if (m_wOpcode == TRS_MENTOR_APPLY)
        pUser->RemovePendingJob(TRS_MENTOR_APPLY, m_dwTargetJID);
    else
        BSAssertFail();
}

// ---------------------------------------------------------------------------------------------
// sSummonPartyMemberData

sSummonPartyMemberData::sSummonPartyMemberData()
{
    Reset();
}

sSummonPartyMemberData::~sSummonPartyMemberData()
{
    Reset();
}

void sSummonPartyMemberData::Release()
{
    if (!m_bInUse)
    {
        Transaction_LogDoubleRelease("sSummonPartyMemberData");
        return;
    }
    m_bInUse = 0;
    Reset();
    s_Pool.Free(this);
}

void sSummonPartyMemberData::Reset()
{
    m_dwRequesterJID = 0;
    m_dwWorldLayer = 0;
    m_bySent = 0;
    m_byAnswered = 0;
    m_Time = CDateTime::GetCurrent();
    for (std::map<DWORD, sPartySetting*>::iterator it = m_mapAnswer.begin();
         it != m_mapAnswer.end(); ++it)
        delete it->second;
    m_mapAnswer.clear();
}

int sSummonPartyMemberData::AddMember(sPartySetting* pSetting)
{
    if (!pSetting || m_mapAnswer.find(pSetting->m_dw00) != m_mapAnswer.end())
    {
        BSAssertFail();
        return 0;
    }
    m_mapAnswer.insert(std::make_pair(pSetting->m_dw00, pSetting));
    return 1;
}

// ---------------------------------------------------------------------------------------------
// trs_party_job

trs_party_job::trs_party_job()
{
    m_dwTargetSessionID = 0;
}

void trs_party_job::Init(DWORD dwRequesterJID, WORD wOpcode, DWORD dwTargetJID, float fTimeout,
                         DWORD dwData1, DWORD dwData2)
{
    transaction::Init(dwRequesterJID, wOpcode, dwTargetJID, fTimeout, dwData1, dwData2);
    m_Summon.Reset();
    m_Summon.m_dwRequesterJID = dwRequesterJID;
}

void trs_party_job::OnTimeout()
{
    if (m_wOpcode == TRS_PARTY_MATCH_JOIN)
        PartyManager_OnPartyMatchJoinAnswer(Asserted(g_pPartyManager), this, TRS_ANSWER_TIMEOUT);
    else if (m_wOpcode != TRS_PARTY_SUMMON)
        BSAssertFail();
}

// 0x706D: the master's answer (with his member info when he accepts without party). 0x7D1B:
// the answer of a summoned member; when every member answered the requester's game server
// gets 0x7C00 {0xB519, requester, 1, count, the answers}.
void trs_party_job::OnAnswer(CMsg* pMsg, DWORD)
{
    if (m_wOpcode == TRS_PARTY_MATCH_JOIN)
    {
        CUser* pTarget = GetSingleton_CClientManager()->FindUserByJID(m_dwTargetJID);
        if (!pTarget)
            return;
        BYTE byAnswer = pMsg->ReadForwardOnly<BYTE>();
        if (byAnswer == 1 && !pTarget->m_PartyMember.m_dwPartyID)
            m_Master.Read(pMsg);
        PartyManager_OnPartyMatchJoinAnswer(Asserted(g_pPartyManager), this, byAnswer);
        return;
    }
    if (m_wOpcode != TRS_PARTY_SUMMON)
    {
        BSAssertFail();
        return;
    }
    sPartySetting* pSetting = new sPartySetting;
    if (pSetting)
    {
        pSetting->m_dw00 = 0;
        pSetting->m_b04 = 0;
        pSetting->m_b05 = 0;
        pSetting->m_w06 = 0xFFFF;
    }
    if (!pSetting)
    {
        BSAssertFail();
        return;
    }
    pSetting->Read(pMsg);
    if (m_Summon.AddMember(pSetting) == 1)
        ++m_Summon.m_byAnswered;
    if (!m_Summon.m_bySent || m_Summon.m_bySent != m_Summon.m_byAnswered)
        return;
    CUser* pRequester = GetSingleton_CClientManager()->FindUserByJID(m_dwRequesterJID);
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0x7C00);
    WORD wInner = 0xB519;
    BYTE byOne = 1;
    BYTE byCount = (BYTE)m_Summon.m_mapAnswer.size();
    pOut->WriteBytes(&wInner, 2);
    pOut->WriteBytes(&m_dwRequesterJID, 4);
    pOut->WriteBytes(&byOne, 1);
    pOut->WriteBytes(&byCount, 1);
    for (std::map<DWORD, sPartySetting*>::iterator it = m_Summon.m_mapAnswer.begin();
         it != m_Summon.m_mapAnswer.end(); ++it)
    {
        sPartySetting* p = it->second;
        if (!p)
        {
            BSAssertFail();
            continue;
        }
        pOut->WriteBytes(&p->m_dw00, 4);
        pOut->WriteBytes(&p->m_b04, 1);
        pOut->WriteBytes(&p->m_b05, 1);
        pOut->WriteBytes(&p->m_w06, 2);
    }
    // BUG(SM-438): the requester is not checked; a requester who left crashes the process.
    SendAndRelease(pRequester->m_LoginInfo.dwGameServerSession, pOut);
}

// 0x706D: the party info to the master's game server. 0x7D1B: 0x7C00 {opcode, member, job,
// requester, world and layer, BYTE +0x14 of the layer} to every online member.
bool trs_party_job::SendRequest(CMsg* pMsg)
{
    if (m_wOpcode == TRS_PARTY_MATCH_JOIN)
    {
        if (!m_dwTargetSessionID)
            return true;
        Asserted(g_pOverlappedJobMgr);
        CMsg* pOut = Transaction_SendAuthorizeReq_7C00(m_wOpcode, m_dwTargetJID, m_dwJobID,
                                                       m_dwRequesterJID);
        m_Info.Write(pOut);
        if (pMsg)
            pMsg->SkipRemaining();
        if (pOut)
            SendAndRelease(m_dwTargetSessionID, pOut);
        return true;
    }
    if (m_wOpcode != TRS_PARTY_SUMMON)
    {
        BSAssertFail();
        return true;
    }
    for (size_t i = 0; i < m_vecParticipantJID.size(); ++i)
    {
        DWORD dwJID = m_vecParticipantJID.at(i);
        CUser* pUser = GetSingleton_CClientManager()->FindUserByJID(dwJID);
        if (!pUser)
            continue;
        CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
        pOut->SetOpcode(0x7C00);
        WORD wOpcode = m_wOpcode;
        DWORD dwWorldLayer = m_Summon.m_dwWorldLayer;
        BYTE byLayer = 0;
        CGameWorld* pWorld = GameWorldMgr_FindWorld(Asserted(g_pGameWorldMgr),
                                                    LOWORD(dwWorldLayer));
        if (pWorld)
        {
            GameWorldLayer* pLayer = GameWorld_LayerAt(pWorld, HIWORD(dwWorldLayer));
            if (pLayer)
                byLayer = GameWorldLayer_GetByte14(pLayer);
        }
        pOut->WriteBytes(&wOpcode, 2);
        pOut->WriteBytes(&dwJID, 4);
        pOut->WriteBytes(&m_dwJobID, 4);
        pOut->WriteBytes(&m_dwRequesterJID, 4);
        pOut->WriteBytes(&m_Summon.m_dwWorldLayer, 4);
        pOut->WriteBytes(&byLayer, 1);
        SendAndRelease(pUser->m_LoginInfo.dwGameServerSession, pOut);
        ++m_Summon.m_bySent;
    }
    return true;
}

bool trs_party_job::AddPending(CUser* pUser)
{
    if (!pUser)
        return false;
    if (m_wOpcode == TRS_PARTY_MATCH_JOIN)
        return pUser->AddPendingJob(m_dwTargetJID, TRS_PARTY_MATCH_JOIN);
    if (m_wOpcode != TRS_PARTY_SUMMON)
    {
        BSAssertFail();
        return false;
    }
    for (size_t i = 0; i < m_vecParticipantJID.size(); ++i)
        pUser->AddPendingJob(m_vecParticipantJID.at(i), m_wOpcode);
    return true;
}
