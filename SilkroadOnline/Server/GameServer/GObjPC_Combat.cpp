#include "GameServer/GObjPC.h"

#include <list>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/MassiveMsg.h"     // g_pBSNet
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "GameServer/AQCharData.h"              // GObjPC_GetGuildID
#include "GameServer/AQSiege.h"                 // SiegeFortressMgr_FindFortress
#include "GameServer/FleaMarket.h"              // GObjPC_IsFMarketOwner
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GCharAbnormalStatusMgr.h"
#include "GameServer/GCharAutoCommandActor.h"
#include "GameServer/GItemExpendable.h"         // GameObjIDAllocator_CanSee, the alliance IDs
#include "GameServer/GItemExpendableUse.h"      // GameWorldMgr_Sub5F6C90
#include "GameServer/GObjCombat.h"
#include "GameServer/GObjCOS.h"                 // GObjPC_GetTrijobValue
#include "GameServer/GObjCOS_Summoned.h"        // PC_ReleaseCOS
#include "GameServer/GObjPCProvidedA.h"         // GObjPC_CloseOwnFMarket / _LeaveFMarket
#include "GameServer/GObjPCState.h"
#include "GameServer/GObjPC_Basic.h"            // GObjPC_ResetOnDie
#include "GameServer/GObjPC_Calls.h"            // GObjPC_TerminateMenu
#include "GameServer/GObjPC_MakeStuff.h"        // GObjPC_ExecuteMakeStuff / _ExecuteSocketInsert
#include "GameServer/GObjPC_Social.h"           // the guild, job, arena and flag world checks
#include "GameServer/GObjPC_Teleport.h"         // GObjPC_OnTeleportCancelReq
#include "GameServer/GObjSiegeObject.h"
#include "GameServer/GObjSiegeStruct.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/MainProcess.h"            // the teenage flag of the shard
#include "GameServer/MakeStuff.h"              // GObjPC_ContinueMakeStuff
#include "GameServer/TradeMgr.h"

// GObjPC_Combat.cpp: the death, damage and attack check slots of the player (306 / 307,
// 317 / 318, 394 / 395), the new check slots 401 .. 413 (GObjCombat.h) and the tick slots
// 415 .. 418.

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
// The death slots. A player not in life state 1 leaves GetLifeState's eax (the high bytes of a
// pointer and the state; 0 here).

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
// attacking COS), then CGObjChar's. The player itself as the attacker leaves the caller's eax
// (0 here).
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
    return CGObjChar::TakeDamageDefault((int)pAttacker, nArg2, nArg3, nArg4, nArg5);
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
    return CGObjChar::TakeDamageInSiege((int)pAttacker, nArg2, nArg3, nArg4, nArg5);
}

// ---------------------------------------------------------------------------------------------
// The attack checks of the player (394 default, 395 siege; GObjCombat.h)

namespace
{

BOOL Refuse(WORD* pwError, WORD wError)
{
    *pwError = wError;
    return 0;
}

// The PK region test: byte 2 of the region data (+0x128 -> +0x10).
BYTE Region_AllowsPK(void* pRegion)
{
    return *(*(BYTE**)((BYTE*)pRegion + 0x10) + 2);
}

// sub_52B760 (target in edi, player in esi; slot 394): a hunter (job state 2) may not attack a
// trader (1) of trijob state 1 and value 1 at most who carries trade goods (0x3024), nor such a
// trader a hunter (0x3006).
BOOL CheckTraderAgainstHunter(CGObjPC* pTarget, CGObjPC* pPC, WORD* pwError)
{
    if (pPC->GetJobState() == 2 && pTarget->GetJobState() == 1)
    {
        if (pTarget->IHaveTradeItem() && TrijobBlock_Sub60E4D0(&pTarget->m_Trijob) == 1 &&
            GObjPC_GetTrijobValue(pTarget) <= 1)
            return Refuse(pwError, 0x3024);
    }
    else if (pPC->GetJobState() == 1 && pTarget->GetJobState() == 2 && pPC->IHaveTradeItem() &&
             TrijobBlock_Sub60E4D0(&pPC->m_Trijob) == 1 && GObjPC_GetTrijobValue(pPC) <= 1)
    {
        return Refuse(pwError, 0x3006);
    }
    return 1;
}

} // namespace

