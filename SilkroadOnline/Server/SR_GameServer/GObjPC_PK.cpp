#include "SR_GameServer/GObjPC.h"

#include <stdlib.h>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/BattleArena.h"          // CBattleArenaManager::AreEnemies / WriteToStream
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/FlagWorld.h"
#include "SR_GameServer/Formulae.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GCharAbnormalStatusMgr.h"
#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GObjExtern.h"
#include "SR_GameServer/GObjPCProvidedA.h"
#include "SR_GameServer/GObjPCProvidedB.h"
#include "SR_GameServer/GObjPCState.h"
#include "SR_GameServer/GObjPC_Basic.h"        // GObjPC_CallController8
#include "SR_GameServer/GObjPC_Social.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/LogBuilder.h"

// GObjPC_PK.cpp: the damage between players: the PK partners of a player (the map +0x2030 of
// game ID -> {game ID, 20}), the relation groups of two players (siege, free battle, jobs,
// guild war, PK, flag world, battle arena) and whether one may attack the other, and the kill
// (PK penalty, the trijob experience of a kill).

namespace
{

typedef std::map<DWORD, PC_MAP2030_VALUE> PKMap;

// The partner gets 20 again, or is added with 20 (the code of sub_4E1DF0 / sub_4E25C0).
void RefreshPartner(CGObjPC* pPC, DWORD dwGameID)
{
    PKMap& map = pPC->m_map2030;
    PKMap::iterator it = map.lower_bound(dwGameID);
    // BUG(GS-673): the element at the lower bound is refreshed without comparing its key; a
    // missing partner refreshes the next larger one instead of being added.
    if (it == map.end())
    {
        PC_MAP2030_VALUE value;
        value.dw00 = dwGameID;
        value.dw04 = 20;
        map.insert(PKMap::value_type(dwGameID, value));
    }
    else
    {
        it->second.dw04 = 20;
    }
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The damage

// sub_4E1EF0 (player in eax; CGObjPC::vf415, sub_4E1DF0): a set +0x2178 is cleared and the game
// ID with the job state goes to the region (0x30CF).
void GObjPC_ClearState2178(CGObjPC* pPC)
{
    if (!pPC->m_dw2178)
        return;
    pPC->m_dw2178 = 0;
    CMsg* pMsg = GameMsg_Alloc(0x30CF);
    BYTE byJobState = pPC->GetJobState();
    pMsg->WriteBytes(&pPC->m_dwGameID, 4);
    pMsg->WriteBytes(&byJobState, 1);
    GObj_SendToRegion(pPC, pMsg);
}

// sub_4E1DF0 (attacker in eax, player pushed; CGObjPC / CGObjCOS slots 317 / 318): an attacker
// that is not the town guard sets byte 0x0D (1) and ends the state 0x13; a player attacker of a
// player in PK state 1 becomes his partner (20). Then sub_4E1EF0.
void GObjPC_OnAttacked(CGObjChar* pAttacker, CGObjPC* pPC)
{
    BOOL bTownGuard = FALSE;
    if (pAttacker)
        bTownGuard = pAttacker == GetSingleton_CGame()->m_pTownGuard;
    if (!bTownGuard)
    {
        GObjPC_SetStateByte0D(1, pPC);
        if (pPC->m_pLifeState[PC_STATE_13])
            GObjChar_4E0C60(pPC, 0);
    }
    if (pAttacker && pPC->m_pLifeState[PC_STATE_PK] == 1 && pAttacker->IsPC())
        RefreshPartner(pPC, pAttacker->m_dwGameID);
    GObjPC_ClearState2178(pPC);
}

// sub_4E2830 (player in edi, amount pushed; sub_4E1F60, sub_4E6820, the party shares): the
// trijob experience; a gain is scaled by the rate +0x2280 (nothing while it is 0). A changed
// value goes to the client (0x30E6: type, level, experience); slot 157 (0x400, 0).
void GObjPC_OffsetTrijobExp(CGObjPC* pPC, int nAmount)
{
    if (!nAmount)
        return;
    if (nAmount > 0)
    {
        float fRate = pPC->m_fDropRate;
        if (fRate == 0.0f)
            return;
        nAmount = (int)(fRate * nAmount);
    }
    void* pBlock = &pPC->m_Trijob;
    if (TrijobBlock_OffsetExp(pBlock, nAmount))
    {
        CMsg* pMsg = pPC->AllocMsgForPeer(0x30E6);
        DWORD dwExp = TrijobBlock_GetExp(pBlock);
        BYTE byLevel = TrijobBlock_GetLevel(pBlock);
        BYTE byType = TrijobBlock_GetType(pBlock);
        pMsg->WriteBytes(&byType, 1);
        pMsg->WriteBytes(&byLevel, 1);
        pMsg->WriteBytes(&dwExp, 4);
        pPC->SendMsgToPeer(pMsg);
    }
    pPC->BackupData(0x400, 0);
}

// sub_4E1F60 (the attack in eax; player, target, the object hit pushed; CGObjPC::vf322): the
// kill of a target. A player target by its PvP kind (the attack +0x5C, else sub_4E6590):
// kind 1 (job PvP) trijob experience (shared in a party) and, when a player itself was hit,
// slot 421 with 3 x the level value of the lower level (log 0x13 / 1); kind 3 (murder) of a
// living player outside the controller: TotalPK + 1, the penalty points from TotalPK, DailyPK
// by the level difference (log 0x13 / 3); kind 5 the guild (log 0x13 / 5). A thief monster of a
// hunter / trader or a hunter monster of a thief gives trijob experience.
void GObjPC_OnKill(const BYTE* pAttack, CGObjPC* pPC, CGObjChar* pTarget, CGObjChar* pHit)
{
    if (!pTarget)
        return;
    if (pTarget->IsPC() == 1)
    {
        DWORD dwKind;
        if (pAttack && *(const DWORD*)(pAttack + 0x5C))
            dwKind = *(const DWORD*)(pAttack + 0x5C);
        else
            dwKind = GObjPC_GetAbnormalPvPValue(pPC, pTarget);
        switch (dwKind)
        {
        case 1:
        {
            if (pPC->m_pParty)
            {
                Party_ShareTrijobExp(pPC, pPC->m_pParty, pTarget);
            }
            else
            {
                CFormulae* pFormulae = GetSingleton_CFormulae();
                GObjPC_OffsetTrijobExp(pPC, pFormulae->CalcLevelValueRate(pPC, pTarget));
            }
            if (pHit->IsPC() == 1)
            {
                BYTE byTargetLevel = pTarget->GetLevel();
                CGObjChar* pLower = pPC->GetLevel() < byTargetLevel ? (CGObjChar*)pPC : pTarget;
                int nLevel = pLower->GetLevel();
                const BYTE* pLevel =
                    GameReferenceData_GetLevelData(GetSingleton_CGameReferenceData(), nLevel);
                pPC->vf421((DWORD)pTarget, 3 * *(const DWORD*)(pLevel + 0x1C));
                GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0x13, (DWORD)pTarget, 1);
            }
            break;
        }
        case 3:
            if (pPC->GetCurHP() > 0)
            {
                if (!GObjPC_CallController8(pPC, (int)pTarget))
                {
                    GObjPC_OffsetTotalPK(1, pPC, FALSE);
                    int nTotalPK = ((CInstancePC*)pPC->m_pRecord)->TotalPK;
                    GObjPC_OffsetPKPenaltyPoint((nTotalPK + 1) / 2 * 1200, pPC);
                    int nDailyPK = 1;
                    int nDiff = (int)pTarget->GetLevel() - (int)pPC->GetLevel();
                    if (nDiff < 0)
                        nDailyPK = 2 * (abs(nDiff) / 5) + 1;
                    GObjPC_OffsetDailyPK(nDailyPK, pPC, TRUE);
                }
                GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0x13, (DWORD)pTarget, 3);
            }
            break;
        case 5:
            GetSingleton_CGuildManager();
            GObjPC_GuildSub5C6FB0(pHit, pPC, pTarget);
            GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0x13, (DWORD)pTarget, 5);
            break;
        }
        return;
    }

    if ((pTarget->IsThiefMonster() && pPC->GetJobState() == 3) ||
        (pTarget->IsThiefMonster() && pPC->GetJobState() == 1) ||
        (pTarget->IsHunterMonster() && pPC->GetJobState() == 2))
    {
        if (pPC->m_pParty)
        {
            Party_ShareTrijobExp(pPC, pPC->m_pParty, pTarget);
            return;
        }
        if (!g_pFormulae)
            BSAssertFail();
        GObjPC_OffsetTrijobExp(pPC, g_pFormulae->CalcLevelValueRate(pPC, pTarget));
    }
}

