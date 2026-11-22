// GObjPC_Party.cpp: the party requests of a player and the checks the party manager asks for
// (part 42). The party itself belongs to CPartyManager (0xD6A990); the party object of the
// player is m_pParty (+0x0C the JID of the master, BYTE +0x10 the flags, +0x1C the member
// count).

#include "SR_GameServer/GObjPC_Party.h"

#include <windows.h>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerCommon/PartyInfo.h"
#include "Common/Framework/MassiveMsg.h"
#include "SR_GameServer/BattleArena.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GItemExpendableUse.h"  // CGameWorldMgr::Sub5F6C90
#include "SR_GameServer/GObj.h"                // GObjPC_GetPartyID
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCProvidedA.h"
#include "SR_GameServer/GObjPC_Social.h"       // GObjPC_SetParty
#include "SR_GameServer/Transaction.h"         // sPartyMember

// sub_5BB8C0
void Party_SendChat(const std::string& strText, const std::string& strName, void* pParty)
{
    CMsg* pMsg = PartyJob_AllocMsg(7);
    DWORD dwPartyID = *(DWORD*)((BYTE*)pParty + 8);
    pMsg->WriteBytes(&dwPartyID, 4);
    *pMsg << strName.c_str();
    *pMsg << strText.c_str();
    MainProcess_SendToShardManager(pMsg);
}

namespace
{

const WORD MSG_PARTY_CREATE_ACK     = 0xB060;
const WORD MSG_PARTY_INVITE_ACK     = 0xB062;
const WORD MSG_PARTY_MATCHING_A_ACK = 0xB06C;
const WORD MSG_PARTY_MATCHING_B_ACK = 0xB06D;

const WORD PARTY_ERROR_INVALID      = 3;
const WORD PARTY_ERROR_BUSY         = 0x2C06;
const WORD PARTY_ERROR_STATE        = 0x2C09;
const WORD PARTY_ERROR_LEVEL        = 0x2C0A;
const WORD PARTY_ERROR_IN_PARTY     = 0x2C12;
const WORD PARTY_ERROR_FULL_EXP     = 0x2C13;
const WORD PARTY_ERROR_FULL         = 0x2C14;
const WORD PARTY_ERROR_OTHER_PARTY  = 0x2C18;
const WORD PARTY_ERROR_BLOCKED      = 0x2C19;
const WORD PARTY_ERROR_NO_MATCHING  = 0x2C1C;
const WORD PARTY_ERROR_NOT_MASTER   = 0x2C1D;
const WORD PARTY_ERROR_TRADE        = 0x2C1F;
const WORD PARTY_ERROR_JOB          = 0x2C24;
const WORD PARTY_ERROR_STALL        = 0x2C25;
const WORD PARTY_ERROR_STATE_13     = 0x2C26;
const WORD PARTY_ERROR_ARENA_TEAM   = 0x2C28;
const WORD PARTY_ERROR_WORLD        = 0x2C29;

// The job block of the party, the target filter, the lowest level of a party master.
const DWORD QB_BLOCK_PARTY          = 0x1000;
const DWORD TARGET_FILTER_PARTY     = 38;
const BYTE PARTY_MIN_LEVEL          = 5;
// The life state of a living player, the job state without a job.
const BYTE LIFE_STATE_ALIVE         = 1;
const BYTE LIFE_STATE_DEAD          = 2;
const BYTE JOB_STATE_NONE           = 4;

// The party flags: bit 0 the experience is shared (8 members, else 4), bit 2 every member may
// invite.
const BYTE PARTY_FLAG_SHARE_EXP     = 0x01;
const BYTE PARTY_FLAG_ANY_INVITES   = 0x04;

// The kick of a member by the master (CPartyManager's leave mode).
const int PARTY_LEAVE_KICKED        = 4;

inline DWORD Party_GetMasterJID(const void* pParty)
{
    return *(const DWORD*)((const BYTE*)pParty + 0x0C);
}
inline BYTE Party_GetFlags(const void* pParty)
{
    return *((const BYTE*)pParty + 0x10);
}
inline int Party_GetMemberCount(const void* pParty)
{
    return *(const int*)((const BYTE*)pParty + 0x1C);
}

// The world / layer DWORD of the player is one where the party manager refuses parties.
inline BOOL PC_IsInNoPartyWorld(CGObjPC* pPC)
{
    GOBJ_POSITION pos;
    DWORD dwWorld = *(const DWORD*)pPC->GetWorldID(&pos);
    return GetSingleton_CGameWorldMgr()->Sub5F6C90(dwWorld);
}

// The trade / stall states of the state block (+7 the trade kind, +6 the stall state) that
// keep a player from a party: 1 / 3 trading, 4 a stall, other values busy.
inline WORD PC_CheckTradeState(BYTE byTrade)
{
    if (byTrade == 1 || byTrade == 3)
        return PARTY_ERROR_TRADE;
    if (byTrade == 4)
        return PARTY_ERROR_STALL;
    return PARTY_ERROR_BUSY;
}

} // namespace