// CGObjPC::vf394 (0x5293A0): a COS target is checked itself, then its owner. Players: not the
// own COS (0x3006), both in a PK region (0x3009 without a region, 0x3018), not a party member
// (0x3022), not in the map +0x2030 total 1 (0x3009); a damage tick, a hostile guild, the job
// enemies, the controller's slot 8 and the self-defence map +0x2030 allow the attack; then the
// teenage server (0x3025), the flags and the PK limits (level 20, the penalty points 200000, the
// daily PK 15). Monsters by the job state (traders and the PK state 3 spare the hunter
// monsters, hunters the thief monsters, state 4 both); siege objects and structures pass.
int CGObjPC::CheckAttackableDefault(int nArg1, int nArg2, int nArg3)
{
    CGObjChar* pTarget = (CGObjChar*)nArg1;
    WORD* pwError = (WORD*)nArg3;
    if (!pTarget)
        return Refuse(pwError, 0x3006);
    if (pTarget->IsCOS() == 1)
    {
        if (!CGObjChar::CheckAttackableDefault((int)pTarget, nArg2, nArg3))
            return 0;
        pTarget = ((CGObjCOS*)pTarget)->m_pOwner;
    }
    if (!pTarget)
        return Refuse(pwError, 0x3006);
    if (!CGObjChar::CheckAttackableDefault((int)pTarget, nArg2, nArg3))
        return 0;
    if (pTarget->IsPC() == 1)
    {
        CGObjPC* pPC = (CGObjPC*)pTarget;
        if (GObjChar_IsSelfOrOwnCOS(this, pTarget))
            return Refuse(pwError, 0x3006);
        if (!m_pRegion || !pTarget->m_pRegion)
            return Refuse(pwError, 0x3009);
        if (!Region_AllowsPK(m_pRegion) || !Region_AllowsPK(pTarget->m_pRegion))
            return Refuse(pwError, 0x3018);
        if (m_pParty)
        {
            DWORD dwPartyID = GObjPC_GetPartyID(pTarget);
            if (GObjPC_GetPartyID(this) == dwPartyID)
                return Refuse(pwError, 0x3022);
        }
        if (GObjPC_IsMap2030Total1(pPC))                                // sub_4F14D0
            return Refuse(pwError, 0x3009);
        if (GObjPC_CanDamageByAbnormal(this, pTarget, 0) == 1)          // sub_4EB320
            return 1;
        if (!CheckTraderAgainstHunter(pPC, this, pwError))
            return 0;
        if (GObjPC_IsHostileGuild(pTarget, this) == 1)                  // sub_4EB390
            return 1;
        if (GetSingleton_CMainProcess()->m_ShardInfo.bTeenage)
            return Refuse(pwError, 0x3025);
        if (GObjPC_IsJobEnemyOf(this, pTarget))
            return 1;
        if ((nArg2 & 2) && m_pLifeState[0x0C] == 0 && pTarget->m_pLifeState[0x0C] == 1)
            return 0;
        if (GObjPC_CallController8(this, (int)pTarget))                 // sub_4EB590
        {
            if (m_dw2178 && GObjPC_IsJobEnemyOf(this, pTarget) == 1)
                return Refuse(pwError, 0x3019);
            return 1;
        }
        // BUG(GS-893): the self-defence entry is looked up with lower_bound and only compared
        // with end(): any target whose game ID is not above the highest attacker in the map
        // may be attacked without the PK checks.
        if (m_map2030.lower_bound(pTarget->m_dwGameID) != m_map2030.end())
            return 1;
        if (nArg2 & 1)
            return 0;
        if (GetLevel() < 20)
            return Refuse(pwError, 0x3016);
        if (pTarget->GetLevel() < 20)
            return Refuse(pwError, 0x3017);
        CInstancePC* pRecord = (CInstancePC*)m_pRecord;
        if (pRecord->PKPenaltyPoint >= 200000)
            return Refuse(pwError, 0x3015);
        if ((char)pRecord->DailyPK >= 15)
            return Refuse(pwError, 0x3014);
        return 1;
    }
    if (pTarget->IsNPCNPC())
        return Refuse(pwError, 0x3006);
    if (!pTarget->IsMonster())
    {
        if (pTarget->IsSiegeStruct() || pTarget->IsSiegeObject())
            return 1;
        return Refuse(pwError, 0x3006);
    }
    switch (GetJobState())
    {
    case 1:
    case 3:
        if (!pTarget->IsHunterMonster())
            return 1;
        return Refuse(pwError, 0x3006);
    case 2:
        if (!pTarget->IsThiefMonster())
            return 1;
        return Refuse(pwError, 0x3006);
    case 4:
        if (pTarget->IsThiefMonster() || pTarget->IsHunterMonster())
            return Refuse(pwError, 0x3006);
        return 1;
    default:
        return 1;
    }
}

