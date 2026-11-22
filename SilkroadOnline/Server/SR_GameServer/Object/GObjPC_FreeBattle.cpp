// GObjPC_FreeBattle.cpp: the free battle team request of a player (part 43, 0xB516). Joining a
// team (1 .. 5) starts the state 0x13 job (GObjPC_StartState13Job); team 0 while the state runs
// ends it (GObjChar_4E0C60). The team itself is set when the job is done (GObjPC_Cmd.cpp).

#include "SR_GameServer/Object/GObjPC_FreeBattle.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/FlagWorld.h"
#include "SR_GameServer/FleaMarket.h"          // GObj_SendToRegion
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"     // GObjPC_SendError
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCState.h"         // GObjPC_StartState13Job
#include "SR_GameServer/GObjPC_Social.h"       // BattleArenaManager_HasWorld

namespace
{

const WORD MSG_FREE_BATTLE_ACK          = 0xB516;
const WORD MSG_FREE_BATTLE_STATE        = 0x3041;

const WORD FREE_BATTLE_ERROR_JOIN       = 0x8006;
const WORD FREE_BATTLE_ERROR_JOB_SUIT   = 0x8007;
const WORD FREE_BATTLE_ERROR_LEAVE      = 0x8008;
const WORD FREE_BATTLE_ERROR_STATE      = 0x800A;

const BYTE FREE_BATTLE_MAX_TEAM         = 5;
// The inventory slot of the job suit.
const int INVENTORY_SLOT_JOB_SUIT       = 8;

// sub_51BA00 (player in eax): the player wears a job suit.
BOOL PC_WearsJobSuit(CGObjPC* pPC)
{
    CGItem* pItem = pPC->m_Inventory.GetItem(INVENTORY_SLOT_JOB_SUIT);
    return pItem && pItem->IsJobSuit();
}

// sub_51BA30 (team in al, player in ecx, current team pushed): the refusal of the request.
void PC_RefuseFreeBattle(BYTE byTeam, CGObjPC* pPC, BYTE byCurrentTeam)
{
    if (byCurrentTeam)
    {
        if (!byTeam)
        {
            GObjPC_SendError(pPC, MSG_FREE_BATTLE_ACK, FREE_BATTLE_ERROR_LEAVE);
            return;
        }
    }
    else if (byTeam)
    {
        GObjPC_SendError(pPC, MSG_FREE_BATTLE_ACK, FREE_BATTLE_ERROR_JOIN);
        return;
    }
    GObjPC_SendError(pPC, MSG_FREE_BATTLE_ACK, FREE_BATTLE_ERROR_STATE);
}

} // namespace

void GObjPC_OnFreeBattleTeamReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byTeam = pMsg->ReadForwardOnly<BYTE>();
    BYTE byCurrentTeam = pPC->m_byFreeBattleTeam;
    if (byTeam > FREE_BATTLE_MAX_TEAM)
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    if (pPC->m_pLifeState[0x13])
    {
        if (!byTeam)
            GObjChar_4E0C60(pPC, 0);
        else
            PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    if (byCurrentTeam == byTeam || pPC->GetLifeState() != 1)
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    if (PC_WearsJobSuit(pPC) == 1)
    {
        GObjPC_SendError(pPC, MSG_FREE_BATTLE_ACK, FREE_BATTLE_ERROR_JOB_SUIT);
        return;
    }
    if (pPC->IsCasting() || pPC->IsMoving() || pPC->m_pLifeState[0x0D] == 1)
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    BYTE byState = pPC->m_pLifeState[6];
    if (byState == 4 || byState == 2 || byState == 7)
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    GOBJ_POSITION pos;
    pPC->GetWorldID(&pos);
    if (GetSingleton_CGameWorldMgr()->IsSiegeWorld(pos.wGameWorldID) == 1 &&
        GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    if (GetSingleton_CFlagWorldManager()->HasWorld((const DWORD*)&pos) ||
        BattleArenaManager_HasWorld(GetSingleton_CBattleArenaManager(), (const DWORD*)&pos) ||
        pPC->m_COSManager.m_pRide || pPC->m_COSManager.GetCart())
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    pPC->StopMove(pPC->GetMoveAngle(), 1);
    GObjPC_StartState13Job(pPC, (void*)(DWORD)byTeam);
    CMsg* pState = GameMsg_Alloc(MSG_FREE_BATTLE_STATE);
    BYTE byKind = 2;
    BYTE byValue = 1;
    BYTE bySeconds = 10;
    pState->WriteBytes(&pPC->m_dwGameID, 4);
    pState->WriteBytes(&byKind, 1);
    pState->WriteBytes(&byValue, 1);
    pState->WriteBytes(&bySeconds, 1);
    GObj_SendToRegion(pPC, pState);
}
