// The death of a player (CGObjPC slot 311): the relation to the killer (sub_4E6590) picks the
// penalty: the trijob death (1), the experience / skill point loss and the item drop of a
// player killed by a player or a monster (3 .. 5), the siege death (6).

#include "SR_GameServer/GObjPC_Death.h"

#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "BSNet/NetEngineLog.h"
#include "SR_GameServer/Formulae.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GCharAbnormalStatusMgr.h"
#include "SR_GameServer/GObjExtern.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCState.h"         // GObjPC_OffsetTrijobExp
#include "SR_GameServer/GObjPC_Social.h"
#include "SR_GameServer/GObjPC_StorageMsg.h"    // Msg_WriteStorageUpdate
#include "SR_GameServer/GParamKeeper.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/StorageUpdate.h"

namespace
{

inline CInstancePC* PCRecord(CGObjPC* pPC)
{
    return (CInstancePC*)pPC->m_pRecord;
}

// The level row of a player (+0x1CB0): +0x08 the experience of the level, +0x1C the base of
// the death penalty.
inline __int64 LevelRow_GetExp(const BYTE* pRow)
{
    return *(const __int64*)(pRow + 0x08);
}

inline int LevelRow_GetPenaltyBase(const BYTE* pRow)
{
    return *(const int*)(pRow + 0x1C);
}

const char s_szGObjPCFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GObjPC.cpp";

// The CLAMP() log of the original (sub_96CDB0).
void ClampLog(double dMin, double dMax, int nLine)
{
    NetEngineLog(0x2000001, "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                 dMin, dMax, s_szGObjPCFile, nLine);
}

// The parameter that lowers the death penalty by its percent.
const WORD PARAM_DEATH_PENALTY_REDUCE = 0x101;

// The level from which a death costs experience.
const BYTE DEATH_PENALTY_MIN_LEVEL = 10;

// The rates of the experience loss (doubles of float constants in the original).
const double RATE_LOSS_PVP          = (double)0.004f;   // dbl_B46100
const double RATE_LOSS_NORMAL       = (double)0.02f;    // dbl_B45EC8
const double RATE_LOSS_MURDERER     = (double)0.06f;    // dbl_B460F8
const double RATE_THIEF_MONSTER     = 0.5;              // dbl_B45C50
const double RATE_SIEGE             = (double)0.2f;     // dbl_B45EE8

// The penalty points a murderer loses by dying (by the PvP value +0x1CB4).
const int PK_DEATH_LOSS_4           = 600;
const int PK_DEATH_LOSS_3           = 200;

// The penalty of nBase (at least 1, at most nLoss; a loss below 1 is logged at nLine) lowered
// by the percent of the reduce parameter; the rest is taken from the experience.
void ApplyExpPenalty(CGObjPC* pPC, int nBase, int nLoss, int nLine)
{
    if (nLoss >= 1)
    {
        if (nBase < 1)
            nBase = 1;
        else if (nBase >= nLoss)
            nBase = nLoss;
    }
    else
    {
        ClampLog(1.0, (double)nLoss, nLine);
        nBase = 1;
        if (nBase >= nLoss)
            nBase = nLoss;
    }
    int nReduce = (int)(pPC->m_Param.GetValue(PARAM_DEATH_PENALTY_REDUCE) / 100.0 * nBase);
    if (nReduce > 0)
        nBase -= nReduce;
    if (nBase > 0)
    {
        __int64 nExp = -nBase;
        pPC->OffsetExpPoint((int)pPC->m_dwGameID, (DWORD)nExp, (int)(nExp >> 32), 0, 0, 0);
    }
}

} // namespace

// CGObjPC::vf311 (0x4E67E0): a dead player (life state 2) gets the penalty of his killer (the
// ID +0x22A0, else the last attacker).
void CGObjPC::OnDeath(DWORD dwArg1)
{
    if (GetLifeState() != 2)
        return;
    DWORD dwKillerID = m_dw22A0;
    if (!dwKillerID)
    {
        dwKillerID = m_dwLastAttackerID;
        if (!dwKillerID)
            return;
    }
    GObjPC_ApplyDeathPenalty(this, Game_FindObjectByID(dwKillerID));
}

// sub_4E6EC0: the PvP value is kept in the byte +0x1CB4.
void GObjPC_ApplyDeathPenalty(CGObjPC* pPC, CGObjChar* pKiller)
{
    BYTE byValue = (BYTE)GObjPC_GetAbnormalPvPValue(pKiller, pPC);
    *(BYTE*)&pPC->m_dw1CB4 = byValue;
    switch (byValue)
    {
    case 1:
        GObjPC_TrijobDeathPenalty(pPC, pKiller);
        break;
    case 3:
    case 4:
    case 5:
        GObjPC_DeathPenalty(pKiller, pPC);
        break;
    case 6:
        GObjPC_SiegeDeathPenalty(pKiller, pPC);
        break;
    }
}

// sub_4E6820: the trijob experience lost (the level value of the player, sub_410370), then the
// experience of the lower of the two levels (6 x the penalty base) lowered by the reduce
// parameter.
void GObjPC_TrijobDeathPenalty(CGObjPC* pPC, CGObjChar* pKiller)
{
    if (!pKiller)
        return;
    CFormulae* pFormulae = g_pFormulae;
    if (!pFormulae)
        BSAssertFail();
    GObjPC_OffsetTrijobExp(pPC, -pFormulae->GetPCLevelValue(pPC));
    BYTE byKillerLevel = pKiller->GetLevel();
    BYTE byLevel;
    if (pPC->GetLevel() >= byKillerLevel)
        byLevel = pKiller->GetLevel();
    else
        byLevel = pPC->GetLevel();
    if (!g_pGameReferenceData)
        BSAssertFail();
    const BYTE* pRow = GameReferenceData_GetLevelData(g_pGameReferenceData, byLevel);
    // BUG(GS-690): the row is read also when there is none (NULL + 0x1C).
    int nBase = 6 * LevelRow_GetPenaltyBase(pRow);
    int nReduce = (int)(pPC->m_Param.GetValue(PARAM_DEATH_PENALTY_REDUCE) / 100.0 * nBase);
    if (nReduce > 0)
        nBase -= nReduce;
    if (nBase > 0)
    {
        __int64 nExp = -nBase;
        pPC->OffsetExpPoint((int)pPC->m_dwGameID, (DWORD)nExp, (int)(nExp >> 32), 0, 0, 0);
    }
}

// sub_4E6930: the chance of the item drop by the penalty points: 5 without, 30 below 4000, 50
// below 15000, 70 below 30000, else 100.
int GObjPC_GetDeathDropChance(CGObjPC* pPC)
{
    int nPoint = PCRecord(pPC)->PKPenaltyPoint;
    if (nPoint <= 0)
        return 5;
    if (nPoint < 4000)
        return 30;
    if (nPoint < 15000)
        return 50;
    return (nPoint >= 30000) ? 100 : 70;
}

// sub_4E6980: a player killer gets the experience of the victim (doubled for a murderer not
// killed in a guild war, PvP value 5). From level 11 the victim loses experience (by killer:
// player 0.4 % or 2 % for a murderer, monster 2 % or 6 % for a murderer, halved base for a thief
// monster) and, as a murderer, skill points (20 / 60); then the item drop by its chance. A
// murderer loses penalty points (600 / 200 for the PvP values 4 / 3) and a daily murder.
void GObjPC_DeathPenalty(CGObjChar* pKiller, CGObjPC* pPC)
{
    BOOL bNotGuildWar = *(BYTE*)&pPC->m_dw1CB4 != 5;
    BOOL bMurderer = PCRecord(pPC)->PKPenaltyPoint > 0;
    if (pKiller && pKiller->IsPC())
    {
        if (!g_pFormulae)
            BSAssertFail();
        int nExp = g_pFormulae->CalcPCExp(pPC, pKiller);
        if (bNotGuildWar && bMurderer)
            nExp += nExp;
        static_cast<CGObjPC*>(pKiller)->vf421((DWORD)pPC, (DWORD)nExp);
    }

    if (pPC->GetLevel() > DEATH_PENALTY_MIN_LEVEL)
    {
        int nSkillLoss = 0;
        if (pKiller)
        {
            const BYTE* pRow = (const BYTE*)pPC->m_dw1CB0;
            int nLoss;
            int nBase;
            if (pKiller->IsPC())
            {
                if (bNotGuildWar && bMurderer)
                {
                    nLoss = (int)((double)LevelRow_GetExp(pRow) * RATE_LOSS_NORMAL);
                    nBase = 100 * LevelRow_GetPenaltyBase(pRow);
                    nSkillLoss = 20;
                }
                else
                {
                    nLoss = (int)((double)LevelRow_GetExp(pRow) * RATE_LOSS_PVP);
                    nBase = 20 * LevelRow_GetPenaltyBase(pRow);
                }
            }
            else
            {
                if (bNotGuildWar && bMurderer)
                {
                    nLoss = (int)((double)LevelRow_GetExp(pRow) * RATE_LOSS_MURDERER);
                    nBase = 300 * LevelRow_GetPenaltyBase(pRow);
                    nSkillLoss = 60;
                }
                else
                {
                    nLoss = (int)((double)LevelRow_GetExp(pRow) * RATE_LOSS_NORMAL);
                    nBase = 100 * LevelRow_GetPenaltyBase(pRow);
                }
                if (pKiller->IsThiefMonster() == 1)
                    nBase = (int)((double)nBase * RATE_THIEF_MONSTER);
            }
            ApplyExpPenalty(pPC, nBase, nLoss, 6168);
        }

        int nSkillPoint = PCRecord(pPC)->RemainSkillPoint;
        if (nSkillLoss > 0 && nSkillPoint > 0)
        {
            if (nSkillPoint < nSkillLoss)
                nSkillLoss = nSkillPoint;
            if (nSkillLoss > 0)
                pPC->OffsetSkillPoint((DWORD)-nSkillLoss, 1);
        }

        int nChance = GObjPC_GetDeathDropChance(pPC);
        if (rand() % 101 <= nChance)
        {
            int nPoint = 0;
            if (bNotGuildWar)
                nPoint = PCRecord(pPC)->PKPenaltyPoint;
            BYTE bySlot = (BYTE)GStorage_RandomSelectNonEmptySlotForDeathPenalty(&pPC->m_Inventory,
                                                                                 nPoint);
            if (bySlot != 0xFF)
            {
                STORAGE_UPDATE update;
                update.m_byOperation = 0x17;
                update.m_bySrcSlot = bySlot;
                CMsg msg;
                msg.Reset(0);
                Msg_WriteStorageUpdate(&msg, &update, 0);
                pPC->StorageOperation((DWORD)&msg);
            }
        }
    }

    int nPointLoss;
    switch (*(BYTE*)&pPC->m_dw1CB4)
    {
    case 4:
        nPointLoss = PK_DEATH_LOSS_4;
        break;
    case 3:
        nPointLoss = PK_DEATH_LOSS_3;
        break;
    default:
        return;
    }
    if (PCRecord(pPC)->PKPenaltyPoint > 0)
        GObjPC_OffsetPKPenaltyPoint(-nPointLoss, pPC);
    if ((char)PCRecord(pPC)->DailyPK > 0)
        GObjPC_OffsetDailyPK(-1, pPC, FALSE);
}

// sub_4E6D60: the siege death; the player killer gets the experience, from level 11 the victim
// loses 20 % of the base (player killer 0.4 %, else 2 % of the level experience at most).
void GObjPC_SiegeDeathPenalty(CGObjChar* pKiller, CGObjPC* pPC)
{
    if (pKiller && pKiller->IsPC())
    {
        if (!g_pFormulae)
            BSAssertFail();
        int nExp = g_pFormulae->CalcPCExp(pPC, pKiller);
        static_cast<CGObjPC*>(pKiller)->vf421((DWORD)pPC, (DWORD)nExp);
    }
    if (pPC->GetLevel() <= DEATH_PENALTY_MIN_LEVEL || !pKiller)
        return;
    const BYTE* pRow = (const BYTE*)pPC->m_dw1CB0;
    int nLoss;
    int nBase;
    if (pKiller->IsPC())
    {
        nLoss = (int)((double)LevelRow_GetExp(pRow) * RATE_LOSS_PVP);
        nBase = 20 * LevelRow_GetPenaltyBase(pRow);
    }
    else
    {
        nLoss = (int)((double)LevelRow_GetExp(pRow) * RATE_LOSS_NORMAL);
        nBase = 100 * LevelRow_GetPenaltyBase(pRow);
    }
    nBase = (int)((double)nBase * RATE_SIEGE);
    ApplyExpPenalty(pPC, nBase, nLoss, 6300);
}