// CGObjPC::vf395 (0x52BF90): outside a siege slot 394 (no siege structure or object, 0x3041).
// During a siege, in the fortress of the world: a structure takes only the basic attack of the
// weapon (0x3006); the owner guild and its alliance may not attack it (type 5 0x303E, a type 5
// of level 0 0x3044, type 3 in a state 0x3042, others 0x303F); the gate (type 1) only while the
// fortress allows (0x3040, 0x3046). Siege objects of the own guild / alliance 0x303C, type 2 by
// the basic attack, else in sight (0x3042). Players and COS of the own guild / alliance
// 0x303C, party members 0x3022, a COS in sight (0x3042, no owner too). Anything else: slot 394.
int CGObjPC::CheckAttackableInSiege(int nArg1, int nArg2, int nArg3)
{
    CGObjChar* pTarget = (CGObjChar*)nArg1;
    WORD* pwError = (WORD*)nArg3;
    if (!SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()))
    {
        if (!pTarget->IsSiegeStruct() && !pTarget->IsSiegeObject())
            return CGObjPC::CheckAttackableDefault(nArg1, nArg2, nArg3);
        return Refuse(pwError, 0x3041);
    }
    CGameWorldMgr* pWorldMgr = GetSingleton_CGameWorldMgr();
    CSiegeFortressMgr* pSiegeMgr = GetSingleton_CSiegeFortressMgr();
    GOBJ_POSITION pos;
    GetWorldID(&pos);
    DWORD dwFortressID = GameWorldMgr_OnLoginInSiegeWorld(pWorldMgr, (WORD)*(DWORD*)&pos);
    CSiegeFortress* pFortress = SiegeFortressMgr_FindFortress(pSiegeMgr, dwFortressID);
    if (!pFortress)
        return 0;

    if (pTarget->IsSiegeStruct())
    {
        CGObjSiegeStruct* pStruct = (CGObjSiegeStruct*)pTarget;
        DWORD dwSkillID = *(DWORD*)((BYTE*)this + 0xD1C);
        if (SkillBlock_GetBasicAttackSkillID(&m_SkillBlock) != dwSkillID)
            return Refuse(pwError, 0x3006);
        if (pStruct->GetOwnerGuildID())
        {
            CGuild* pGuild = GuildManager_FindGuild(GetSingleton_CGuildManager(),
                                                    pStruct->GetOwnerGuildID());
            if (!pGuild)
            {
                BSAssertFail();
                return Refuse(pwError, 0x3042);
            }
            if (pStruct->IsSiegeStructType5())
            {
                DWORD dwGuildID = pStruct->GetOwnerGuildID();
                if (dwGuildID == GObjPC_GetGuildID(this))
                    return Refuse(pwError, 0x303E);
                if (GObjPC_GetAllianceID(this))
                {
                    DWORD dwAllianceID = Guild_GetAllianceID(pGuild);
                    if (GObjPC_GetAllianceID(this) == dwAllianceID)
                        return Refuse(pwError, 0x303E);
                }
                if (!pStruct->GetLevel())
                    return Refuse(pwError, 0x3044);
            }
            else if (pStruct->IsSiegeStructType3())
            {
                if (pStruct->GetState())
                    return Refuse(pwError, 0x3042);
            }
            else
            {
                DWORD dwGuildID = pStruct->GetOwnerGuildID();
                if (dwGuildID == GObjPC_GetGuildID(this))
                    return Refuse(pwError, 0x303F);
                if (GObjPC_GetAllianceID(this))
                {
                    DWORD dwAllianceID = Guild_GetAllianceID(pGuild);
                    if (GObjPC_GetAllianceID(this) == dwAllianceID)
                        return Refuse(pwError, 0x303F);
                }
            }
        }
        if (pStruct->IsSiegeStructType1())
        {
            if (SiegeFortress_GetDword0C(pFortress))
                return Refuse(pwError, 0x3040);
            GetWorldID(&pos);
            if (!GameWorldMgr_Sub5F89E0(GetSingleton_CGameWorldMgr(), *(DWORD*)&pos))
                return Refuse(pwError, 0x3046);
        }
        return 1;
    }

    if (pTarget->IsSiegeObject())
    {
        CGObjSiegeObject* pObject = (CGObjSiegeObject*)pTarget;
        if (pObject->GetOwnerGuildID())
        {
            CGuild* pGuild = GuildManager_FindGuild(GetSingleton_CGuildManager(),
                                                    pObject->GetOwnerGuildID());
            if (!pGuild)
            {
                BSAssertFail();
                return Refuse(pwError, 0x3042);
            }
            DWORD dwGuildID = pObject->GetOwnerGuildID();
            if (dwGuildID == GObjPC_GetGuildID(this))
                return Refuse(pwError, 0x303C);
            if (GObjPC_GetAllianceID(this))
            {
                DWORD dwAllianceID = Guild_GetAllianceID(pGuild);
                if (GObjPC_GetAllianceID(this) == dwAllianceID)
                    return Refuse(pwError, 0x303C);
            }
        }
        if (pObject->IsSiegeObjectType2())
        {
            DWORD dwSkillID = *(DWORD*)((BYTE*)this + 0xD1C);
            if (SkillBlock_GetBasicAttackSkillID(&m_SkillBlock) == dwSkillID)
                return 1;
            return Refuse(pwError, 0x3006);
        }
        if (GameObjIDAllocator_CanSee(g_pCC387C, (GOBJ_PLACE*)&m_WorldContext.m_dw08,
                                      (GOBJ_PLACE*)&pTarget->m_WorldContext.m_dw08, 1))
            return 1;
        return Refuse(pwError, 0x3042);
    }

    if (pTarget->IsPC())
    {
        if (GObjChar_IsSafeBodyMode(this, pTarget))
            return Refuse(pwError, 0x3020);
        if (GObjPC_GetAllianceID(this))
        {
            DWORD dwAllianceID = GObjPC_GetAllianceID((CGObjPC*)pTarget);
            if (GObjPC_GetAllianceID(this) == dwAllianceID)
                return Refuse(pwError, 0x303C);
        }
        DWORD dwGuildID = GObjPC_GetGuildID((CGObjPC*)pTarget);
        if (GObjPC_GetGuildID(this) == dwGuildID)
            return Refuse(pwError, 0x303C);
        if (m_pParty)
        {
            DWORD dwPartyID = GObjPC_GetPartyID(pTarget);
            if (GObjPC_GetPartyID(this) == dwPartyID)
                return Refuse(pwError, 0x3022);
        }
        return 1;
    }

    if (pTarget->IsCOS())
    {
        CGObjPC* pOwner = (CGObjPC*)((CGObjCOS*)pTarget)->m_pOwner;
        if (!pOwner)
            return Refuse(pwError, 0x3042);
        DWORD dwGuildID = GObjPC_GetGuildID(pOwner);
        if (dwGuildID == GObjPC_GetGuildID(this))
            return Refuse(pwError, 0x303C);
        if (GObjPC_GetAllianceID(this))
        {
            DWORD dwAllianceID = GObjPC_GetAllianceID(pOwner);
            if (GObjPC_GetAllianceID(this) == dwAllianceID)
                return Refuse(pwError, 0x303C);
        }
        if (!GameObjIDAllocator_CanSee(g_pCC387C, (GOBJ_PLACE*)&m_WorldContext.m_dw08,
                                       (GOBJ_PLACE*)&pTarget->m_WorldContext.m_dw08, 1))
            return Refuse(pwError, 0x3042);
        return 1;
    }
    return CGObjPC::CheckAttackableDefault(nArg1, nArg2, nArg3);
}