// CGObjPC::vf322 (0x4E27C0): the player dealt damage to pTarget (a COS stands for its owner):
// a kill (dwArg2) goes to sub_4E1F60 with the attack dwArg3, a player becomes a PK partner
// (sub_4E25C0 with 1), byte 0x0D gets 1 and the state 0x13 ends.
void CGObjPC::OnDamageDealt(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3)
{
    CGObjChar* pHit = (CGObjChar*)dwArg1;
    if (!pHit)
        return;
    CGObjChar* pTarget = pHit;
    if (pHit->IsCOS())
        pTarget = *(CGObjChar**)((BYTE*)pHit + 0x1CD8);
    if (!pTarget)
        return;
    if (dwArg2)
        GObjPC_OnKill((const BYTE*)dwArg3, this, pTarget, pHit);
    if (pTarget->IsPC())
        GObjPC_OnAttackPC(this, pTarget, 1);
    GObjPC_SetStateByte0D(1, this);
    if (m_pLifeState[PC_STATE_13])
        GObjChar_4E0C60(this, 0);
}

// ---------------------------------------------------------------------------------------------
// The relation of two players

// sub_4E2260 (__stdcall; sub_4E2200, sub_4E25C0, sub_58CC70): the relation groups of the
// player: 0x10 always, 8 in a guild with byte +0x44, 4 outside job state 4, 2 in a free battle
// team (1 .. 5), 1 in a siege world with a guild of sub_5C5760, 0x20 in a flag world (once its
// manager is 10 s old), 0x40 in a battle arena world. *pdwLast (when given) gets the last group
// set.
BYTE __stdcall GObjPC_GetRelationMask(CGObjPC* pPC, DWORD* pdwLast)
{
    void* pGuild = pPC->m_pGuildMember;
    BYTE byMask = 0x10;
    if (pdwLast)
        *pdwLast = 0x10;
    if (pGuild && *((BYTE*)pGuild + 0x44) > 0)
    {
        byMask = 0x18;
        if (pdwLast)
            *pdwLast = 8;
    }
    if (pPC->GetJobState() != 4)
    {
        byMask |= 4;
        if (pdwLast)
            *pdwLast = 4;
    }
    BYTE byTeam = pPC->m_byFreeBattleTeam;
    if (byTeam > 0 && byTeam <= 5)
    {
        byMask |= 2;
        if (pdwLast)
            *pdwLast = 2;
    }
    CGameWorldMgr* pWorldMgr = GetSingleton_CGameWorldMgr();
    GOBJ_POSITION pos;
    if (pWorldMgr->IsSiegeWorld(*(const DWORD*)pPC->GetWorldID(&pos)) && pGuild &&
        Guild_Sub5C5760(pGuild))
    {
        byMask |= 1;
        if (pdwLast)
            *pdwLast = 1;
    }
    if (!g_pFlagWorldManager)
        BSAssertFail();
    CFlagWorldManager* pFlagMgr = g_pFlagWorldManager;
    if (*(DWORD*)((BYTE*)pFlagMgr + 0x50) + 10000 <= GetTickCount())
    {
        if (!g_pFlagWorldManager)
            BSAssertFail();
        pFlagMgr = g_pFlagWorldManager;
        GOBJ_POSITION pos2;
        if (pFlagMgr->HasWorld((const DWORD*)pPC->GetWorldID(&pos2)))
        {
            byMask |= 0x20;
            if (pdwLast)
                *pdwLast = 0x20;
        }
    }
    if (!g_pBattleArenaManager)
        BSAssertFail();
    CBattleArenaManager* pArenaMgr = g_pBattleArenaManager;
    GOBJ_POSITION pos3;
    if (BattleArenaManager_HasWorld(pArenaMgr, (const DWORD*)pPC->GetWorldID(&pos3)))
    {
        byMask |= 0x40;
        if (pdwLast)
            *pdwLast = 0x40;
    }
    return byMask;
}

