// GObjPC_CallUser.cpp: the party call requests of a player (part 43, 0xB518 .. 0xB51D).

#include "SR_GameServer/Object/GObjPC_CallUser.h"

#include <set>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameInstance.h"        // GameWorld_MakeKey
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorldExtern.h"     // GObjPC_SendError, CGameWorldMgr::ToErrorCode
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCState.h"         // GObjPC_GetSavedPlace
#include "SR_GameServer/GObjPC_Jobs.h"         // GObjPC_FindInteractionNPC
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/OverlappedJobMgr.h"
#include "SR_GameServer/Transaction.h"         // Transaction_NewMsg7C00

namespace
{

const WORD MSG_CALL_USER_NPC_ACK    = 0xB518;
const WORD MSG_PARTY_CALL_ACK       = 0xB519;
const WORD MSG_PARTY_CALL_MEMBER_ACK = 0xB51A;
const WORD MSG_RETURN_SAVED_ACK     = 0xB51D;

const WORD CALL_ERROR_FAILED        = 2;
const WORD CALL_ERROR_INVALID       = 3;
const WORD CALL_ERROR_CART          = 0x1C10;
const WORD CALL_ERROR_NO_PARTY      = 0x1C33;
const WORD CALL_ERROR_NOT_MASTER    = 0x1C34;
const WORD CALL_ERROR_SAME_WORLD    = 0x1C35;
const WORD CALL_ERROR_DEAD          = 0x1C36;

const BYTE NPC_INTERACTION_CALL_A   = 38;
const BYTE NPC_INTERACTION_CALL_B   = 39;
const BYTE NPC_INTERACTION_RETURN   = 41;
const DWORD TARGET_FILTER_NPC       = 0x146;

// The kind of the 0x7C00 transaction of the party call and the range it carries.
const WORD TRANSACTION_PARTY_CALL   = 0x7D1B;
const float PARTY_CALL_RANGE        = 15.0f;

// The block of the player's own requests (slot 145).
const DWORD QB_BLOCK_RETURN         = 0x20000;

inline DWORD Party_GetMasterJID(const void* pParty)
{
    return *(const DWORD*)((const BYTE*)pParty + 0x0C);
}

inline DWORD PartyMember_GetJID(const void* pMember)
{
    return *(const DWORD*)((const BYTE*)pMember + 0x04);
}

inline DWORD PartyMember_GetWorldLayer(const void* pMember)
{
    return *(const DWORD*)((const BYTE*)pMember + 0x58);
}

inline BOOL NPC_HasInteraction(CGObjChar* pNPC, BYTE byKind)
{
    const std::set<BYTE>& setInteraction = pNPC->m_setInteractionPerGObj;
    return setInteraction.find(byKind) != setInteraction.end();
}

void SendRefused(CGObjPC* pPC, CMsg* pMsg, WORD wOpcode, WORD wError)
{
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, wOpcode, wError);
}

// The NPC of the request's DWORD as a target of the player (filter 0x146) that is an NPC and
// offers the interaction.
BOOL PC_FindCallNPC(CGObjPC* pPC, CMsg* pMsg, BYTE byInteraction)
{
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    CGObjChar* pNPC = NULL;
    if (GObjChar_FindTarget(dwTargetID, pPC, &pNPC, TARGET_FILTER_NPC) != 1 || !pNPC->IsNPCNPC())
        return FALSE;
    return NPC_HasInteraction(pNPC, byInteraction);
}

} // namespace