// ---------------------------------------------------------------------------------------------
// The new check slots of the player (401 .. 411). The targets are CGObjChar*, the WORD error
// out where there is one.

// CGObjPC::vf401 (0x529770, slot 402 0x52CA40 jumps to it): a player target must be in the job
// state 4 exactly when this player is (0x3027).
int CGObjPC::vf401(DWORD dwArg1, DWORD dwArg2)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    WORD* pwError = (WORD*)dwArg2;
    *pwError = 0;
    if (!pTarget)
        return Refuse(pwError, 0x3006);
    if (pTarget->IsPC() == 1)
    {
        BOOL bJob = GetJobState() == 4;
        if (bJob != (pTarget->GetJobState() == 4))
            return Refuse(pwError, 0x3027);
    }
    return 1;
}

int CGObjPC::vf402(DWORD dwArg1, DWORD dwArg2)
{
    return CGObjPC::vf401(dwArg1, dwArg2);
}

// CGObjPC::vf403 (0x52B6D0): both of level 20 and not the own COS; a monster, an attacker of
// the player (map +0x2030), a murderer (byte 0x0C 2), a job enemy or a member of a hostile
// guild.
int CGObjPC::vf403(DWORD dwArg1)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    if (GetLevel() >= 20 && pTarget->GetLevel() >= 20 && !GObjChar_IsSelfOrOwnCOS(this, pTarget))
    {
        if (pTarget->IsMonster())
            return 1;
        if (((CGObjPC*)pTarget)->m_map2030.size())
            return 1;
        if (pTarget->m_pLifeState[0x0C] == 2)
            return 1;
        if (GObjPC_IsJobEnemyOf(this, pTarget))
            return 1;
        if (m_pGuildMember &&
            ((CGuildCommon*)m_pGuildMember)->IsHostileGuild(
                GObjPC_GetGuildID((CGObjPC*)pTarget)) == 1)
            return 1;
    }
    return 0;
}