// sub_4E2730 (masks in al / cl, players in edi / esi): the first group both masks share in the
// order 1, 0x20, 0x40, 2, 4, 8 (8 also needs a guild war or the same guild), else 0x10.
int GObjPC_GetCommonRelation(BYTE byMaskA, BYTE byMaskB, CGObjPC* pA, CGObjPC* pB)
{
    if ((byMaskA & 1) && (byMaskB & 1))
        return 1;
    if ((byMaskA & 0x20) && (byMaskB & 0x20))
        return 0x20;
    if ((byMaskA & 0x40) && (byMaskB & 0x40))
        return 0x40;
    if ((byMaskA & 2) && (byMaskB & 2))
        return 2;
    if ((byMaskA & 4) && (byMaskB & 4))
        return 4;
    if ((byMaskA & 8) && (byMaskB & 8))
    {
        CGuildCommon* pGuild = (CGuildCommon*)pA->m_pGuildMember;
        if (pGuild->FindHostileEntry(GObjPC_GetGuildID(pB)) ||
            GObjPC_GetGuildID(pA) == GObjPC_GetGuildID(pB))
            return 8;
    }
    return 0x10;
}

// sub_4E23E0 (group in eax, players in edx / ecx, flag pushed): pA may attack pB in the group:
// 1 (siege) not in the same alliance or guild, 2 the abnormal check, 4 job enemies, 8 a hostile
// guild, 0x10 (PK) both from level 20 (flag 1: one has partners or PK state 2; else pB's PK
// state is 2), 0x20 / 0x40 the flag world / battle arena enemies; another group TRUE.
BOOL GObjPC_CanAttackInRelation(int nRelation, CGObjPC* pA, CGObjPC* pB, int nFlag)
{
    switch (nRelation)
    {
    case 1:
        if (GObjPC_GetAllianceID(pA))
        {
            DWORD dwAllianceB = GObjPC_GetAllianceID(pB);
            if (GObjPC_GetAllianceID(pA) == dwAllianceB)
                return FALSE;
        }
        {
            DWORD dwGuildB = GObjPC_GetGuildID(pB);
            if (GObjPC_GetGuildID(pA) == dwGuildB)
                return FALSE;
        }
        return TRUE;
    case 2:
        return GObjPC_CanDamageByAbnormal(pA, pB, 0);
    case 4:
        return GObjPC_IsJobEnemyOf(pA, pB);
    case 8:
        return GObjPC_IsHostileGuild(pB, pA);
    case 0x10:
        if (pA->GetLevel() < 20)
            return FALSE;
        if (pB->GetLevel() < 20)
            return FALSE;
        if (nFlag != 1)
            return pB->m_pLifeState[PC_STATE_PK] == 2;
        if (pA->m_map2030.size() != 0)
            return TRUE;
        if (pA->m_pLifeState[PC_STATE_PK] == 2)
            return TRUE;
        if (pB->m_map2030.size() != 0)
            return TRUE;
        if (pB->m_pLifeState[PC_STATE_PK] != 2)
            return FALSE;
        return TRUE;
    case 0x20:
        return GetSingleton_CFlagWorldManager()->Sub646160(pB, pA);
    case 0x40:
        return GetSingleton_CBattleArenaManager()->AreEnemies(pB, pA);
    default:
        return TRUE;
    }
}