void GObjPC_OnCallUserNPCReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwNPCID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwNPCID) != 1 ||
        !NPC_HasInteraction(pNPC, NPC_INTERACTION_CALL_A))
    {
        SendRefused(pPC, pMsg, MSG_CALL_USER_NPC_ACK, CALL_ERROR_INVALID);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_CALL_USER_NPC_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

void GObjPC_OnPartyCallReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!PC_FindCallNPC(pPC, pMsg, NPC_INTERACTION_CALL_B))
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_ACK, CALL_ERROR_INVALID);
        return;
    }
    void* pParty = pPC->m_pParty;
    if (!pParty)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_ACK, CALL_ERROR_NO_PARTY);
        return;
    }
    void* pMaster = Party_GetMemberByJID(pParty, Party_GetMasterJID(pParty));
    if (!pMaster || pPC->GetJID() != PartyMember_GetJID(pMaster))
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_ACK, CALL_ERROR_NOT_MASTER);
        return;
    }
    if (*(const int*)((const BYTE*)pParty + 0x1C) < 2)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_ACK, CALL_ERROR_FAILED);
        return;
    }
    GetSingleton_COverlappedJobMgr();
    CMsg* pTransaction = Transaction_NewMsg7C00(pPC->GetJID(), TRANSACTION_PARTY_CALL);
    if (!pTransaction)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_ACK, CALL_ERROR_FAILED);
        return;
    }
    GOBJ_POSITION pos;
    pTransaction->WriteBytes(pPC->GetWorldID(&pos), 4);
    float fRange = PARTY_CALL_RANGE;
    pTransaction->WriteBytes(&fRange, 4);
    MainProcess_SendToShardManager(pTransaction);
}

void GObjPC_OnPartyCallMemberReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwJID;
    *pMsg >> dwJID;
    void* pParty = pPC->m_pParty;
    if (!pParty)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_NO_PARTY);
        return;
    }
    void* pMaster = Party_GetMemberByJID(pParty, Party_GetMasterJID(pParty));
    if (!pMaster || pPC->GetJID() != PartyMember_GetJID(pMaster))
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_NOT_MASTER);
        return;
    }
    if (pPC->GetJID() == dwJID)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_INVALID);
        return;
    }
    // The member count is a DWORD (sub_51BB70); only its low byte is tested here.
    if (*((const BYTE*)pParty + 0x1C) < 2)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_FAILED);
        return;
    }
    void* pMember = Party_GetMemberByJID(pParty, dwJID);
    if (!pMember)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_INVALID);
        return;
    }
    DWORD dwMemberWorld = PartyMember_GetWorldLayer(pMember);
    GOBJ_POSITION pos;
    if (*(const DWORD*)pPC->GetWorldID(&pos) == dwMemberWorld)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_SAME_WORLD);
        return;
    }
    GetSingleton_CCallUserMgr();
    if (!CallUserMgr_Sub5B9F70(pPC, dwJID))
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_FAILED);
        return;
    }
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0xF4, 0, 0);
}

void GObjPC_OnReturnToSavedPlaceReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!PC_FindCallNPC(pPC, pMsg, NPC_INTERACTION_RETURN))
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_INVALID);
        return;
    }
    if (pPC->QB_IsBlocked(QB_BLOCK_RETURN))
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_FAILED);
        return;
    }
    if (pPC->GetLifeState() == 2)
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_DEAD);
        return;
    }
    if (pPC->IHaveCart())
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_CART);
        return;
    }
    if (pPC->m_pLifeState[6] > 1)
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_FAILED);
        return;
    }
    WORD wRegion;
    float afPos[3];
    WORD wWorld;
    GObjPC_GetSavedPlace(pPC, &wRegion, afPos, &wWorld);
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(wWorld);
    if (!GetSingleton_CGameWorldMgr()->CanReturnTo(wWorld) || !pWorld)
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_FAILED);
        return;
    }
    DWORD dwResult = pWorld->CheckEnter(pPC, 1);
    if (dwResult != 1)
    {
        WORD wError;
        GetSingleton_CGameWorldMgr()->ToErrorCode(&wError, &dwResult);
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, wError);
        return;
    }
    DWORD dwWorldKey = GameWorld_MakeKey(wWorld, 1);
    if (!pPC->MoveTo(&dwWorldKey, wRegion, afPos[0], afPos[1], afPos[2], 2))
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_FAILED);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_RETURN_SAVED_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}