// CGObjPC::vf404 (0x52DA50): not the own COS; a monster, an attacker of the player or a
// murderer; else not of the alliance or the guild, and only during a siege.
int CGObjPC::vf404(DWORD dwArg1)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    if (GObjChar_IsSelfOrOwnCOS(this, pTarget))
        return 0;
    if (pTarget->IsMonster() || ((CGObjPC*)pTarget)->m_map2030.size() ||
        pTarget->m_pLifeState[0x0C] == 2)
        return 1;
    if (GObjPC_GetAllianceID(this))
    {
        DWORD dwAllianceID = GObjPC_GetAllianceID((CGObjPC*)pTarget);
        if (GObjPC_GetAllianceID(this) == dwAllianceID)
            return 0;
    }
    DWORD dwGuildID = GObjPC_GetGuildID((CGObjPC*)pTarget);
    if (GObjPC_GetGuildID(this) == dwGuildID)
        return 0;
    return SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr());
}

// CGObjPC::vf405 (0x52BC10): not the own COS, a flag world running; a monster, or the two are
// enemies in the flag world.
int CGObjPC::vf405(DWORD dwArg1)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    if (GObjChar_IsSelfOrOwnCOS(this, pTarget))
        return 0;
    if (!FlagWorldManager_GetState(GetSingleton_CFlagWorldManager()))
        return 0;
    if (pTarget->IsMonster())
        return 1;
    return FlagWorldManager_Sub646160(pTarget, this, GetSingleton_CFlagWorldManager());
}

// CGObjPC::vf406 (0x52BC90): the flag world attack check (0x3006, 0x3020).
int CGObjPC::vf406(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    WORD* pwError = (WORD*)dwArg3;
    if (!pTarget)
        return Refuse(pwError, 0x3006);
    if (!FlagWorldManager_GetState(GetSingleton_CFlagWorldManager()))
        return 0;
    if (GObjChar_IsSafeBodyMode(this, pTarget))
        return Refuse(pwError, 0x3020);
    if (pTarget->IsMonster())
        return 1;
    if (pTarget->IsNPCNPC())
        return Refuse(pwError, 0x3006);
    return FlagWorldManager_Sub646160(pTarget, this, GetSingleton_CFlagWorldManager());
}