WORD GObjPC_CheckPartyMaster(CGObjPC* pPC)
{
    if (pPC->QB_IsBlocked(QB_BLOCK_PARTY))
        return PARTY_ERROR_BLOCKED;
    BYTE* pState = GObjPC_StateBlock(pPC);
    if (pState[4] == 1)
        return PARTY_ERROR_STATE;
    if (pPC->GetLifeState() != LIFE_STATE_ALIVE)
        return PARTY_ERROR_STATE;
    pState = GObjPC_StateBlock(pPC);
    BYTE byTrade = pState[7];
    if (byTrade && byTrade != 4 && pState[6])
        return PARTY_ERROR_STATE;
    if (pPC->GetLevel() < PARTY_MIN_LEVEL)
        return PARTY_ERROR_LEVEL;
    if (pPC->m_pParty)
        BSAssertFail();
    return 1;
}

WORD GObjPC_CheckPartyInvitee(CGObjPC* pInviter, CGObjPC* pTarget)
{
    if (GObjPC_StateBlock(pTarget)[4] == 1)
        return PARTY_ERROR_BUSY;
    if (pTarget->GetLifeState() != LIFE_STATE_ALIVE &&
        pTarget->GetLifeState() != LIFE_STATE_DEAD)
        return PARTY_ERROR_INVALID;
    if (pTarget->m_pParty)
    {
        DWORD dwInviterParty = GObjPC_GetPartyID(pInviter);
        return GObjPC_GetPartyID(pTarget) != dwInviterParty ? PARTY_ERROR_OTHER_PARTY
                                                            : PARTY_ERROR_IN_PARTY;
    }
    if (pTarget->m_dwPartyMatchingID)
        return PARTY_ERROR_STALL;
    BYTE* pState = GObjPC_StateBlock(pTarget);
    if (pState[7] || pState[6])
        return PC_CheckTradeState(pState[7]);
    if (PC_IsInNoPartyWorld(pTarget))
    {
        GOBJ_POSITION pos;
        DWORD dwWorld = *(const DWORD*)pTarget->GetWorldID(&pos);
        CBattleArenaInfo* pArena = GetSingleton_CBattleArenaManager()->FindArena(dwWorld);
        if (pArena)
        {
            BYTE byInviterTeam = pArena->GetTeam(pInviter->GetJID());
            if (pArena->GetTeam(pTarget->GetJID()) != byInviterTeam)
                return PARTY_ERROR_ARENA_TEAM;
        }
    }
    return 1;
}

WORD GObjPC_CheckPartyMatchingForm(CGObjPC* pPC)
{
    if (GObjPC_StateBlock(pPC)[4] == 1 || pPC->GetLifeState() != LIFE_STATE_ALIVE)
        return PARTY_ERROR_STATE;
    if (GObjPC_StateBlock(pPC)[0x13])
        return PARTY_ERROR_STATE_13;
    if (pPC->GetJobState() != JOB_STATE_NONE && !lstrlenA(pPC->GetNickName()))
        return 5;
    BYTE byTrade = GObjPC_StateBlock(pPC)[7];
    if (byTrade && byTrade != 2)
        return PARTY_ERROR_JOB;
    void* pParty = pPC->m_pParty;
    if (pParty)
    {
        if (pPC->GetJID() != Party_GetMasterJID(pParty))
            return PARTY_ERROR_NOT_MASTER;
    }
    else if (pPC->GetLevel() < PARTY_MIN_LEVEL)
    {
        return PARTY_ERROR_LEVEL;
    }
    return PC_IsInNoPartyWorld(pPC) ? PARTY_ERROR_WORLD : 1;
}

