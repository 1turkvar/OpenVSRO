// The experience of a player: CGObjPC slot 92 (OffsetExpPoint: experience, level up / down,
// skill experience), the level change (sub_4E4D90) and the Hwan count (sub_4E4D00).

#include "GameServer/GObjPC_Exp.h"

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "BSNet/NetEngineLog.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "ServerFramework/MassiveMsg.h"
#include "GameServer/FleaMarket.h"
#include "GameServer/Formulae.h"
#include "GameServer/GameConfig.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameNet.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GItemExpendableUse.h"
#include "GameServer/GObjExtern.h"
#include "GameServer/GObjNPC.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Calls.h"        // QuestMgr_PrepareQuestData
#include "GameServer/GObjPCProvidedB.h"      // TrainingCampMember_CountDonorBuffs
#include "GameServer/GObjPCState.h"
#include "GameServer/GParamKeeper.h"
#include "GameServer/GStorageOP.h"
#include "GameServer/Guild.h"
#include "GameServer/LogBuilder.h"

namespace
{

inline CInstancePC* PCRecord(CGObjPC* pPC)
{
    return (CInstancePC*)pPC->m_pRecord;
}

// The level row of a player (+0x1CB0): +0x08 the experience of the level.
inline __int64 LevelRow_GetExp(const BYTE* pRow)
{
    return *(const __int64*)(pRow + 0x08);
}

const char s_szGObjPCFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GObjPC.cpp";

const BYTE  HWAN_COUNT_MAX          = 5;
const BYTE  LEVEL_CAP_EXP           = 110;      // the experience stops before the next level
const BYTE  LEVEL_NO_EXP            = 140;      // no experience change from this level
const BYTE  LEVEL_MASTERY_40        = 40;
const BYTE  LEVEL_AUTO_INVEST       = 19;
const BYTE  LEVEL_FINE_RATIO        = 50;       // the logged ratio in 1/100 from here
const int   LEVEL_SAVE_EACH_SP      = 74;
const int   SKILL_EXP_PER_POINT     = 400;
const int   GUILD_SP_GATHER         = 10;
const int   STAT_POINTS_PER_LEVEL   = 5;
// The offset of the level row in the level vector that is compared (4 * index; never 0x1B6).
const int   LEVEL_ROW_OFFSET_STOP   = 0x1B6;

const WORD  MSG_LEVEL_UP            = 0x3054;
const WORD  MSG_EXP                 = 0x3056;
const WORD  MSG_SHARD_LEVEL_UP      = 0x6904;

// The experience ratio of the level row (1/100000), as the original divides (64 bit).
inline int ExpRatio(CGObjPC* pPC, const BYTE* pRow)
{
    return (int)(100000LL * PCRecord(pPC)->ExpOffset / LevelRow_GetExp(pRow));
}

} // namespace

// sub_4E4D00: the Hwan count (RemainHwanCount 0 .. 5) offset by nValue (a gain not while the
// body mode is 1), then the stat update 4 (sub_4E3FB0) with nArg.
void GObjPC_4E4D00(CGObjChar* pChar, int nValue, int nArg)
{
    CGObjPC* pPC = static_cast<CGObjPC*>(pChar);
    if (!nValue)
        return;
    if (nValue > 0 && pPC->GetBodyMode() == 1)
        return;
    CInstancePC* pRecord = PCRecord(pPC);
    int nOld = pRecord->RemainHwanCount;
    int nCount = nOld + nValue;
    if (nCount < 0)
        nCount = 0;
    else if (nCount >= HWAN_COUNT_MAX)
        nCount = HWAN_COUNT_MAX;
    if (nCount == nOld)
        return;
    pRecord->SetColumn(&InstancePCData::RemainHwanCount, (BYTE)nCount);
    GObjPC_SendStatUpdate(pPC, 4, (DWORD)nArg);
}