// CGObjPC::vf407 (0x52BD70): not enemies in the flag world, then slot 401.
int CGObjPC::vf407(DWORD dwArg1, DWORD dwArg2)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    if (!pTarget)
        return 0;
    if (FlagWorldManager_Sub646160(pTarget, this, GetSingleton_CFlagWorldManager()))
        return 0;
    return vf401(dwArg1, dwArg2);
}

// CGObjPC::vf409 (0x528F30, slot 413 too, __stdcall): 0x18A2.
int CGObjPC::vf409(DWORD dwArg1, DWORD dwArg2)
{
    return Refuse((WORD*)dwArg2, 0x18A2);
}

int CGObjPC::vf413(DWORD dwArg1, DWORD dwArg2)
{
    return Refuse((WORD*)dwArg2, 0x18A2);
}

// CGObjPC::vf410 (0x528CF0): not the own COS, in an arena world (sub_6676C0); a monster, or the
// two are enemies in the arena.
int CGObjPC::vf410(DWORD dwArg1)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    if (!pTarget || GObjChar_IsSelfOrOwnCOS(this, pTarget))
        return 0;
    CBattleArenaManager* pMgr = GetSingleton_CBattleArenaManager();
    GOBJ_POSITION pos;
    if (!BattleArenaManager_HasWorld(pMgr, (const DWORD*)pTarget->GetWorldID(&pos)))
        return 0;
    if (pTarget->IsMonster())
        return 1;
    return BattleArenaManager_Sub669C80(pTarget, this, GetSingleton_CBattleArenaManager()) != 0;
}

// CGObjPC::vf411 (0x528E90): in an arena world (sub_667700), not enemies in the arena (0x3006),
// then slot 401.
int CGObjPC::vf411(DWORD dwArg1, DWORD dwArg2)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    WORD* pwError = (WORD*)dwArg2;
    if (!pTarget)
        return Refuse(pwError, 0x3006);
    CBattleArenaManager* pMgr = GetSingleton_CBattleArenaManager();
    GOBJ_POSITION pos;
    if (!BattleArenaManager_Sub667700(pMgr, (const DWORD*)pTarget->GetWorldID(&pos)))
        return Refuse(pwError, 0x3006);
    if (BattleArenaManager_Sub669C80(pTarget, this, GetSingleton_CBattleArenaManager()))
        return Refuse(pwError, 0x3006);
    return vf401(dwArg1, dwArg2);
}

// ---------------------------------------------------------------------------------------------
// The job mode checks of the siege world context controller and the trijob part

BOOL GObjPC_CanEnterJobMode(BYTE byJob, CGObjPC* pPC, WORD* pwError)
{
    if (byJob == 4)
    {
        *pwError = 1;
        return 0;
    }
    if (TrijobBlock_GetType(&pPC->m_Trijob) != byJob)                   // sub_60E040
        return Refuse(pwError, 0x189E);
    int nLength = lstrlenA(pPC->GetNickName());
    if (!nLength)
    {
        *pwError = 0x189F;
        return nLength;
    }
    if (Region_AllowsPK(pPC->m_pRegion))
        return Refuse(pwError, 0x18A2);
    if (GObjPC_GetPartyID(pPC) || pPC->m_dwPartyMatchingID)
        return Refuse(pwError, 0x18A0);
    *pwError = 1;
    return 1;
}

BOOL GObjPC_IsFreeForJobMode(CGObjPC* pPC)
{
    if (!pPC->m_pStall && pPC->GetLifeState() == 1)
    {
        BYTE* pState = pPC->m_pLifeState;
        if (!pState[6] && pState[7] != 1 && pState[7] != 3)
            return 1;
    }
    return 0;
}

BOOL SiegeWorldContext_RefuseJobMode(WORD* pwError)
{
    return Refuse(pwError, 0x18A2);
}

// ---------------------------------------------------------------------------------------------
// The tick slots of the player (415 .. 418)

