#include "SR_GameServer/GObjPC.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/Party.h"                // CParty::GetInfo
#include "SR_GameServer/TrainingCamp.h"         // CTrainingCamp::OnMemberMoved
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/GObjRelationMgr.h"
#include "SR_GameServer/Observer.h"
#include "SR_GameServer/GObjPC_Calls.h"

// GObjPC_CharState.cpp: the state slots and the small helpers of CGObjPC of 0x4EBD50 ..
// 0x4EBE20, 0x4ECB70, 0x4EF470, 0x4F0550, 0x4F09D0 .. 0x4F0C20, 0x4F0E80 .. 0x4F0F20 and
// 0x4F14C0 .. 0x4F1560.

// 323 (0x4EBD50): the relations, then the party and (bit 0 only) the training camp hear the
// notice.
void CGObjPC::NotifyRelations(DWORD dwFlags)
{
    CGObjChar::NotifyRelations(dwFlags);
    if (m_pParty)
        Party_OnMemberNotify(this, m_pParty, dwFlags);
    if (m_pTrainingCamp && dwFlags == 1)
        static_cast<CTrainingCamp*>(m_pTrainingCamp)->OnMemberMoved(this);
}

// 370 (0x4EBD90): every player that observes this one stops his actions.
void CGObjPC::ReleaseRelations()
{
    CPublisher::ObserverSet& setObservers = m_RelationMgr.m_Publisher.m_setObservers;
    for (CPublisher::ObserverSet::iterator it = setObservers.begin(); it != setObservers.end();
         ++it)
    {
        CGObjChar* pChar = (*it)->m_pOwner;
        if (pChar && pChar->IsPC())
            pChar->StopActions(0);
    }
}

// 426 (0x4EBE20)
void CGObjPC::vf426()
{
    CGObjChar::StopActions(0);
}

// 74 (0x4EF470): MaxLevel of the character record.
BYTE CGObjPC::GetMaxLevel()
{
    return static_cast<CInstancePC*>(m_pRecord)->MaxLevel;
}

// 90 (0x4ECB70): the gold of the character record against the amount (as an int): 1 more, 0
// equal, -1 less.
int CGObjPC::CompareGold(DWORD dwArg1)
{
    __int64 nGold = static_cast<CInstancePC*>(m_pRecord)->RemainGold;
    __int64 nAmount = (int)dwArg1;
    if (nGold > nAmount)
        return 1;
    if (nGold == nAmount)
        return 0;
    return -1;
}

// 70 (0x4F0550): the first own relation has a publisher. Without relations both asserts fire
// and the original reads +8 of a NULL relation.
BYTE CGObjPC::IsTargeting()
{
    ObjRelationVector& vecRelation = m_RelationMgr.m_vecRelation;
    if (vecRelation.empty())
        BSAssertFail();
    if (vecRelation.empty())
    {
        BSAssertFail();
        // BUG(GS-716): the publisher of no relation is read (a NULL pointer + 8).
        const CGObjRelation* pNone = NULL;
        return pNone->m_pPublisher != NULL;
    }
    return vecRelation[0].m_pPublisher != NULL;
}

// 76 (0x4F09D0): the party info (sub_5BDD70); 0 without a party or an argument.
int CGObjPC::GetPartyInfo(DWORD dwArg1)
{
    if (!m_pParty || !dwArg1)
        return 0;
    ((CParty*)m_pParty)->GetInfo((PARTY_INFO*)(DWORD_PTR)dwArg1);
    return 1;
}