WORD GObjPC_CheckPartyMatchingMaster(CGObjPC* pPC)
{
    if (GObjPC_StateBlock(pPC)[4] == 1 || pPC->GetLifeState() != LIFE_STATE_ALIVE)
        return PARTY_ERROR_STATE;
    void* pParty = pPC->m_pParty;
    if (pParty && pPC->GetJID() != Party_GetMasterJID(pParty))
        return PARTY_ERROR_NOT_MASTER;
    return pPC->m_dwPartyMatchingID ? 1 : PARTY_ERROR_NO_MATCHING;
}

WORD GObjPC_CheckPartyMatchingEntry(CGObjPC* pPC)
{
    if (GObjPC_StateBlock(pPC)[4] == 1 || pPC->GetLifeState() != LIFE_STATE_ALIVE)
        return PARTY_ERROR_STATE;
    return pPC->m_dwPartyMatchingID ? 1 : PARTY_ERROR_NO_MATCHING;
}

WORD GObjPC_CheckPartyMatchingJoin(CGObjPC* pPC)
{
    if (GObjPC_StateBlock(pPC)[4] == 1)
        return PARTY_ERROR_BUSY;
    if (pPC->GetLifeState() != LIFE_STATE_ALIVE && pPC->GetLifeState() != LIFE_STATE_DEAD)
        return PARTY_ERROR_INVALID;
    if (pPC->m_pParty)
        return PARTY_ERROR_IN_PARTY;
    BYTE* pState = GObjPC_StateBlock(pPC);
    if (!pState[7] && !pState[6])
        return PC_IsInNoPartyWorld(pPC) ? PARTY_ERROR_WORLD : 1;
    return PC_CheckTradeState(pState[7]);
}

void GObjPC_OnPartyCreateReq(CGObjPC* pPC, CMsg* pMsg)
{
    WORD wResult = GObjPC_CheckPartyMaster(pPC);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_PARTY_CREATE_ACK, wResult);
        return;
    }
    DWORD dwTargetID;
    BYTE byType;
    *pMsg >> dwTargetID;
    *pMsg >> byType;
    if (dwTargetID == pPC->m_dwGameID)
        return;
    CGObjChar* pTarget = NULL;
    wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_PARTY);
    if (wResult == 1)
    {
        if (!pTarget->IsPC())
            wResult = PARTY_ERROR_INVALID;
        else
        {
            wResult = GObjPC_CheckPartyInvitee(pPC, (CGObjPC*)pTarget);
            if (wResult == 1)
            {
                GetSingleton_CPartyManager();
                wResult = PartyManager_InviteToNewParty(pPC, (CGObjPC*)pTarget, byType);
                if (wResult == 1)
                    return;
            }
        }
    }
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, MSG_PARTY_CREATE_ACK, wResult);
}

void GObjPC_LeaveParty(CGObjPC* pPC, int nMode)
{
    if (!pPC->m_pParty)
        return;
    GetSingleton_CPartyManager();
    PartyManager_RemoveMember(pPC->GetJID(), pPC->m_pParty, nMode);
    GObjPC_SetParty(NULL, pPC);
}

void GObjPC_OnPartyInviteReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    void* pParty = pPC->m_pParty;
    if (!pParty)
        return;
    if (pPC->GetJID() != Party_GetMasterJID(pParty) &&
        !(Party_GetFlags(pParty) & PARTY_FLAG_ANY_INVITES))
        return;
    if (dwTargetID == pPC->m_dwGameID)
        return;
    BOOL bFull = (Party_GetFlags(pParty) & PARTY_FLAG_SHARE_EXP)
        ? Party_GetMemberCount(pParty) == 8
        : Party_GetMemberCount(pParty) == 4;
    if (bFull)
    {
        if (Party_GetFlags(pParty) & PARTY_FLAG_SHARE_EXP)
            GObjPC_SendError(pPC, MSG_PARTY_INVITE_ACK, PARTY_ERROR_FULL_EXP);
        else
            GObjPC_SendError(pPC, MSG_PARTY_INVITE_ACK, PARTY_ERROR_FULL);
        return;
    }
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_PARTY);
    if (wResult == 1 && !pTarget->IsPC())
        wResult = PARTY_ERROR_INVALID;
    if (wResult == 1)
        wResult = GObjPC_CheckPartyInvitee(pPC, (CGObjPC*)pTarget);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_PARTY_INVITE_ACK, wResult);
        return;
    }
    BYTE byFlags = Party_GetFlags(pPC->m_pParty);
    GetSingleton_CPartyManager();
    wResult = PartyManager_InviteToParty(pPC, (CGObjPC*)pTarget, byFlags);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        // BUG(GS-833): the refusal of the party manager goes out with the opcode of the
        // party creation answer.
        GObjPC_SendError(pPC, MSG_PARTY_CREATE_ACK, wResult);
    }
}