namespace
{

// The answer of a stored alchemy job that a dead player loses (CGObjPC slot 415): the opcode
// of the kind, {1, 1} (kind 9 {1, 1, 9}); kinds 1 / 2 send an empty 0x3156.
void SendMakeStuffAbort(CGObjPC* pPC, BYTE byKind)
{
    CMsg* pMsg = NULL;
    BYTE byOne = 1;
    BYTE byNine = 9;
    switch (byKind)
    {
    case 1:
    case 2:
        pMsg = pPC->AllocMsgForPeer(0x3156);
        break;
    case 3:
    case 8:
    case 6:
        pMsg = pPC->AllocMsgForPeer(0xB150);
        pMsg->WriteBytes(&byOne, 1);
        pMsg->WriteBytes(&byOne, 1);
        break;
    case 4:
    case 5:
        pMsg = pPC->AllocMsgForPeer(0xB151);
        pMsg->WriteBytes(&byOne, 1);
        pMsg->WriteBytes(&byOne, 1);
        break;
    case 7:
        pMsg = pPC->AllocMsgForPeer(0x34A8);
        pMsg->WriteBytes(&byOne, 1);
        pMsg->WriteBytes(&byOne, 1);
        break;
    case 9:
        pMsg = pPC->AllocMsgForPeer(0xB16A);
        pMsg->WriteBytes(&byOne, 1);
        pMsg->WriteBytes(&byOne, 1);
        pMsg->WriteBytes(&byNine, 1);
        break;
    default:
        BSAssertFail();
        return;
    }
    if (pMsg)
        pPC->SendMsgToPeer(pMsg);
}

} // namespace