// 171 (0x4F0AD0): one of the state values of the player (2 .. 15; 4, 5 and 14 are asserted).
BOOL CGObjPC::SetCharacterState(DWORD dwArg1, DWORD dwArg2)
{
    switch ((BYTE)dwArg1)
    {
    case 2:
        m_pLifeState[6] = (BYTE)dwArg2;
        break;
    case 3:
        m_pLifeState[7] = (BYTE)dwArg2;
        break;
    case 6:
        *(DWORD*)(m_pLifeState + 8) = dwArg2;
        break;
    case 7:
        GObjPC_SetPKState(this, (BYTE)dwArg2);
        break;
    case 8:
        GObjPC_SetStateByte0D((BYTE)dwArg2, this);
        break;
    case 9:
        m_pLifeState[0x0E] = (BYTE)dwArg2;
        break;
    case 10:
        GObjChar_4E0B20(this, (BYTE)dwArg2);
        break;
    case 11:
        GObjChar_4E0B50(this, 0, (BYTE)dwArg2, 0xFF, 0.0f, 0);
        break;
    case 12:
        m_pLifeState[0x11] = (BYTE)dwArg2;
        break;
    case 13:
        GObjPC_SetStateByte12(this, (BYTE)dwArg2);
        break;
    case 15:
        if (dwArg2 == 1 || dwArg2 == 2)
            StopMove(GetMoveAngle(), 1);
        GObjPC_SetStateByte14(this, (BYTE)dwArg2);
        break;
    default:
        BSAssertFail();
        break;
    }
    // The original returns what the case leaves in eax.
    return TRUE;
}

// 398 (0x4F0C20): 0 while the chat is blocked; 0x302D (10) and -1 when the limiter refuses now;
// 1 otherwise.
int CGObjPC::CheckChatLimit()
{
    if (m_ChatLimiter.dwBlockedUntil >= GetTickCount())
        return 0;
    if (m_ChatLimiter.Check())
        return 1;
    CMsg* pMsg = AllocMsgForPeer(0x302D);
    BYTE byError = 10;
    pMsg->WriteBytes(&byError, 1);
    SendMsgToPeer(pMsg);
    return -1;
}

// sub_4F0E80 (player in eax; sub_4E3BB0): the client configuration into the player data stream.
void GObjPC_SerializeClientConfig(CGObjPC* pPC)
{
    pPC->m_ClientConfig.Serialize();
}

// sub_4F0F00 (player in edx; CGObjPC::vf293, sub_4723C0): the DWORD of the 0x30B8 notice: +0x21D4
// when set, else the parameter of the static avatar.
DWORD GObjPC_4F0F00(CGObjPC* pPC)
{
    DWORD dwValue = (DWORD)pPC->m_StaticAvatar.GetParam();
    if (pPC->m_dw21D4)
        dwValue = pPC->m_dw21D4;
    return dwValue;
}

// Obj::SetField_0x21D4 (0x4F0F20, player in eax, value in ecx; sub_472CF0, sub_654790)
void GObjPC_SetField21D4(CGObjPC* pPC, DWORD dwValue)
{
    pPC->m_dw21D4 = dwValue;
}

// sub_4F14C0 (player in eax; CUsedItemLimit::vf07): sub_4DD620 on the service set of the timed
// job manager (+0x1DFC).
GOBJ_SERVICE_ENTRY* GObjPC_FindKind10Service(CGObjPC* pPC)
{
    return GObjServiceSet_FindKind10Entry((GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr);
}

// sub_4F14D0 (player in eax; CGObjPC::vf394): the second DWORDs of the map +0x2030 add up to 1.
BOOL GObjPC_IsMap2030Total1(CGObjPC* pPC)
{
    int nTotal = 0;
    for (std::map<DWORD, PC_MAP2030_VALUE>::iterator it = pPC->m_map2030.begin();
         it != pPC->m_map2030.end(); ++it)
    {
        nTotal += it->second.dw04;
    }
    return nTotal == 1;
}

// sub_4F1550 (player in eax; CGObjPC::vf365): the rental items of the avatar inventory.
void GObjPC_CheckAvatarRentalItems(CGObjPC* pPC)
{
    GStorage_CheckRentalItemValidity(&pPC->m_AvatarInventory);
}

// sub_4F1560 (player in esi; CGObjPC::vf367): 0x34BE with the packed local time.
void GObjPC_SendLocalTime(CGObjPC* pPC)
{
    DWORD dwTime = 0;
    PackedDateTime_GetLocal(&dwTime);
    CMsg* pMsg = pPC->AllocMsgForPeer(0x34BE);
    pMsg->WriteBytes(&dwTime, 4);
    pPC->SendMsgToPeer(pMsg);
}