// sub_4E4D90 (__stdcall): the level of the record, the guild and the training camp (kind 6,
// and kind 2 above the old maximum, with the mastery check from level 40), the log 0x16. Above
// the old maximum level: MaxLevel, five stat points a level, the COS and auto invest parts and
// the default quests of the new levels. The level row follows; a level up heals, sends 0x3054
// (and 0x6904 to the shard manager when +0x2300 is 1); the level parameter, event 0x11 for a
// level up, the parameters 0x36 / 0x37 (1.02 ^ (level - 1) * 100), the equipment parameters,
// the stats and relations 8.
void GObjPC_SetLevel(CGObjPC* pPC, BYTE byOldLevel, BYTE byLevel)
{
    CInstancePC* pRecord = PCRecord(pPC);
    WORD wStatPoint = pRecord->RemainStatPoint;
    BYTE byMaxLevel = pRecord->MaxLevel;
    pRecord->SetColumn(&InstancePCData::CurLevel, byLevel);
    if (pPC->m_pGuildMember)
    {
        ((CGuild*)pPC->m_pGuildMember)->OnMemberLevel((DWORD)pPC->GetID64(), byLevel);
    }
    if (pPC->m_pTrainingCamp)
    {
        TrainingCamp_OnMemberChanged(pPC->m_pTrainingCamp, (DWORD)pPC->GetID64(), 6, byLevel);
        if (byLevel > byMaxLevel)
        {
            if (byLevel >= LEVEL_MASTERY_40)
                GObjPC_Sub4E4170(pPC);
            TrainingCamp_OnMemberChanged(pPC->m_pTrainingCamp, (DWORD)pPC->GetID64(), 2,
                                       byLevel);
        }
    }
    if (!g_pLogBuilder)
        BSAssertFail();
    int nLevel = byLevel;
    g_pLogBuilder->LogChar(NULL, pPC, 0x16, byOldLevel, byLevel);

    if (byLevel > byMaxLevel)
    {
        int nGained = nLevel - byMaxLevel;
        PCRecord(pPC)->SetColumn(&InstancePCData::MaxLevel, byLevel);
        if (wStatPoint >= 0xFFFA)
            BSAssertFail();
        PCRecord(pPC)->SetColumn(&InstancePCData::RemainStatPoint,
                                 (WORD)(wStatPoint + STAT_POINTS_PER_LEVEL * nGained));
        GObjPC_InvestStatPoints(nGained, pPC, nGained);
        pPC->m_COSManager.RefreshCartInventory();
        if (byLevel > LEVEL_AUTO_INVEST)
            GObjPC_SetAutoInvest(pPC, PCRecord(pPC)->AutoInvestExp & 0xFE);

        if (!g_pGameReferenceData)
            BSAssertFail();
        CReferenceData::RefDefaultQuestMap& mapQuest =
            ((CReferenceData*)g_pGameReferenceData)->m_mapDefaultQuest;
        size_t nCount = mapQuest.size();
        CReferenceData::RefDefaultQuestMap::iterator it = mapQuest.begin();
        for (size_t i = 0; i < nCount; ++i, ++it)
        {
            RefDefaultQuestRow* pRow = it->second;
            if (!pRow || pRow->b05 > byLevel || pRow->b05 <= byMaxLevel)
                continue;
            if (!g_pQuestManager)
                BSAssertFail();
            const BYTE* pQuest =
                QuestManager_FindQuestByName(pRow->Name.c_str(), g_pQuestManager);
            if (pQuest)
                QuestMgr_PrepareQuestData(&pPC->m_QuestManager, *(const DWORD*)(pQuest + 4));
        }
    }

    if (!g_pGameReferenceData)
        BSAssertFail();
    pPC->m_dw1CB0 = (DWORD)GameReferenceData_GetLevelData(g_pGameReferenceData, nLevel);
    if (byLevel > byOldLevel)
    {
        int nHP = pPC->GetMaxHP() - pPC->GetCurHP();
        int nMP = pPC->GetMaxMP() - pPC->GetCurMP();
        pPC->Recover(nHP, nMP, 0x80);
        CMsg* pMsg = GameMsg_Alloc(MSG_LEVEL_UP);
        *pMsg << pPC->m_dwGameID;
        GObj_SendToRegion(pPC, pMsg);
        if (pPC->m_dw2300 == 1)
        {
            CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
            pOut->SetOpcode(MSG_SHARD_LEVEL_UP);
            DWORD dwJID = pPC->GetJID();
            DWORD dwOne = 1;
            DWORD dwLevel = (DWORD)nLevel;
            *pOut << dwJID;
            *pOut << dwOne;
            *pOut << dwLevel;
            MainProcess_SendToShardManager(pOut);
        }
    }
    pPC->m_Param.Set(0, 0, 0, (float)(int)PCRecord(pPC)->CurLevel);
    if (byLevel > byOldLevel)
        pPC->RaiseEvent2(0x11, 0, 0);

    // 1.02 ^ (level - 1) by squaring (the x87 loop of the original).
    double dBase = 1.02;                                                // dbl_B45EA0
    int nExponent = pPC->GetLevel() - 1;
    unsigned int uBits = (nExponent < 0) ? (unsigned int)-nExponent : (unsigned int)nExponent;
    double dResult = 1.0;
    for (;;)
    {
        if (uBits & 1)
            dResult *= dBase;
        uBits >>= 1;
        if (!uBits)
            break;
        dBase *= dBase;
    }
    if (nExponent < 0)
        dResult = 1.0 / dResult;
    float fRate = (float)dResult;
    fRate = (float)(fRate * 100.0);
    pPC->m_Param.Set(0x36, 3, 0, fRate);
    pPC->m_Param.Set(0x37, 3, 0, fRate);
    GStorage_RefreshEquipParamEntryForPC(&pPC->m_Inventory, 1);
    GStorage_RefreshEquipParamEntryForPC(&pPC->m_AvatarInventory, 1);
    GObjPC_UpdateExpRates(pPC);
    pPC->SendCharStats();
    pPC->NotifyRelations(8);
}