// CGObjPC::vf415 (0x52AA90; the tick of 1 s): the counters +0x2180 / +0x203C / +0x2178, the
// attackers of the self-defence map +0x2030 (the countdown +4 of each; a party member's entry
// ends at once) and the PK state from them, the session time of state 0x11 4 (+0x202C: at 0
// the shard manager gets 0x7808 {0x300A, JID} and the player is cut, reason 4), the potions, the
// timed jobs, event 24, the stored alchemy job (+0x2210: lost by a dead player, run at the third
// tick), and the berserk bonus of a party with the flags 1 | 2: a member within 200 in body mode
// 1 with a hwan level turns the bonus (state byte 5) on.
int CGObjPC::vf415()
{
    if (m_dw2180)
        m_dw2180--;

    int nMinCount = 1000000;
    std::map<DWORD, PC_MAP2030_VALUE>::iterator it = m_map2030.begin();
    while (it != m_map2030.end())
    {
        --it->second.dw04;
        if (m_pParty)
        {
            CGObjChar* pAttacker = Game_FindObjectByID(it->first);
            if (pAttacker)
            {
                DWORD dwPartyID = GObjPC_GetPartyID(pAttacker);
                if (GObjPC_GetPartyID(this) == dwPartyID)
                    it->second.dw04 = 0;
            }
        }
        int nCount = (int)it->second.dw04;
        if (nCount <= 0)
        {
            m_map2030.erase(it++);                                      // sub_4F3AB0
            continue;
        }
        if (nMinCount > nCount)
            nMinCount = nCount;
        ++it;
    }

    CInstancePC* pRecord = (CInstancePC*)m_pRecord;
    size_t nAttackers = m_map2030.size();
    if (nAttackers == 1)
    {
        if (nMinCount == 1)
        {
            if (pRecord->PKPenaltyPoint)
                GObjPC_SetPKState(this, 2);
            else
                GObjPC_SetPKState(this, 0);
            m_dw229C = 1;
        }
    }
    else if (m_dw229C)
    {
        ReleaseRelations();
        m_dw229C = 0;
    }
    else if (nAttackers == 0 && GetLifeState() != 2)
    {
        if (pRecord->PKPenaltyPoint)
            GObjPC_SetPKState(this, 2);
        else
            GObjPC_SetPKState(this, 0);
    }

    int n203C = (int)m_dw203C;
    if (n203C > 0)
    {
        m_dw203C = n203C - 1;
        if (n203C == 1)
            GObjPC_SetStateByte0D(0, this);
    }
    DWORD dw2178 = m_dw2178;
    if (dw2178)
    {
        m_dw2178 = dw2178 - 1;
        if (dw2178 == 1)
            GObjPC_ClearState2178(this);
    }

    if (m_pLifeState[0x11] == 4)
    {
        m_adw2018[5]--;
        if ((int)m_adw2018[5] <= 0)
        {
            CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
            pMsg->SetOpcode(0x7808);
            DWORD dwJID = GetJID();
            WORD wKind = 0x300A;
            pMsg->WriteBytes(&wKind, 2);
            pMsg->WriteBytes(&dwJID, 4);
            MainProcess_SendToShardManager(pMsg);
            GObjPC_Disconnect(this, 4);
        }
    }

    m_PotionRecovery.Tick();                                            // sub_49A510
    TimedJobManager_Update(&m_TimedJobMgr, 1.0f);
    RaiseEvent2(24, 0, this);

    if (m_MakeStuff.dw02 == 1)
    {
        if (GetLifeState() == 2)
        {
            SetCharacterState(15, 0);
            SendMakeStuffAbort(this, m_MakeStuff.by01);
            m_MakeStuff.Reset();                                        // sub_4DD990
        }
        if (m_MakeStuff.dw06 == 3)
        {
            switch (m_MakeStuff.by01)
            {
            case 1:
            case 2:
                GObjPC_ContinueMakeStuff(this);                         // sub_50A460
                break;
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
                GObjPC_ExecuteMakeStuff(this);                          // sub_506740
                break;
            case 9:
                GObjPC_ExecuteSocketInsert(this);                       // sub_5076A0
                break;
            default:
                BSAssertFail();
                break;
            }
        }
        if (m_MakeStuff.dw02 == 1)
            m_MakeStuff.dw06++;
    }

    BYTE* pParty = (BYTE*)m_pParty;
    if (pParty)
    {
        BYTE byFlags = pParty[0x10];
        if ((byFlags & 1) && (byFlags & 2))
        {
            // The members of the party (+0x14, the JID at +4 of each).
            std::list<BYTE*>& lstMember = *(std::list<BYTE*>*)(pParty + 0x14);
            BYTE bNear = 0;
            for (std::list<BYTE*>::iterator itMember = lstMember.begin();
                 itMember != lstMember.end(); ++itMember)
            {
                CGObjPC* pMember = Game_FindPCByJID(*(DWORD*)(*itMember + 4));
                if (pMember != this && pMember && GetBodyMode() == 1 && m_byHwanLevel &&
                    pMember->m_byHwanLevel && pMember->GetBodyMode() == 1 &&
                    GObj_IsInRange(pMember, this, 200.0f))
                    bNear = 1;
            }
            if (m_pLifeState[5] != bNear)
                return SetBodyMode(1, 0xFF, 0.0f, bNear);
            // The original leaves what the last test of the member loop had in eax (the list
            // head when the party is empty); 0 here.
            return 0;
        }
        // The party flags not set: eax is still the party.
        return (int)pParty;
    }
    if (m_pLifeState[5] == 1)
        return SetBodyMode(1, 0xFF, 0.0f, 0);
    // No party: eax is still the life state block.
    return (int)m_pLifeState;
}

// CGObjPC::vf416 (0x52D9B0; the tick of the siege world): slot 415; a dead player in a running
// siege returns to town after the 180 ticks of slot 307 (+0x1CD4), log 21 {2, 0}.
int CGObjPC::vf416()
{
    // The original returns the 0 of sub_62EB50 when no siege runs; else GetLifeState's eax (the
    // high bytes of a pointer and the state) or after the log (void here) 0.
    vf415();
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()) &&
        GetLifeState() == 2)
    {
        m_dw1CD4--;
        if ((int)m_dw1CD4 <= 0)
        {
            GObjChar_ReturnToTown(this, 0);                             // sub_4DF290
            GetSingleton_CLogBuilder()->LogChar(NULL, this, 21, 2, 0);
        }
    }
    return 0;
}

// CGObjPC::vf417 (0x52B030): event 14.
int CGObjPC::vf417()
{
    return RaiseEvent2(14, 0, this);
}

// CGObjPC::vf418 (0x52DA30): slot 417.
int CGObjPC::vf418()
{
    return vf417();
}
