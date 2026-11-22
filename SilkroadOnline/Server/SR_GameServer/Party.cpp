#include "SR_GameServer/Party.h"

#include <math.h>
#include <string.h>
#include <algorithm>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/Formulae.h"            // g_pFormulae
#include "EngineCommon/EngineMath.h"            // Region_GetOffsetXZ
#include "SR_GameServer/GameServerExtern.h"    // Game_FindPCByJID
#include "SR_GameServer/GItemExpendableUse.h"  // GObjPC_4E4D00
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCState.h"         // GObjPC_OffsetTrijobExp
#include "SR_GameServer/GObjPC_Social.h"       // GObjPC_SetParty, Party_IsInShareRange

namespace
{

const WORD MSG_PARTY_INFO               = 0x3065;
const WORD MSG_PARTY_MATCHING_JOIN_ACK  = 0xB06D;

const BYTE PARTY_INFO_MASK              = 0xFF;
const BYTE PARTY_TYPE_8_MEMBERS         = 0x01;     // also the experience share
const BYTE PARTY_TYPE_SHARED            = 0x02;     // the items (and gold) share

// The job states of slot 71 (GetJobState).
const BYTE JOB_TRADER                   = 1;
const BYTE JOB_THIEF                    = 2;
const BYTE JOB_HUNTER                   = 3;

// The OffsetGold reasons of the party shares.
const int GOLD_REASON_TRADE_PROFIT      = 20;
const int GOLD_REASON_HUNTER_PROFIT     = 21;
const int GOLD_REASON_PARTY_SHARE       = 23;

// GetWorldID (slot 5) as the DWORD the binary compares.
inline DWORD WorldOf(CGObjChar* pChar)
{
    GOBJ_POSITION pos;
    return *(DWORD*)pChar->GetWorldID(&pos);
}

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

// ---------------------------------------------------------------------------------------------
// The member info update and the shares of the party (0x5BB0C0 .. 0x5BD510)

// sub_5BB0C0. m_dwAngle holds the world / layer DWORD of slot 5 here.
BYTE sPartyMember::UpdateInfo(CGObjPC* pPC, BYTE byFlags)
{
    BYTE byMask = 0;
    if (byFlags & 0x08)
    {
        byMask = 0x02;
        m_Info.m_bLevel = pPC->GetLevel();
    }
    if (byFlags & 0x02)
    {
        int nOldHP = m_Info.m_bHPMP & 0x0F;
        int nHP;
        if (pPC->GetCurHP())
        {
            double dCurHP = (double)pPC->GetCurHP();
            float fRatio = (float)(dCurHP / (double)pPC->GetMaxHP());
            nHP = 1 - (int)(fRatio * -10.0);
        }
        else
        {
            nHP = 0;
        }
        if (nOldHP != nHP)
            byMask |= 0x04;

        int nOldMP = m_Info.m_bHPMP >> 4;
        double dCurMP = (double)pPC->GetCurMP();
        float fRatio = (float)(dCurMP / (double)pPC->GetMaxMP());
        int nMP = (int)(fRatio * 10.0);
        if (nOldMP != nMP)
            byMask |= 0x04;
        if (byMask & 0x04)
            m_Info.m_bHPMP = (BYTE)((nMP << 4) | (nHP & 0x0F));
    }
    if (byFlags & 0x01)
    {
        CGObj* pObj = GObj_Cast(pPC);
        float x = pObj->m_WorldContext.m_fX;
        float y = pObj->m_WorldContext.m_fY;
        float z = pObj->m_WorldContext.m_fZ;
        byMask |= 0x20;
        m_Info.m_wRegion = (short)pObj->m_WorldContext.m_wRegionID;
        m_Info.m_dwX = (DWORD)(int)x;
        m_Info.m_dwY = (DWORD)(int)y;
        m_Info.m_dwZ = (DWORD)(int)z;
        m_Info.m_dwAngle = WorldOf(pPC);
    }
    if (byFlags & 0x10)
    {
        byMask |= 0x40;
        pPC->GetGuildName(&m_Info.m_strGuildName);
    }
    if (byFlags & 0x20)
    {
        byMask |= 0x08;
        pPC->m_SkillBlock.GetTopMasteries(&m_Info.m_dwMastery1, &m_Info.m_dwMastery2);
    }
    if (byFlags & 0x40)
    {
        byMask |= 0x01;
        const char* pszName = pPC->GetCharName();
        m_Info.m_strName.assign(pszName, strlen(pszName));
        m_Info.m_dwRefObjID = pPC->GetRefObjID();
    }
    return byMask;
}

// sub_5BB970
BOOL CParty::SetShareNext(DWORD dwEventID, BYTE byNext, DWORD dw02)
{
    PartyShareMap::iterator it = m_mapShare.find(dwEventID);
    if (it == m_mapShare.end())
        return FALSE;
    it->second.byNext = byNext;
    it->second.dw02 = dw02;
    return TRUE;
}

// sub_5BB9E0
BOOL CParty::FillShare(GOBJ_PARTY_SHARE* pShare, DWORD dwEventID)
{
    PartyShareMap::iterator it = m_mapShare.find(dwEventID);
    if (it == m_mapShare.end())
        return FALSE;
    GOBJ_PARTY_SHARE& share = it->second;
    if (share.vecMemberJID.empty())
    {
        BSAssertFail();
        return FALSE;
    }
    pShare->vecMemberJID.clear();
    for (std::vector<DWORD>::iterator itJID = share.vecMemberJID.begin();
         itJID != share.vecMemberJID.end(); ++itJID)
    {
        pShare->vecMemberJID.push_back(*itJID);
    }
    pShare->byKind = share.byKind;
    pShare->byNext = share.byNext;
    pShare->dw02 = share.dw02;
    return TRUE;
}

// sub_5BC7F0
BOOL CParty::ShareGold(CGObjPC* pPC, DWORD dwAmount, GOBJ_PLACE place)
{
    if (!(m_byType & PARTY_TYPE_SHARED))
    {
        BSAssertFail();
        return FALSE;
    }
    if ((int)dwAmount <= 0 || m_listMember.size() == 0)
        return TRUE;

    std::vector<CGObjPC*> vecMember;
    for (PartyMemberList::iterator it = m_listMember.begin(); it != m_listMember.end(); ++it)
    {
        sPartyMember* pInfo = *it;
        CGObjPC* pMember = Game_FindPCByJID(pInfo->m_Info.m_dwID);
        if (!pMember)
            continue;
        BOOL bTake = (pPC->GetJID() == pInfo->m_Info.m_dwID);
        if (!bTake)
        {
            DWORD dwMemberWorld = WorldOf(pMember);
            bTake = (WorldOf(pPC) == dwMemberWorld &&
                     Party_IsInShareRange(&place, pMember) == TRUE);
        }
        if (bTake)
            vecMember.push_back(pMember);
    }

    int nCount = (int)vecMember.size();
    if (nCount == 0)
        return FALSE;

    // The binary does the split in 64 bits and clamps both parts at 0 (never negative here).
    __int64 nShare = (__int64)(dwAmount / (DWORD)nCount);
    __int64 nRest = (__int64)(dwAmount % (DWORD)nCount);
    if (nShare < 0)
        nShare = 0;
    if (nRest < 0)
        nRest = 0;

    if (nShare > 0)
    {
        for (int i = 0; i < nCount; ++i)
        {
            CGObjPC* pMember = vecMember[i];
            if (!pMember)
                continue;
            if (pMember == pPC)
                pMember->OffsetGold(nShare + nRest, GOLD_REASON_PARTY_SHARE, 1, 1);
            else
                pMember->OffsetGold(nShare, GOLD_REASON_PARTY_SHARE, 1, 1);
        }
    }
    else
    {
        if ((__int64)dwAmount >= (__int64)nCount)
            BSAssertFail();
        pPC->OffsetGold(nRest, GOLD_REASON_PARTY_SHARE, 1, 1);
    }
    return TRUE;
}

// sub_5BCA60
BOOL CParty::ShareKillExp(CGObjChar* pKiller, CGObjChar* pNPC, DWORD dwDamage, WORD* pwCount)
{
    if (!(m_byType & PARTY_TYPE_8_MEMBERS))
    {
        BSAssertFail();
        return FALSE;
    }

    std::vector<CGObjPC*> vecMember;
    int nLevelSum = 0;

    // The centre of the share: the killer, the NPC without one.
    CGObjChar* pCenter = pKiller ? pKiller : pNPC;
    WORD wBuffer;
    WORD wCenterRegion = *GObj_Cast(pCenter)->GetRegionID(&wBuffer);
    float vCenter[3];
    vCenter[0] = GObj_Cast(pCenter)->m_WorldContext.m_fX;
    vCenter[1] = GObj_Cast(pCenter)->m_WorldContext.m_fY;
    vCenter[2] = GObj_Cast(pCenter)->m_WorldContext.m_fZ;
    DWORD dwCenterWorld = WorldOf(pCenter);

    float fBonus = 1.0f;
    int nCountry0 = 0;          // members of country 0
    int nOtherCountry = 0;      // members of another country
    int nMaxLevel = 0;
    for (PartyMemberList::iterator it = m_listMember.begin(); it != m_listMember.end(); ++it)
    {
        CGObjPC* pMember = Game_FindPCByJID((*it)->m_Info.m_dwID);
        if (!pMember || pMember->GetLifeState() != 1)
            continue;
        if (dwCenterWorld != WorldOf(pMember))
            continue;

        CGObj* pObj = GObj_Cast(pMember);
        float vMember[3];
        vMember[0] = pObj->m_WorldContext.m_fX;
        vMember[1] = pObj->m_WorldContext.m_fY;
        vMember[2] = pObj->m_WorldContext.m_fZ;
        WORD wRegion;
        float vOffset[3];
        Region_GetOffsetXZ(vOffset, vCenter, vMember, &wCenterRegion, pObj->GetRegionID(&wRegion));
        float fSquare = vOffset[1] * vOffset[1] + vOffset[0] * vOffset[0] + vOffset[2] * vOffset[2];
        if (sqrt((double)fSquare) <= 1000.0)
        {
            if ((int)pMember->GetLevel() > nMaxLevel)
                nMaxLevel = pMember->GetLevel();
            if (pObj->m_pRecord->m_pRefObj->Country)
                ++nOtherCountry;
            else
                ++nCountry0;
            nLevelSum += pMember->GetLevel();
            vecMember.push_back(pMember);
        }
    }

    *pwCount = (WORD)vecMember.size();
    if (nOtherCountry > 0)
    {
        float fCountry0 = (float)((double)nCountry0 * 0.1f);
        fBonus = (float)(1.0 + (double)(nOtherCountry - 1) * 0.2f + fCountry0);
    }
    else if (nCountry0 > 0 && nCountry0 == (int)vecMember.size())
    {
        fBonus = (float)(1.0 + (double)(nCountry0 - 1) * 0.1f);
    }

    float fRate = 1.0f;
    if (pNPC->IsMonster() && pNPC->IsPartySupportMonster())
    {
        int nCount = (int)vecMember.size();
        if (nCount > 0)
        {
            int nAvgLevel = nLevelSum / nCount;
            if (!g_pFormulae)
                BSAssertFail();
            fRate = CFormulae::GetReachedRate(pNPC->GetLevel(), nAvgLevel);
        }
    }

    for (std::vector<CGObjPC*>::iterator it = vecMember.begin(); it != vecMember.end(); ++it)
    {
        CGObjPC* pMember = *it;
        float fShareBonus = fBonus;
        float fLevelRate = (float)((double)pMember->GetLevel() / (double)nLevelSum);
        if (fLevelRate > 0.7 && vecMember.size() >= 3 && nMaxLevel >= 21)
            fShareBonus = (float)(((double)fBonus - 1.0) * 0.5 + 1.0);
        float fExp = (float)((double)fLevelRate * fShareBonus * fRate);
        pMember->GainKillExp(pNPC, dwDamage, fExp, 3);
    }
    return TRUE;
}

// sub_5BCF30
void CParty::GiveHwanPoints(CGObjChar* pTarget, DWORD dwCount)
{
    if (!(m_byType & PARTY_TYPE_8_MEMBERS))
    {
        BSAssertFail();
        return;
    }
    for (PartyMemberList::iterator it = m_listMember.begin(); it != m_listMember.end(); ++it)
    {
        CGObjPC* pMember = Game_FindPCByJID((*it)->m_Info.m_dwID);
        if (!pMember || pMember->GetLifeState() != 1)
            continue;
        DWORD dwMemberWorld = WorldOf(pMember);
        if (WorldOf(pTarget) == dwMemberWorld)
            GObjPC_4E4D00(pMember, (int)dwCount, (int)GObj_Cast(pTarget)->m_dwGameID);
    }
}

// sub_5BCFF0
void CParty::CollectJobMembersInRange(BYTE byJob, CGObjPC* pPC,
                                      std::vector<CGObjPC*>* pvecMember)
{
    for (PartyMemberList::iterator it = m_listMember.begin(); it != m_listMember.end(); ++it)
    {
        CGObjPC* pMember = Game_FindPCByJID((*it)->m_Info.m_dwID);
        if (!pMember || pMember->GetLifeState() != 1)
            continue;
        DWORD dwMemberWorld = WorldOf(pMember);
        if (WorldOf(pPC) != dwMemberWorld)
            continue;

        CGObj* pObj = GObj_Cast(pMember);
        CGObj* pPCObj = GObj_Cast(pPC);
        float vMember[3];
        vMember[0] = pObj->m_WorldContext.m_fX;
        vMember[1] = pObj->m_WorldContext.m_fY;
        vMember[2] = pObj->m_WorldContext.m_fZ;
        float vPC[3];
        vPC[0] = pPCObj->m_WorldContext.m_fX;
        vPC[1] = pPCObj->m_WorldContext.m_fY;
        vPC[2] = pPCObj->m_WorldContext.m_fZ;
        WORD awRegion[2];
        const WORD* pMemberRegion = pObj->GetRegionID(&awRegion[0]);
        const WORD* pPCRegion = pPCObj->GetRegionID(&awRegion[1]);
        float vOffset[3];
        Region_GetOffsetXZ(vOffset, vPC, vMember, pPCRegion, pMemberRegion);
        float fSquare = vOffset[1] * vOffset[1] + vOffset[0] * vOffset[0] + vOffset[2] * vOffset[2];
        if (sqrt((double)fSquare) <= 1000.0 && pMember->GetJobState() == byJob)
            pvecMember->push_back(pMember);
    }
}

// sub_5BD180
BOOL CParty::ShareTradeProfit(__int64* pnProfit, CGObjPC* pPC, __int64 nAmount)
{
    if (!pPC)
        BSAssertFail();

    BYTE byJob = pPC->GetJobState();
    if (byJob == JOB_TRADER)
    {
        std::vector<CGObjPC*> vecTrader;
        CollectJobMembersInRange(JOB_TRADER, pPC, &vecTrader);
        float fTraderRate = (float)((double)(DWORD)(vecTrader.size() - 1) * 0.05f + 1.0);
        __int64 nProfit = (__int64)((double)*pnProfit * fTraderRate);

        std::vector<CGObjPC*> vecHunter;
        CollectJobMembersInRange(JOB_HUNTER, pPC, &vecHunter);
        float fProfit = (float)nProfit;
        __int64 nTrader = (__int64)(4.0 / (double)(DWORD)(vecHunter.size() + 4) * fProfit);
        pPC->OffsetGold(nTrader - *pnProfit + nAmount, GOLD_REASON_TRADE_PROFIT, 1, 0);
        *pnProfit = nProfit;

        DWORD dwHunters = (DWORD)vecHunter.size();
        if (dwHunters)
        {
            float fPart = (float)((double)dwHunters / (double)(DWORD)(dwHunters + 4));
            __int64 nHunter = (__int64)((double)fProfit * fPart * (double)1.05f /
                                        (double)dwHunters);
            for (std::vector<CGObjPC*>::iterator it = vecHunter.begin(); it != vecHunter.end();
                 ++it)
            {
                (*it)->OffsetGold(nHunter, GOLD_REASON_HUNTER_PROFIT, 1, 0);
            }
        }
        return TRUE;
    }
    if (byJob == JOB_THIEF)
    {
        std::vector<CGObjPC*> vecThief;
        CollectJobMembersInRange(JOB_THIEF, pPC, &vecThief);
        float fRate = (float)((double)(DWORD)(vecThief.size() - 1) * 0.05f + 1.0);
        __int64 nShare = (__int64)((double)nAmount * fRate / (double)(DWORD)vecThief.size());
        for (std::vector<CGObjPC*>::iterator it = vecThief.begin(); it != vecThief.end(); ++it)
            (*it)->OffsetGold(nShare, GOLD_REASON_TRADE_PROFIT, 1, 0);
        return TRUE;
    }
    return FALSE;
}

// sub_5BD510
BOOL CParty::ShareTradeExp(CGObjPC* pPC, __int64 nValue)
{
    if (!pPC)
        BSAssertFail();

    BYTE byJob = pPC->GetJobState();
    if (byJob == JOB_TRADER)
    {
        std::vector<CGObjPC*> vecMember;
        CollectJobMembersInRange(JOB_TRADER, pPC, &vecMember);
        if (!g_pFormulae)
            BSAssertFail();
        GObjPC_OffsetTrijobExp(pPC, g_pFormulae->CalcValueByKind(pPC, nValue));

        // The same vector, emptied, collects the hunters.
        vecMember.clear();
        CollectJobMembersInRange(JOB_HUNTER, pPC, &vecMember);
        DWORD dwCount = (DWORD)vecMember.size();
        float fRate = (float)(((double)(DWORD)(dwCount - 1) * 0.05f + 1.0) /
                              (double)(DWORD)(dwCount + 4));
        for (std::vector<CGObjPC*>::iterator it = vecMember.begin(); it != vecMember.end(); ++it)
        {
            CGObjPC* pHunter = *it;
            if (!g_pFormulae)
                BSAssertFail();
            int nExp = g_pFormulae->CalcValueByKind(pHunter, nValue);
            GObjPC_OffsetTrijobExp(pHunter, (int)((double)nExp * fRate));
        }
        return TRUE;
    }
    if (byJob == JOB_THIEF)
    {
        std::vector<CGObjPC*> vecThief;
        CollectJobMembersInRange(JOB_THIEF, pPC, &vecThief);
        float fRate = (float)((double)(DWORD)(vecThief.size() - 1) * 0.05f + 1.0);
        if (!g_pFormulae)
            BSAssertFail();
        int nExp = g_pFormulae->CalcValueByKind(pPC, nValue);
        int nShare = (int)((double)nExp * fRate / (double)(DWORD)vecThief.size());
        for (std::vector<CGObjPC*>::iterator it = vecThief.begin(); it != vecThief.end(); ++it)
            GObjPC_OffsetTrijobExp(*it, nShare);
        return TRUE;
    }
    return FALSE;
}
