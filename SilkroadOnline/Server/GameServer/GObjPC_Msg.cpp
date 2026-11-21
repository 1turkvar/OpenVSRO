// GObjPC_Msg.cpp: the message dispatch of a player (slot 376), slot 422 and the logout.

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPCState.h"
#include "GameServer/GObjPC_Social.h"

// The message handlers of a player, indexed by the low 11 bits of the opcode (0xCD3D08, 8-byte
// member pointers; zero in the image, filled at run time by code outside the dumps).
typedef int (CGObjPC::*PFN_PC_MSG_HANDLER)(CMsg* pMsg);
PFN_PC_MSG_HANDLER g_apfnPCMsgHandler[0x800];
// The index of the last message slot 376 of a player dispatched (word_D6DE18).
WORD g_wLastPCMsgIndex;

C_ASSERT(sizeof(PFN_PC_MSG_HANDLER) == 8);

// Provided by GS44: sub_527710 (manager in ecx, player in edx, message pushed): the message of a
// suspected user is logged.
void SuspectUserManager_LogMsg(CSuspectUserManager* pMgr, CGObjPC* pPC, CMsg* pMsg);

namespace
{

const WORD MSG_LOGOUT_ACK           = 0xB005;
const WORD LOGOUT_ERR_STATE         = 0x801;
const WORD LOGOUT_ERR_TELEPORT      = 0x802;

} // namespace

// The message goes to the suspected user log first (the NULL test does not guard the opcode
// read); opcodes with bit 0x800 go to CGObjChar's dispatch (0x50EF60 is its thunk).
int CGObjPC::DispatchMsg(CMsg* pMsg)
{
    if (pMsg)
        SuspectUserManager_LogMsg(GetSingleton_CSuspectUserManager(), this, pMsg);
    WORD wOpcode = pMsg->GetOpcode();
    WORD wIndex = wOpcode & 0x7FF;
    g_wLastPCMsgIndex = wIndex;
    if ((wOpcode & 0xFFF) != wIndex)
        return CGObjChar::DispatchMsg(pMsg);
    return (this->*g_apfnPCMsgHandler[wIndex])(pMsg);
}

// The message is dropped (asserted unless this is a player in a region).
int CGObjPC::vf422(DWORD dwArg1)
{
    CMsg* pMsg = (CMsg*)dwArg1;
    if (IsPC() != 1)
        BSAssertFail();
    if (!m_pRegionLink)
        BSAssertFail();
    pMsg->SkipRemaining();
    return (int)pMsg;
}

// sub_50EF70 (player in esi): the countdown (+0x202C) is 5 s, 20 s when the player is not safe
// (bSave 0 only: an active state 1 / 2 or a job state other than 4) and 60 s with a trade item.
void GObjPC_Logout(CGObjPC* pPC, BOOL bSave)
{
    pPC->vf426();
    GObjChar_4E0C10(pPC, 4);
    pPC->m_adw2018[5] = 5;
    if (!bSave)
    {
        BYTE* pState = pPC->m_pLifeState;
        if (pState[13])
        {
            BYTE byState = pState[12];
            if (byState == 1 || byState == 2 || pPC->GetJobState() != 4)
                pPC->m_adw2018[5] = 20;
        }
    }
    if (pPC->IHaveTradeItem() == 1)
        pPC->m_adw2018[5] = 60;
    GObjPC_CloseTradeAndStall(pPC);
}

// sub_50EFF0 (player in ecx): the 0x7005 request: refused (0x801) in an active state 1 / 2, with
// a job state other than 4, in a free battle team, in a siege world during a siege or with a
// guild byte +0x44; refused (0x802) while teleporting. The answer echoes the request byte.
void GObjPC_OnLogoutReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE* pState = pPC->m_pLifeState;
    if (pState[13])
    {
        BYTE byState = pState[12];
        BOOL bRefused = byState == 1 || byState == 2 || pPC->GetJobState() != 4 ||
                        pPC->m_byFreeBattleTeam;
        if (!bRefused)
        {
            GOBJ_POSITION pos;
            DWORD dwWorld = *(DWORD*)pPC->GetWorldID(&pos);
            if (GameWorldMgr_IsSiegeWorld(GetSingleton_CGameWorldMgr(), (WORD)dwWorld) == 1 &&
                SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()))
            {
                bRefused = TRUE;
            }
            else if (GObjPC_GetGuildByte44(pPC))
            {
                bRefused = TRUE;
            }
        }
        if (bRefused)
        {
            GObjPC_SendError(pPC, MSG_LOGOUT_ACK, LOGOUT_ERR_STATE);
            pMsg->SkipRemaining();
            return;
        }
    }
    if (pPC->GetTeleportState())
    {
        GObjPC_SendError(pPC, MSG_LOGOUT_ACK, LOGOUT_ERR_TELEPORT);
        pMsg->SkipRemaining();
        return;
    }
    GObjPC_Logout(pPC, TRUE);
    BYTE byMode = pMsg->ReadForwardOnly<BYTE>();
    CMsg* pAns = pPC->AllocMsgForPeer(MSG_LOGOUT_ACK);
    BYTE byCountdown = (BYTE)pPC->m_adw2018[5];
    BYTE byResult = 1;
    pAns->WriteBytes(&byResult, 1);
    pAns->WriteBytes(&byCountdown, 1);
    pAns->WriteBytes(&byMode, 1);
    pPC->SendMsgToPeer(pAns);
}