// CGObjPC::vf92 (0x4E5250): nArg1 the source (written back), (dwValue, nArg3) the experience,
// (nArg4, nArg5) the skill experience, nArg6 the bonus info (DWORD +0 / +4 / +8). Gains are
// scaled by the rate +0x2280. At level 110 the experience stops one short of the next level;
// above 110 it is dropped. Below level 140 the experience raises levels (row by row) or lowers
// one level; every 400 skill experience is a skill point (guild members gather every 10 for the
// guild). The save, the log 0x17 and 0x3056 follow.
BOOL CGObjPC::OffsetExpPoint(int nArg1, DWORD dwValue, int nArg3, int nArg4, int nArg5,
                             int nArg6)
{
    __int64 nExp = (__int64)(((unsigned __int64)(DWORD)nArg3 << 32) | dwValue);
    __int64 nSkillExp = (__int64)(((unsigned __int64)(DWORD)nArg5 << 32) | (DWORD)nArg4);
    const DWORD* pdwBonus = (const DWORD*)nArg6;

    float fRate = m_fDropRate;
    if (nExp > 0)
        nExp = (__int64)((double)nExp * fRate);
    if (nSkillExp > 0)
        nSkillExp = (__int64)((double)nSkillExp * fRate);

    if (nExp > 0)
    {
        CInstancePC* pRecord = PCRecord(this);
        BYTE byCurLevel = pRecord->CurLevel;
        if (byCurLevel > LEVEL_CAP_EXP)
        {
            nExp = 0;
        }
        else if (byCurLevel == LEVEL_CAP_EXP)
        {
            const BYTE* pRow = (const BYTE*)m_dw1CB0;
            __int64 nLevelExp = LevelRow_GetExp(pRow);
            if (pRecord->ExpOffset + nExp >= nLevelExp)
            {
                __int64 nMax = nLevelExp - pRecord->ExpOffset - 1;
                if (nMax < 0)
                {
                    NetEngineLog(0x2000001,
                                 "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, "
                                 "Line: %d",
                                 0.0, (double)nMax, s_szGObjPCFile, 5253);
                    nExp = 0;
                }
                nMax = LevelRow_GetExp((const BYTE*)m_dw1CB0) - PCRecord(this)->ExpOffset - 1;
                if (nExp >= nMax)
                    nExp = nMax;
            }
        }
    }
    if (!nExp && !nSkillExp)
        return 0;

    int nOldLevel = GetLevel();
    int nNewLevel = nOldLevel;
    int nOldRatio = ExpRatio(this, (const BYTE*)m_dw1CB0);
    int nNewRatio = nOldRatio;
    if (GetLevel() < LEVEL_NO_EXP)
    {
        __int64 nRemain = PCRecord(this)->ExpOffset + nExp;
        const BYTE* pRow = (const BYTE*)m_dw1CB0;
        if (nRemain < 0)
        {
            nNewLevel = nOldLevel - 1;
            if (nNewLevel <= 0)
            {
                nNewLevel = 1;
                nRemain = 0;
            }
            else
            {
                if (!g_pGameReferenceData)
                    BSAssertFail();
                pRow = GameReferenceData_GetLevelData(g_pGameReferenceData, nNewLevel);
                if (pRow)
                    nRemain += LevelRow_GetExp(pRow);
            }
        }
        else if (pRow)
        {
            int nIndex = nOldLevel - 1;
            int nOffset = 4 * nOldLevel - 4;
            for (;;)
            {
                __int64 nLevelExp = LevelRow_GetExp(pRow);
                if (nRemain < nLevelExp)
                    break;
                // BUG(GS-691): the offset is a multiple of 4 and never 0x1B6.
                if (nOffset == LEVEL_ROW_OFFSET_STOP)
                {
                    nRemain = nLevelExp - 1;
                    break;
                }
                nRemain -= nLevelExp;
                ++nNewLevel;
                nOffset += 4;
                ++nIndex;
                if (!g_pGameReferenceData)
                    BSAssertFail();
                pRow = GameReferenceData_GetLevelData(g_pGameReferenceData, nIndex + 1);
                if (!pRow)
                    break;
            }
        }
        if (nRemain < 0)
        {
            LogPrintf(0x1000000,
                      "%s: RemainExpOffset is minus after Level down: RemainExpOffset: %I64d "
                      "[OldLvl: %d NewLvl: %d]",
                      GetCharName(), nRemain, nOldLevel, nNewLevel);
            nRemain = 0;
        }
        // sub_4F9600: the column setter of ExpOffset.
        PCRecord(this)->SetColumn(&InstancePCData::ExpOffset, nRemain);
        if (nOldLevel != nNewLevel)
            GObjPC_SetLevel(this, (BYTE)nOldLevel, (BYTE)nNewLevel);
        if (pRow)
            nNewRatio = ExpRatio(this, pRow);
    }

    int nSkillPoints = 0;
    if (nSkillExp)
    {
        if (nSkillExp <= 0)
            BSAssertFail();
        __int64 nSum = (__int64)PCRecord(this)->SExpOffset + nSkillExp;
        if (nSum >= SKILL_EXP_PER_POINT)
        {
            nSkillPoints = (int)(nSum / SKILL_EXP_PER_POINT);
            nSum -= SKILL_EXP_PER_POINT * nSkillPoints;
            if (nSum < 0)
                BSAssertFail();
            OffsetSkillPoint((DWORD)nSkillPoints, 0);
            if (nSkillPoints > 0 && m_pGuildMember)
            {
                m_dw2184 += nSkillPoints;
                if ((int)m_dw2184 >= GUILD_SP_GATHER)
                {
                    GetSingleton_CGuildManager();
                    Guild_GatherSkillPoints(this, (int)m_dw2184);
                    m_dw2184 = 0;
                }
            }
        }
        PCRecord(this)->SetColumn(&InstancePCData::SExpOffset, (int)nSum);
    }
    if (nExp < 0)
        m_dwLostExp = (DWORD)nExp;

    int nOldShown;
    int nNewShown;
    if (nOldLevel >= LEVEL_FINE_RATIO)
    {
        nOldShown = nOldRatio / 100;
        nNewShown = nNewRatio / 100;
    }
    else
    {
        nOldShown = nOldRatio / 1000;
        nNewShown = nNewRatio / 1000;
    }
    if (nOldShown != nNewShown || nOldLevel != nNewLevel)
    {
        BackupData(0x80, 0);
        if (!g_pLogBuilder)
            BSAssertFail();
        g_pLogBuilder->LogChar(NULL, this, 0x17, nOldRatio, nNewRatio);
    }
    if (nNewLevel == LEVEL_SAVE_EACH_SP && nOldShown == nNewShown && nSkillPoints > 0)
        BackupData(0x80, 0);

    BOOL bHigh = pdwBonus && GObjPC_Sub4E4360(this) > 0;
    BOOL bLow = pdwBonus && GObjPC_Sub4E43E0(this) == 1 && !GObjPC_Sub4E43A0(this);
    BYTE byFlags = (BYTE)((bHigh ? 0x10 : 0) | (bLow ? 1 : 0));
    CMsg* pMsg = AllocMsgForPeer(MSG_EXP);
    *pMsg << nArg1;
    *pMsg << nExp;
    *pMsg << nSkillExp;
    *pMsg << byFlags;
    if ((byFlags & 0x0F) == 1)
        *pMsg << pdwBonus[1];
    if ((byFlags & 0xF0) == 0x10)
    {
        *pMsg << pdwBonus[0];
        *pMsg << pdwBonus[2];
    }
    BYTE* pParty = (BYTE*)m_pParty;
    if (pParty && (pParty[0x10] & 1))
        GObjPC_SetStateByte0D(1, this);
    if (nNewLevel > nOldLevel)
        *pMsg << PCRecord(this)->RemainStatPoint;
    return SendMsgToPeer(pMsg);
}