// sub_4E2200 (pB in eax, pA in ecx; the skill target checks sub_58A020 ..): TRUE when the last
// groups of the two differ, else the attack check of their common group (flag 1).
BOOL GObjPC_IsHostileTo(CGObjPC* pB, CGObjPC* pA)
{
    DWORD dwLastA;
    DWORD dwLastB;
    BYTE byMaskA = GObjPC_GetRelationMask(pA, &dwLastA);
    BYTE byMaskB = GObjPC_GetRelationMask(pB, &dwLastB);
    int nRelation = GObjPC_GetCommonRelation(byMaskA, byMaskB, pA, pB);
    if (dwLastA != dwLastB)
        return TRUE;
    if (GObjPC_CanAttackInRelation(nRelation, pA, pB, 1))
        return TRUE;
    return FALSE;
}

// sub_4E25C0 (player in eax; other, flag pushed; CGObjPC::vf322, CheckSkillPreEngageCondition):
// a party member is dropped from the partners (the code of sub_4E2570); an attack the groups do
// not allow anyway (flag set; outside the controller, or with partners of the other) makes the
// other a partner (20) and a player in PK state 0 gets PK state 1.
void GObjPC_OnAttackPC(CGObjPC* pPC, CGObjChar* pOther, int nFlag)
{
    CGObjPC* pB = static_cast<CGObjPC*>(pOther);
    if (!pB || pPC == pB)
        return;
    if (pPC->m_pParty)
    {
        DWORD dwPartyB = GObjPC_GetPartyID(pB);
        if (GObjPC_GetPartyID(pPC) == dwPartyB)
        {
            // BUG(GS-670): inlined sub_4E2570 (erased at the lower bound without a key compare).
            GObjPC_EraseFromMap2030(pPC, pB->m_dwGameID);
            return;
        }
    }
    BYTE byMaskA = GObjPC_GetRelationMask(pPC, NULL);
    BYTE byMaskB = GObjPC_GetRelationMask(pB, NULL);
    int nRelation = GObjPC_GetCommonRelation(byMaskA, byMaskB, pPC, pB);
    if (GObjPC_CanAttackInRelation(nRelation, pPC, pB, 0))
        return;
    if (!nFlag)
        return;
    if (GObjPC_CallController8(pPC, (int)pB) && pB->m_map2030.size() == 0)
        return;
    RefreshPartner(pPC, pB->m_dwGameID);
    if (pPC->m_pLifeState[PC_STATE_PK] == 0)
        GObjPC_SetPKState(pPC, 1);
}
