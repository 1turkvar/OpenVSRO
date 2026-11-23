#include "SR_GameServer/Vote.h"

#include <vector>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "SR_GameServer/GameServerExtern.h"    // CMainProcess::SendToShardManager
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/MainProcess.h"
#include "BSLib/BSDebug.h"
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "SR_GameServer/Guild.h"               // CGuild::OnVoteNotify (OnVoteValueChanged)

namespace
{

const WORD MSG_VOTE_CANDIDATES_ACK  = 0xB106;
const WORD MSG_SM_VOTE              = 0x7908;

const WORD VOTE_ERROR_NO_VOTE       = 0x5006;
const WORD VOTE_ERROR_NO_CANDIDATE  = 0x5008;

const BYTE SM_VOTE_BALLOT           = 2;

} // namespace

// ---------------------------------------------------------------------------------------------
// CVote

// sub_5E7580
CVoteResult* CVote::FindResult(DWORD dwCharID)
{
    VoteResultMap::iterator it = m_mapResult.find(dwCharID);
    if (it == m_mapResult.end())
        return NULL;
    return it->second;
}

// sub_5E7920
void CVote::AddCandidate(DWORD dwCharID)
{
    m_vecTally.push_back(0);
    m_vecCandidate.push_back(dwCharID);
}

// sub_5E7950
void CVote::Serialize(CByteStream* pStream) const
{
    pStream->Write<DWORD>(m_dwID).Write<BYTE>(m_byKind).Write<DWORD>(m_dw14);
}

// sub_5E7980
void CVote::WriteInfo(CMsg* pMsg) const
{
    pMsg->WriteBytes(&m_dwID, 4);
    pMsg->WriteBytes(&m_byKind, 1);
    pMsg->WriteBytes(&m_dw14, 4);
}

// sub_5E79C0
void CVote::WriteCandidates(CMsg* pMsg) const
{
    pMsg->WriteBytes(&m_dw14, 4);
    BYTE byCount = (BYTE)m_vecCandidate.size();
    pMsg->WriteBytes(&byCount, 1);
    for (BYTE i = 0; i < byCount; ++i)
    {
        pMsg->WriteBytes(&m_vecCandidate.at(i), 4);
        pMsg->WriteBytes(&m_vecTally.at(i), 1);
    }
}

// sub_5E7C80
BOOL CVote::IsCandidate(DWORD dwCharID) const
{
    for (std::vector<DWORD>::const_iterator it = m_vecCandidate.begin();
         it != m_vecCandidate.end(); ++it)
    {
        if (dwCharID == *it)
            return TRUE;
    }
    return FALSE;
}

// sub_5E7FF0
int CVote::SendBallot(DWORD dwCharID, BYTE byChoice)
{
    BYTE byType = SM_VOTE_BALLOT;
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_SM_VOTE);
    pMsg->WriteBytes(&byType, 1);
    pMsg->WriteBytes(&m_dwID, 4);
    pMsg->WriteBytes(&m_byKind, 1);
    pMsg->WriteBytes(&dwCharID, 4);
    pMsg->WriteBytes(&byChoice, 1);
    CMainProcess::SendToShardManager(pMsg);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// CVoteManager

// sub_5E7F00
WORD CVoteManager::SendCandidates(DWORD dwVoteID, CGObjPC* pPC)
{
    CVote* pVote = FindVote(dwVoteID);
    if (!pVote)
        return VOTE_ERROR_NO_VOTE;
    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_VOTE_CANDIDATES_ACK);
    BYTE byResult = 1;
    pMsg->WriteBytes(&byResult, 1);
    pMsg->WriteBytes(&pVote->m_dwID, 4);
    pVote->WriteCandidates(pMsg);
    pPC->SendMsgToPeer(pMsg);
    return 1;
}

// sub_5E7EA0
WORD CVoteManager::Vote(DWORD dwVoteID, DWORD dwCharID, BYTE byChoice)
{
    CVote* pVote = FindVote(dwVoteID);
    if (!pVote)
        return VOTE_ERROR_NO_VOTE;
    if (!pVote->IsCandidate(dwCharID))
        return VOTE_ERROR_NO_CANDIDATE;
    pVote->SendBallot(dwCharID, byChoice);
    return 1;
}

// sub_5E84E0
BOOL CVoteManager::OnVoteValueChanged(CMsg* pMsg)
{
    DWORD dwVoteID;
    DWORD dwValue;
    *pMsg >> dwVoteID;
    *pMsg >> dwValue;
    CVote* pVote = FindVote(dwVoteID);
    if (!pVote)
        return BSAssertFail();
    pVote->m_dw14 = dwValue;
    if (pVote->m_byKind)
        return BSAssertFail();
    CGuild* pGuild = GetSingleton_CGuildManager()->FindGuild(pVote->m_dw10);
    if (!pGuild)
        return BSAssertFail();
    return pGuild->OnVoteNotify(pVote, 5, 0, 0);
}