// ---------------------------------------------------------------------------------------------
// Slot 420: the experience of a kill

namespace
{

// The parameters of the kill experience (CParamKeeper IDs): the experience / skill experience
// bonus percents (flag 1) and the premium skill experience percent (flags 1 / 2).
const WORD PARAM_KILL_EXP_BONUS = 0x100;
const WORD PARAM_KILL_SP_BONUS = 0x102;
const WORD PARAM_KILL_EXP_BONUS2 = 0xBA;
const WORD PARAM_KILL_SP_BONUS2 = 0xCA;
const WORD PARAM_KILL_PREMIUM_SP = 0xC2;

// The share of the training camp bonus is at most 30% of the experience (0.3f, held as a
// double constant 0xB45CE0) and the camp percent is 10% of the damage share (0.1f, 0xB45EC0).
const double KILL_CAMP_CAP_RATE = 0.300000011920929;
const double KILL_CAMP_PERCENT_RATE = 0.1000000014901161;
const DWORD KILL_CAMP_PERCENT_MAX = 30;

} // namespace

// CGObjPC::vf420 (0x4EA6A0): the experience and skill experience for the damage dwDamage on
// pTarget, scaled by fRate; with flag 2 the experience ratio of the settings (the party one
// for a party member), with flag 1 the bonus parameters, the premium skill experience, the
// event bonuses and the training camp bonus of a trainee. The gold pets share the kill in any
// case. The original leaves eax of sub_4FCB00 (void).
int CGObjPC::GainKillExp(CGObjChar* pTarget, DWORD dwDamage, float fRate, int nFlags)
{
    if (!dwDamage)
        return 0;

    __int64 nPartyExp = 0;
    __int64 nPartySP = 0;
    __int64 nBonusExp = 0;
    __int64 nBonusSP = 0;
    int nExpBonus = 0;
    int nSpBonus = 0;
    if (nFlags & 1)
    {
        nExpBonus = (int)m_Param.GetValue(PARAM_KILL_EXP_BONUS);
        nSpBonus = (int)m_Param.GetValue(PARAM_KILL_SP_BONUS);
        nExpBonus += (int)m_Param.GetValue(PARAM_KILL_EXP_BONUS2);
        nSpBonus += (int)m_Param.GetValue(PARAM_KILL_SP_BONUS2);
    }
    __int64 nPremium = 0;
    if (nFlags & 3)
        nPremium = (int)m_Param.GetValue(PARAM_KILL_PREMIUM_SP);

    float fFullExp = 0.0f;
    if (!g_pFormulae)
        BSAssertFail();
    float fDamage = (float)dwDamage;
    __int64 nExp = (__int64)g_pFormulae->CalcExp(pTarget, &fFullExp, this, fDamage);
    if (!g_pFormulae)
        BSAssertFail();
    int nSP = g_pFormulae->CalcSkillExp(this, pTarget, fDamage);
    float fExp = (float)nExp;
    DWORD dwExpCap = (DWORD)(__int64)(fExp * KILL_CAMP_CAP_RATE);
    float fSP = (float)nSP;
    DWORD dwSPCap = (DWORD)(__int64)(fSP * KILL_CAMP_CAP_RATE);
    __int64 nDamageExp = nExp;

    if (nExp > 0 || nSP > 0)
    {
        nExp = (__int64)(fExp * fRate);
        nSP = (int)(fSP * fRate);
        if (nFlags & 2)
        {
            float fRatio = m_pParty ? g_fExpRatio2 : g_fExpRatio;
            if (fRatio >= 1.01f)
            {
                nPartyExp = (__int64)((double)nExp * (fRatio - 1.0));
                nPartySP = (int)((fRatio - 1.0) * nSP);
            }
        }
        if (nExpBonus > 0 || nSpBonus > 0)
        {
            nBonusExp = (__int64)(nExpBonus / 100.0 * (double)nExp);
            nBonusSP = (int)(nSpBonus / 100.0 * nSP);
        }
        __int64 nPremiumSP = 0;
        if (nPremium >= 0)
        {
            if (nPremium >= 100)
                nPremium = 100;
            if (nPremium)
                nPremiumSP = (__int64)((double)nPremium / 100.0 * nSP);
        }
        if (nPartyExp < 0)
            nPartyExp = 0;
        if (nPartySP < 0)
            nPartySP = 0;
        if (nBonusExp < 0)
            nBonusExp = 0;
        if (nBonusSP < 0)
            nBonusSP = 0;
        nExp += nBonusExp + nPartyExp;
        nSP += (int)nPartySP + (int)nPremiumSP + (int)nBonusSP;
        if (g_fServerEventExpBonus > 0.0f)
            nExp += (__int64)(g_fServerEventExpBonus * (double)nExp);
        if (g_fServerEventSPBonus > 0.0f)
            nSP += (int)(g_fServerEventSPBonus * nSP);

        // A trainee of a training camp: the camp bonus, at most 30% of the experience.
        DWORD dwCampPercent = 0;
        DWORD dwCampDone = 0;
        DWORD dwCampValue = 0;
        CTrainingCampCommon* pCamp = m_pTrainingCamp;
        if (pCamp)
        {
            TrainingCampMember* pMember = pCamp->FindMember((DWORD)GetID64());
            if (pMember && !pMember->IsMentor())
            {
                dwCampPercent = (DWORD)(__int64)((double)nDamageExp / fFullExp * 100.0 *
                                                 KILL_CAMP_PERCENT_RATE);
                if (dwCampPercent >= KILL_CAMP_PERCENT_MAX)
                    dwCampPercent = KILL_CAMP_PERCENT_MAX;
                DWORD dwBonus = 0;
                GObjPC_OnGainExpInCamp(this, (int*)&dwCampPercent, (int*)&dwCampDone,
                                       (int*)&dwBonus, &dwCampValue,
                                       pMember->m_pRecord->MemberClass);
                if (TrainingCampMember_CountDonorBuffs(pMember) > 0)
                {
                    double dRate = (double)dwBonus / 100.0;
                    __int64 nCampExp = (__int64)((double)nExp * dRate);
                    __int64 nCampSP = (__int64)(dRate * nSP);
                    if (nCampExp < 0)
                        nCampExp = 0;
                    else if (nCampExp >= (__int64)dwExpCap)
                        nCampExp = dwExpCap;
                    if (nCampSP < 0)
                        nCampSP = 0;
                    else if (nCampSP >= (__int64)dwSPCap)
                        nCampSP = dwSPCap;
                    nExp += nCampExp;
                    nSP += (int)nCampSP;
                }
                if (!dwCampDone)
                    GObjPC_4E4580(this, 5, 0, dwCampValue);
            }
        }
        OffsetExpPoint((int)pTarget->m_dwGameID, (DWORD)nExp, (int)(nExp >> 32), nSP, nSP >> 31,
                       (int)&dwCampValue);
    }
    m_COSManager.ShareExpWithGoldPet(pTarget, dwDamage, fRate, nExpBonus, nSpBonus,
                                     (BYTE)nFlags);
    return 0;
}

// GObjNPC.h: the slot call of the NPC parts.
void GObjPC_GainKillExp(CGObjChar* pPC, CGObjChar* pNPC, DWORD dwDamage, float fRate,
                        int nArg4)
{
    static_cast<CGObjPC*>(pPC)->GainKillExp(pNPC, dwDamage, fRate, nArg4);
}

// ---------------------------------------------------------------------------------------------
// The auto invest setting (part 43)

void GObjPC_SetAutoInvest(CGObjPC* pPC, BYTE byAutoInvest)
{
    CInstancePC* pRecord = PCRecord(pPC);
    if ((byAutoInvest & 1) && pRecord->MaxLevel > 0x13)
        return;
    if (pRecord->AutoInvestExp == byAutoInvest)
        return;
    pRecord->SetColumn(&InstancePCData::AutoInvestExp, byAutoInvest);
    CMsg* pMsg = GameMsg_Alloc(0xB402);
    DWORD dwGameID = pPC->m_dwGameID;
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&byAutoInvest, 1);
    GObj_SendToRegion(pPC, pMsg);
}

void GObjPC_OnAutoInvestReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byAutoInvest = pMsg->ReadForwardOnly<BYTE>();
    GObjPC_SetAutoInvest(pPC, byAutoInvest);
}
