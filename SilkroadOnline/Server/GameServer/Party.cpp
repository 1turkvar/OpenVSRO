#include "GameServer/Party.h"

#include <algorithm>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "GameServer/GameServerExtern.h"    // Game_FindPCByJID
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Social.h"       // GObjPC_SetParty

namespace
{

const WORD MSG_PARTY_INFO               = 0x3065;
const WORD MSG_PARTY_MATCHING_JOIN_ACK  = 0xB06D;

const BYTE PARTY_INFO_MASK              = 0xFF;
const BYTE PARTY_TYPE_8_MEMBERS         = 0x01;
const BYTE PARTY_TYPE_SHARED            = 0x02;

// The party byte of the state block (GObjPC_SetParty: 2 in a party, else 0; the matching join
// answer clears a 1).
const int PC_STATE_PARTY                = 7;

} // namespace

// ---------------------------------------------------------------------------------------------
// sPartyMember

// sub_5BAD30
sPartyMember::sPartyMember()
{
    m_dw00 = 0;
}

// sub_5BB0B0
BYTE sPartyMember::ReadInfo(CMsg* pMsg)
{
    return m_Info.Read(pMsg);
}

// sub_5BAE20
void sPartyMember::SetParty(CParty* pParty)
{
    m_dw00 = (DWORD)pParty;
    CGObjPC* pPC = Game_FindPCByJID(m_Info.m_dwID);
    if (pPC)
        GObjPC_SetParty(pParty, pPC);
}

// ---------------------------------------------------------------------------------------------
// CParty

// sub_5BB650
CGObjPC* CParty::GetMasterPC()
{
    if (!m_dwMasterJID)
        BSAssertFail();
    return Game_FindPCByJID(m_dwMasterJID);
}

// sub_5BB6D0
void CParty::CallMembersSlot419(DWORD dwArg1, DWORD dwArg2)
{
    PartyMemberList::iterator it = m_listMember.begin();
    while (it != m_listMember.end())
    {
        sPartyMember* pMember = *it;
        if (pMember)
        {
            ++it;
            CGObjPC* pPC = Game_FindPCByJID(pMember->m_Info.m_dwID);
            if (pPC)
                pPC->vf419(dwArg1, dwArg2);
        }
        else
        {
            it = m_listMember.erase(it);
        }
    }
}

// sub_5BC340
DWORD CParty::CountMembers()
{
    DWORD dwSum = 0;
    int nMax = 0;
    for (PartyMemberList::iterator it = m_listMember.begin(); it != m_listMember.end(); ++it)
    {
        int nLevel = (*it)->m_Info.m_bLevel;
        dwSum += nLevel;
        if (nLevel > nMax)
            nMax = (*it)->m_Info.m_bLevel;
    }
    DWORD dwAvg = dwSum / (DWORD)m_listMember.size();
    m_dwMaxLevel = (DWORD)nMax;
    m_dwAvgLevel = dwAvg;
    return dwAvg;
}

// sub_5BC650
void CParty::WriteToMsg(CMsg* pMsg)
{
    BYTE byMask = PARTY_INFO_MASK;
    pMsg->WriteBytes(&byMask, 1);
    if (byMask & 1)
    {
        pMsg->WriteBytes(&m_dwID, 4);
        pMsg->WriteBytes(&m_dwMasterJID, 4);
        pMsg->WriteBytes(&m_byType, 1);
    }
    if (byMask & 2)
    {
        BYTE byCount = (BYTE)m_listMember.size();
        if (byCount > ((m_byType & PARTY_TYPE_8_MEMBERS) ? 8 : 4))
            BSAssertFail();
        pMsg->WriteBytes(&byCount, 1);
        for (PartyMemberList::iterator it = m_listMember.begin(); it != m_listMember.end(); ++it)
            (*it)->m_Info.Write(pMsg, PARTY_INFO_MASK);
    }
}

// sub_5BB930
void CParty::SendInfoTo(CGObjPC* pPC)
{
    if (!pPC)
        return;
    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_PARTY_INFO);
    WriteToMsg(pMsg);
    pPC->SendMsgToPeer(pMsg);
}

// sub_5BBAE0
BOOL CParty::AddMemberShares(CGObjPC* pPC)
{
    if (!pPC)
        return FALSE;
    if (!(m_byType & PARTY_TYPE_8_MEMBERS) || !(m_byType & PARTY_TYPE_SHARED))
        return FALSE;

    for (std::vector<DWORD>::iterator itID = pPC->m_vec21F0.begin();
         itID != pPC->m_vec21F0.end(); ++itID)
    {
        DWORD dwEventID = *itID;
        PartyShareMap::iterator it = m_mapShare.find(dwEventID);
        if (it == m_mapShare.end())
        {
            GOBJ_PARTY_SHARE share;
            share.byKind = (BYTE)pPC->vf423(dwEventID);
            share.byNext = 0;
            share.dw02 = 0;
            share.vecMemberJID.push_back(pPC->GetJID());
            m_mapShare.insert(PartyShareMap::value_type(dwEventID, share));
        }
        else
        {
            std::vector<DWORD>& vecJID = it->second.vecMemberJID;
            if (std::find(vecJID.begin(), vecJID.end(), pPC->GetJID()) == vecJID.end())
                vecJID.push_back(pPC->GetJID());
        }
    }
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// CPartyManager

// sub_5BACD0
CParty* CPartyManager::FindParty(DWORD dwPartyID)
{
    PartyHashMap::iterator it = m_hashParty.find(dwPartyID);
    if (it == m_hashParty.end())
        return NULL;
    return it->second;
}

// sub_5BFAC0
void CPartyManager::OnMatchingJoinAnswer(CMsg* pMsg)
{
    DWORD dwJID;
    BYTE byKind = 0;
    WORD wResult = 0;
    *pMsg >> dwJID;
    *pMsg >> byKind;
    *pMsg >> wResult;

    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (pPC)
    {
        if (byKind == 2 || wResult != 1)
        {
            if (pPC->m_pLifeState[PC_STATE_PARTY] == 1)
                pPC->m_pLifeState[PC_STATE_PARTY] = 0;
        }
        CMsg* pAnswer = pPC->AllocMsgForPeer(MSG_PARTY_MATCHING_JOIN_ACK);
        pAnswer->WriteBytes(&byKind, 1);
        pAnswer->WriteBytes(&wResult, 2);
        pPC->SendMsgToPeer(pAnswer);
    }
    pMsg->SkipRemaining();
}

// sub_5BFD80
void CPartyManager::OnMatchingIDChanged(CMsg* pMsg)
{
    DWORD dwPartyID;
    DWORD dwJID;
    DWORD dwMatchingID;
    *pMsg >> dwPartyID;
    *pMsg >> dwJID;
    *pMsg >> dwMatchingID;
    if (!FindParty(dwPartyID))
        return;
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (pPC && dwMatchingID)
        pPC->m_dwPartyMatchingID = dwMatchingID;
}

// sub_5BDD70
void CParty::GetInfo(PARTY_INFO* pInfo)
{
    pInfo->dwAvgLevel = m_dwAvgLevel;
    pInfo->dwMaxLevel = m_dwMaxLevel;
    pInfo->nMemberCount = (DWORD)m_listMember.size();
    pInfo->byType = m_byType;
    pInfo->dwMasterJID = m_dwMasterJID;
    for (PartyMemberList::iterator it = m_listMember.begin(); it != m_listMember.end(); ++it)
        pInfo->vecMemberID.push_back((*it)->m_Info.m_dwID);
}
