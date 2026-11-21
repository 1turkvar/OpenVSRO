#include "GameServer/GObjPC.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "GameServer/FleaMarket.h"              // GObjPC_IsFMarketOwner
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GCharAbnormalStatusMgr.h"
#include "GameServer/GCharAutoCommandActor.h"
#include "GameServer/GItemExpendableUse.h"      // GameWorldMgr_Sub5F6C90
#include "GameServer/GObjCombat.h"
#include "GameServer/GObjCOS_Summoned.h"        // PC_ReleaseCOS
#include "GameServer/GObjPCProvidedA.h"         // GObjPC_CloseOwnFMarket / _LeaveFMarket
#include "GameServer/GObjPCState.h"
#include "GameServer/GObjPC_Basic.h"            // GObjPC_ResetOnDie
#include "GameServer/GObjPC_Calls.h"            // GObjPC_TerminateMenu
#include "GameServer/GObjPC_Teleport.h"         // GObjPC_OnTeleportCancelReq
#include "GameServer/LogBuilder.h"
#include "GameServer/TradeMgr.h"

// GObjPC_Combat.cpp: the death, damage and attack check slots of the player (306 / 307,
// 317 / 318, 394 / 395) and the new check slots 401 .. 411 (GObjCombat.h).

namespace
{

// The part of slots 306 / 307 that leaves the ride, the teleport and the commands.
void LeaveRideAndTeleport(CGObjPC* pPC)
{
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 20, pPC->m_dwLastAttackerID, 0);
    DWORD dwRideID = pPC->m_COSManager.GetRideID();                     // sub_4FD7E0
    if (dwRideID)
    {
        DWORD dwReason = 2;
        PC_ReleaseCOS(&dwReason, 1, 0, pPC, dwRideID);
    }
    if (pPC->GetTeleportState())
    {
        CMsg msg;
        msg.Reset(0);
        msg.SetOpcode(0x705B);
        GObjPC_OnTeleportCancelReq(pPC, &msg);                          // sub_513EA0
    }
}

// The stall, then the trade / menu / market state (byte 6 of the state block) of a dying
// player. bOpenMarket: state 9 ends the open market search (slot 306 only).
void LeaveTradeStates(CGObjPC* pPC, BOOL bOpenMarket)
{
    if (GObjPC_IsFMarketOwner(pPC))
        GObjPC_CloseOwnFMarket(pPC, 0x3C0E);
    else
        GObjPC_LeaveFMarket(pPC);
    BYTE byState = pPC->m_pLifeState[6];
    if (!byState)
        return;
    switch (byState)
    {
    case 1:
    case 2:
    case 7:
        if (pPC->m_dwTradeID)
        {
            GetSingleton_CTradeMgr()->CloseTradeSession(pPC->m_dwGameID, pPC->m_dwTradeID,
                                                        0x182B);
            pPC->m_dwTradeID = 0;
        }
        break;
    case 4:
        break;
    case 5:
    case 6:
        GObjPC_TerminateMenu(pPC);
        break;
    case 9:
        if (bOpenMarket)
        {
            GObjPC_EndOpenMarketSearch(pPC);
            break;
        }
        // BUG(GS-890): slot 307 has no case 9: a player who dies in a siege world while
        // searching the open market asserts and stays in the search.
        BSAssertFail();
        break;
    default:
        BSAssertFail();
        break;
    }
}

// The death notice (0x3011): the low byte of +0x1CB4.
BOOL SendDeathNotice(CGObjPC* pPC)
{
    CMsg* pMsg = pPC->AllocMsgForPeer(0x3011);
    pMsg->WriteBytes(&pPC->m_dw1CB4, 1);
    return pPC->SendMsgToPeer(pMsg);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The death slots

// CGObjPC::vf306 (0x529B10): the death point (outside the worlds of sub_5F6C90), the ride, the
// commands, the stall and the trade states; a mounted body mode ends; saved, the death notice.
int CGObjPC::DieDefault()
{
    if (GetLifeState() != 1)
        return 0;
    CGameWorldMgr* pWorldMgr = GetSingleton_CGameWorldMgr();
    GOBJ_POSITION pos;
    GetWorldID(&pos);
    if (!GameWorldMgr_Sub5F6C90(pWorldMgr, *(DWORD*)&pos))
        GObjPC_SaveDeathPoint(this);                                    // sub_4E0330
    GObjPC_ResetOnDie(this);                                            // sub_4E67B0
    LeaveRideAndTeleport(this);
    // +0x22A0 survives the stop of the skill block only while slot 360 is set.
    DWORD dwKeep = 0;
    if (m_SkillBlock.m_dw214 && m_dw22A0)
        dwKeep = m_dw22A0;
    m_AutoCommandActor.Stop(1);                                         // sub_4AD320
    m_SkillBlock.Stop(1);                                               // sub_59FF80
    m_dw22A0 = dwKeep;
    GObjPC_SetStateByte0D(0, this);
    LeaveTradeStates(this, 1);
    CGObjChar::DieDefault();
    if (GetBodyMode() == 1)
        SetBodyMode(0, 0xFF, 0.0f, 0);
    BackupData(-1, 0);
    m_AbnormalStatus.SetClearPending(1);
    return SendDeathNotice(this);
}

// CGObjPC::vf307 (0x52CDB0): the death point always; the stall of a revive after 180 ticks of
// slot 416 (+0x1CD4).
int CGObjPC::DieInSiege()
{
    if (GetLifeState() != 1)
        return 0;
    GObjPC_SaveDeathPoint(this);
    GObjPC_ResetOnDie(this);
    LeaveRideAndTeleport(this);
    m_AutoCommandActor.Stop(1);
    m_SkillBlock.Stop(1);
    m_AbnormalStatus.SetClearPending(1);
    GObjPC_SetStateByte0D(0, this);
    LeaveTradeStates(this, 0);
    CGObjChar::DieInSiege();
    BackupData(-1, 0);
    BOOL bResult = SendDeathNotice(this);
    m_dw1CD4 = 180;
    return bResult;
}

// ---------------------------------------------------------------------------------------------
// The damage slots

// CGObjPC::vf317 / vf318 (0x52AA30 / 0x52D860): the player is attacked (by the owner of an
// attacking COS), then CGObjChar's.
int CGObjPC::TakeDamageDefault(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = (CGObjChar*)nArg1;
    if (pAttacker == this)
        return 0;
    if (pAttacker)
    {
        if (pAttacker->IsCOS())
            pAttacker = ((CGObjCOS*)pAttacker)->m_pOwner;
        GObjPC_OnAttacked(pAttacker, this);                             // sub_4E1DF0
    }
    CGObjChar::TakeDamageDefault((int)pAttacker, nArg2, nArg3, nArg4, nArg5);
    return 0;
}

int CGObjPC::TakeDamageInSiege(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = (CGObjChar*)nArg1;
    if (pAttacker == this)
        return 0;
    if (pAttacker)
    {
        if (pAttacker->IsCOS())
            pAttacker = ((CGObjCOS*)pAttacker)->m_pOwner;
        GObjPC_OnAttacked(pAttacker, this);
    }
    CGObjChar::TakeDamageInSiege((int)pAttacker, nArg2, nArg3, nArg4, nArg5);
    return 0;
}