void GObjPC_OnPartyKickReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwJID;
    *pMsg >> dwJID;
    if (!pPC->m_pParty)
        return;
    if (pPC->GetJID() != Party_GetMasterJID(pPC->m_pParty))
        return;
    if (dwJID == pPC->GetJID())
        return;
    GetSingleton_CPartyManager();
    PartyManager_RemoveMember(dwJID, pPC->m_pParty, PARTY_LEAVE_KICKED);
}

void GObjPC_OnPartyMatchingReqA(CGObjPC* pPC, CMsg* pMsg)
{
    GetSingleton_CPartyManager();
    WORD wResult = PartyManager_Sub5BF560(pMsg, pPC);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_PARTY_MATCHING_A_ACK, wResult);
    }
}

void GObjPC_OnPartyMatchingReqB(CGObjPC* pPC, CMsg* pMsg)
{
    GetSingleton_CPartyManager();
    WORD wResult = PartyManager_Sub5BF570(pMsg, pPC);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_PARTY_MATCHING_B_ACK, wResult);
    }
}

void GObjPC_OnPartyMatchingRelayReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_GetPartyID(pPC))
    {
        GetSingleton_CGame();
        GameMsg_SendBC00(pMsg, MSG_PARTY_MATCHING_B_ACK);
        return;
    }
    DWORD dw1;
    DWORD dw2;
    BYTE byWithInfo;
    *pMsg >> dw1;
    *pMsg >> dw2;
    *pMsg >> byWithInfo;
    CMsg* pRelay = g_pBSNet->AllocMsg(FALSE);
    pRelay->SetOpcode(pMsg->GetOpcode());
    pRelay->WriteBytes(&dw1, 4);
    pRelay->WriteBytes(&dw2, 4);
    pRelay->WriteBytes(&byWithInfo, 1);
    if (byWithInfo == 1)
    {
        sPartyMember member;
        PartyMember_FillFromPC(&member, pPC);
        member.m_Info.Write(pRelay, PARTY_MEMBER_ALL);
    }
    if (pMsg->GetUnreadSize())
        pRelay->CopyPayloadFrom(pMsg, 1);
    GetSingleton_CGame();
    GameMsg_SendBC00(pRelay, MSG_PARTY_MATCHING_B_ACK);
    pRelay->SkipRemaining();
    g_pBSNet->ReleaseMsg(pRelay);
}

// ---------------------------------------------------------------------------------------------
// The failed party jobs of the query types 10 .. 13 (helpers of CPartyManager, sub_5BEAC0)

namespace
{

void PartyJob_SendError(trs_wait_response* pJob, WORD wOpcode, WORD wError, BOOL bClearState)
{
    CGObjPC* pPC = Game_FindPCByJID(pJob->m_dwRequester);
    if (!pPC)
        return;
    GObjPC_SendError(pPC, wOpcode, wError);
    if (bClearState && !pPC->m_pParty)
        GObj_Cast(pPC)->m_pLifeState[7] = 0;
}

} // namespace

// sub_5BF9E0
void PartyManager_SendJobErrorB069(trs_wait_response* pJob, WORD wError)
{
    PartyJob_SendError(pJob, 0xB069, wError, TRUE);
}

// sub_5BFA20
void PartyManager_SendJobErrorB06A(trs_wait_response* pJob, WORD wError)
{
    PartyJob_SendError(pJob, 0xB06A, wError, FALSE);
}

// sub_5BFA50
void PartyManager_SendJobErrorB06B(trs_wait_response* pJob, WORD wError)
{
    PartyJob_SendError(pJob, 0xB06B, wError, TRUE);
}

// sub_5BFA90
void PartyManager_SendJobErrorB06C(trs_wait_response* pJob, WORD wError)
{
    PartyJob_SendError(pJob, 0xB06C, wError, FALSE);
}
