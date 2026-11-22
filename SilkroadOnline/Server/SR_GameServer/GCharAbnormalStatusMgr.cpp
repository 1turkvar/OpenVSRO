#include "SR_GameServer/GCharAbnormalStatusMgr.h"

#include <string.h>
#include <algorithm>
#include <list>
#include <vector>

#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/Formulae.h"
#include "SR_GameServer/GObjExtern.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GSkillObject.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"

#include <string>
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/GObjChar.h"
#include <math.h>
#include <stdlib.h>
#include "BSLib/BSDebug.h"
#include "BSNet/NetEngineLog.h"
#include "ServerFramework/ServerProcess.h"
#include "SR_GameServer/CmdSrcNet.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/BattleArena.h"            // CBattleArenaManager::GetNPCFlags
#include "SR_GameServer/TriggeredActor.h"
#include "NavMesh_new/RegionManagerBody.h"
#include "SR_GameServer/SiegeFortressCommon.h"          // CSiegeFortressMgr::HasStruct
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GItem.h"                // GS21: CGItem slot 311, GItem_SetPickOwner
#include "SR_GameServer/GObjRelationMgr.h"
#include "SR_GameServer/Game.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GMsgFilterRule.h"
#include "SR_GameServer/GObjCOS.h"             // CGObjCOS::Despawn (the cart, slot 219)
#include "SR_GameServer/GObjStruct.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/FleaMarket.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/Object/GObjPC_MsgHandler.h"

namespace
{

// The parameter block of a character (+0x1EC).
inline void* GObjChar_GetParamBlock(CGObjChar* pChar)
{
    return (BYTE*)pChar + 0x1EC;
}

// The life state 2 / 3 of the caster: it is dead or gone, the damage gets no attacker.
inline BOOL GObjChar_IsDeadOrGone(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetLifeState() == 2 || GObj_Cast(pChar)->GetLifeState() == 3;
}

// The players' refresh after a parameter change (slot 334).
inline void GObjChar_RefreshIfPC(CGObjChar* pChar)
{
    if (GObj_Cast(pChar)->IsPC())
        GObjChar_SendCharStats(pChar);
}

}  // namespace

void PC_STATIC_AVATAR::Release()
{
    if (pRecord)
    {
        CDBTable* pTable = pRecord->GetOwner();
        if (!pTable)
        {
            LogPrintf(0x2000000, "Cant't find OwnerTable to delete(StaticAvatar is not NULL)!");
            pRecord = NULL;
            dwValue = 0;
            return;
        }
        pTable->FreeRecord(pRecord);
    }
    pRecord = NULL;
    dwValue = 0;
}

BOOL PC_STATIC_AVATAR::Take(CDBRecordList* pList, DWORD dwNewValue)
{
    dwValue = dwNewValue;
    if (!pList->size())
        BSAssertFail();
    pRecord = (CInstanceStaticAvatar*)pList->front();
    pList->erase(pList->begin());
    return TRUE;
}

int PC_STATIC_AVATAR::GetParam() const
{
    return pRecord->Param1;
}

BOOL PC_STATIC_AVATAR::SetParam(DWORD dwNewValue)
{
    std::string strQuery;
    int nOld = pRecord->Param1;
    pRecord->SetColumn(&InstanceStaticAvatarData::Param1, (int)dwNewValue);
    pRecord->BuildUpdate(strQuery, 2);

    AQ_BrutalQuery* pJob = AQ_BrutalQuery::Alloc();
    if (!pJob->Init(strQuery.c_str()))
    {
        pRecord->SetColumn(&InstanceStaticAvatarData::Param1, nOld);
        pJob->ReturnToPool();
        return FALSE;
    }
    if (!GameDBJob_Post(pJob, 1))
    {
        pRecord->SetColumn(&InstanceStaticAvatarData::Param1, nOld);
        return FALSE;
    }
    return TRUE;
}

CGCharAbnormalStatusMgr::CGCharAbnormalStatusMgr()
{
    m_pOwner = NULL;
    m_dwMask = 0;
    m_bySpeedState = 32;
    m_apfnHandler[0] = &CGCharAbnormalStatusMgr::OnStatus00;
    m_apfnHandler[1] = &CGCharAbnormalStatusMgr::OnStatus01;
    m_apfnHandler[3] = &CGCharAbnormalStatusMgr::OnStatus03;
    m_apfnHandler[2] = &CGCharAbnormalStatusMgr::OnStatus02;
    m_apfnHandler[4] = &CGCharAbnormalStatusMgr::OnStatus04;
    m_apfnHandler[5] = &CGCharAbnormalStatusMgr::OnStatus05;
    m_apfnHandler[6] = &CGCharAbnormalStatusMgr::OnStatus06;
    m_apfnHandler[7] = &CGCharAbnormalStatusMgr::OnStatus07;
    m_apfnHandler[8] = &CGCharAbnormalStatusMgr::OnStatus08;
    m_apfnHandler[9] = &CGCharAbnormalStatusMgr::OnStatus09;
    m_apfnHandler[10] = &CGCharAbnormalStatusMgr::OnStatus10;
    m_apfnHandler[11] = &CGCharAbnormalStatusMgr::OnStatus11;
    m_apfnHandler[13] = &CGCharAbnormalStatusMgr::OnStatus13;
    m_apfnHandler[14] = &CGCharAbnormalStatusMgr::OnStatus14;
    m_apfnHandler[15] = &CGCharAbnormalStatusMgr::OnStatus15;
    m_apfnHandler[16] = &CGCharAbnormalStatusMgr::OnStatus16;
    m_apfnHandler[17] = &CGCharAbnormalStatusMgr::OnStatus17;
    m_apfnHandler[18] = &CGCharAbnormalStatusMgr::OnStatus18;
    m_apfnHandler[19] = &CGCharAbnormalStatusMgr::OnStatus19;
    m_apfnHandler[20] = &CGCharAbnormalStatusMgr::OnStatus20;
    m_apfnHandler[21] = &CGCharAbnormalStatusMgr::OnStatus21;
    m_apfnHandler[22] = &CGCharAbnormalStatusMgr::OnStatus22;
    m_apfnHandler[24] = &CGCharAbnormalStatusMgr::OnStatus24;
    // BUG(GS-470): slots 12, 23 and 25 .. 31 keep no handler (left uninitialised).
    SetClearPending(0);
}

void CGCharAbnormalStatusMgr::Init(CGObjChar* pOwner)
{
    for (BYTE i = 0; i < STATUS_COUNT; ++i)
    {
        sGCharAbnormalStatus& status = m_aStatus[i];
        AbnormalStatus_SetIndex(&status, i);
        status.byRefreshed = 0;
        status.byActive = 0;
        status.byCured = 0;
        status.byCasterLost = 0;
    }
    m_pOwner = pOwner;
}

void CGCharAbnormalStatusMgr::Reset()
{
    for (int i = 0; i < STATUS_COUNT; ++i)
    {
        sGCharAbnormalStatus& status = m_aStatus[i];
        status.byRefreshed = 0;
        status.byActive = 0;
        status.byCured = 0;
        status.byCasterLost = 0;
    }
    m_dwMask = 0;
    m_bySpeedState = 32;
    m_pOwner = NULL;
    SetClearPending(0);
}

BOOL CGCharAbnormalStatusMgr::AddStatus(const Skill::sAbnormalStatus* pStatus)
{
    if (!m_pOwner || GObj_Cast(m_pOwner)->GetLifeState() != 1)
        return FALSE;
    if (pStatus->byIndex > 0x1F)
        BSAssertFail();

    sGCharAbnormalStatus* pEntry = &m_aStatus[pStatus->byIndex];
    if (pStatus->wLevel2)
    {
        if (pEntry->byActive == 1)
        {
            if (pStatus->wLevel2 <= pEntry->wLevel2)
                return FALSE;
            pEntry->byRefreshed = 1;
        }
    }
    else
    {
        if (!pStatus->byLevel)
            return FALSE;
        if (pEntry->byActive == 1)
        {
            if (pStatus->byLevel <= pEntry->byLevel)
                return FALSE;
            pEntry->byRefreshed = 1;
        }
    }

    CGObjChar* pCaster = Game_FindObjectByID(pStatus->dwCasterID);
    if (!pCaster || !GObj_Cast(pCaster)->IsChar())
        return FALSE;
    DWORD dwPvP = 0;
    if (GObj_Cast(m_pOwner)->IsPC() && GObj_Cast(pCaster)->IsPC())
        dwPvP = CGObjPC::GetAbnormalPvPValue(pCaster, m_pOwner);

    // The whole 0x60-byte description is copied, its vftable pointer included.
    memcpy(pEntry, pStatus, sizeof(Skill::sAbnormalStatus));
    pEntry->byActive = 1;
    pEntry->byCured = 0;
    DWORD dwTick = GetTickCount();
    pEntry->dwPvPValue = dwPvP;
    pEntry->dwStartTick = dwTick;
    pEntry->dwLastTick = 0;
    (this->*m_apfnHandler[pEntry->byIndex])(EVENT_START, pEntry);
    m_dwMask |= g_adwAbnormalStatusMask[pEntry->byIndex];
    return TRUE;
}

void CGCharAbnormalStatusMgr::Update()
{
    DWORD dwNewMask = 0;
    BYTE byRefresh = 0;
    if (m_dwMask)
    {
        for (BYTE i = 0; i < STATUS_COUNT; ++i)
        {
            sGCharAbnormalStatus* pStatus = &m_aStatus[i];
            if (!pStatus->byActive)
                continue;
            if (!m_pOwner)
            {
                LogPrintf(0x2000001, "[ABNORMAL] update owner clear[%d:%d]", (int)i, m_dwMask);
                continue;
            }
            if ((m_dwMask & pStatus->dwMask) &&
                GetTickCount() - pStatus->dwStartTick <= pStatus->dwDuration)
            {
                dwNewMask |= g_adwAbnormalStatusMask[i];
                if (pStatus->byRefreshed)
                {
                    byRefresh = 1;
                    pStatus->byRefreshed = 0;
                }
                (this->*m_apfnHandler[i])(EVENT_TICK, pStatus);
                continue;
            }

            EndStatus(pStatus, 0);
            if (i != 24)
                continue;

            // The end of status 24 may end 14 (by chance), 7 and 6 as well.
            if (m_aStatus[14].byActive &&
                m_pOwner->m_SkillBlock.Roll(25, 0x10000000))
            {
                EndStatus(&m_aStatus[14], 0);
                if (dwNewMask & 0x4000)
                    dwNewMask ^= 0x4000;
            }
            if (m_aStatus[7].byActive)
            {
                EndStatus(&m_aStatus[7], 0);
                if (dwNewMask & 0x80)
                    dwNewMask ^= 0x80;
            }
            if (m_aStatus[6].byActive)
            {
                EndStatus(&m_aStatus[6], 0);
                if (dwNewMask & 0x40)
                    dwNewMask ^= 0x40;
            }
        }
    }

    if (m_byClearPending)
    {
        ClearAll();
        SetClearPending(0);
    }
    else if (byRefresh || m_dwMask != dwNewMask)
    {
        GObjChar_SendAbnormalFlag(m_pOwner) = byRefresh;
        m_dwMask = dwNewMask;
        SendUpdate();
    }
}

void CGCharAbnormalStatusMgr::EndStatus(sGCharAbnormalStatus* pStatus, BYTE byCured)
{
    pStatus->byRefreshed = 0;
    pStatus->byActive = 0;
    pStatus->byCured = byCured;
    pStatus->byCasterLost = 0;
    (this->*m_apfnHandler[pStatus->byIndex])(EVENT_END, pStatus);
}

DWORD CGCharAbnormalStatusMgr::CalcActiveMask() const
{
    DWORD dwMask = 0;
    for (int i = 0; i < STATUS_COUNT; ++i)
    {
        if (m_aStatus[i].byActive)
            dwMask |= g_adwAbnormalStatusMask[i];
    }
    return dwMask;
}

void CGCharAbnormalStatusMgr::RemoveStatus(BYTE byIndex)
{
    sGCharAbnormalStatus* pStatus = &m_aStatus[byIndex];
    if (!pStatus->byActive)
        return;
    pStatus->byRefreshed = 0;
    pStatus->byActive = 0;
    pStatus->byCured = 1;
    pStatus->byCasterLost = 0;
    (this->*m_apfnHandler[byIndex])(EVENT_END, pStatus);
    m_dwMask = CalcActiveMask();
    SendUpdate();
}

void CGCharAbnormalStatusMgr::CureStatus(const DWORD* pdwCostByIndex,
                                         const ABNORMAL_CURE_COST* pCost,
                                         const ABNORMAL_CURE_CHANCE* pChance,
                                         const DWORD* pdwMaxCount)
{
    if (!m_dwMask)
        return;

    BOOL bChanged = FALSE;
    std::vector<sGCharAbnormalStatus*> vecStatus;
    for (BYTE i = 0; i <= 0x1F; ++i)
    {
        sGCharAbnormalStatus* pStatus = &m_aStatus[i];
        if (!pStatus->byActive)
            continue;
        if ((pChance && (g_adwAbnormalStatusMask[i] & pChance->dwMask)) ||
            (pCost && (g_adwAbnormalStatusMask[i] & pCost->dwMask)) ||
            (pdwCostByIndex && i <= 5))
        {
            vecStatus.push_back(pStatus);
        }
    }
    if (vecStatus.empty())
        return;

    DWORD dwCount = (DWORD)vecStatus.size();
    if (pdwMaxCount)
    {
        if (vecStatus.begin() != vecStatus.end())
            std::random_shuffle(vecStatus.begin(), vecStatus.end());
        if (dwCount > *pdwMaxCount)
            dwCount = *pdwMaxCount;
    }

    for (BYTE n = 0; n < dwCount; ++n)
    {
        sGCharAbnormalStatus* pStatus = vecStatus.at(n);
        DWORD dwStatusMask = g_adwAbnormalStatusMask[pStatus->byIndex];
        if (pChance && (dwStatusMask & pChance->dwMask))
        {
            int nDiff = (int)pStatus->byLevel - (int)pChance->dwLevel;
            int nProb = pChance->nProb;
            if (nDiff > 0)
                nProb /= nDiff;
            if (m_pOwner->m_SkillBlock.Roll(nProb, 0x1A000000))
            {
                bChanged = TRUE;
                EndStatus(pStatus, 1);
            }
            continue;
        }

        int nCost;
        if (pCost && (dwStatusMask & pCost->dwMask))
        {
            GetSingleton_CFormulae();
            nCost = CFormulae::GetCountCost(pStatus->byIndex, pCost->wCount);
        }
        else
        {
            if (!pdwCostByIndex || pStatus->byIndex > 5)
                continue;
            DWORD dwValue = pdwCostByIndex[pStatus->byIndex];
            if (!dwValue)
                continue;
            GetSingleton_CFormulae();
            nCost = CFormulae::GetCountCost(pStatus->byIndex, (WORD)dwValue);
        }
        if (!nCost)
            continue;
        // A cost shortens the state: its start moves back.
        pStatus->dwStartTick -= nCost;
        bChanged = TRUE;
        if (GetTickCount() - pStatus->dwStartTick > pStatus->dwDuration)
            EndStatus(pStatus, 1);
    }

    DWORD dwMask = CalcActiveMask();
    if (bChanged)
    {
        m_dwMask = dwMask;
        SendUpdate();
    }
}

void CGCharAbnormalStatusMgr::ClearAll()
{
    for (int i = 0; i < STATUS_COUNT; ++i)
    {
        if (m_aStatus[i].byActive)
            EndStatus(&m_aStatus[i], 1);
    }
    m_dwMask = 0;
    SendUpdate();
}

void CGCharAbnormalStatusMgr::WriteVitalInfo(CMsg* pMsg)
{
    if (!m_dwMask)
    {
        pMsg->WriteBytes(&m_dwMask, 4);
        return;
    }

    std::list<BYTE> listLevel;
    DWORD dwRemain = m_dwMask;
    for (BYTE i = 0; i < STATUS_COUNT; ++i)
    {
        sGCharAbnormalStatus* pStatus = &m_aStatus[i];
        if (pStatus->dwMask & dwRemain)
        {
            if (pStatus->byActive)
            {
                if (pStatus->byKind == 2)
                    listLevel.push_back(pStatus->byLevel);
            }
            else
            {
                LogPrintf(0x2000001, "[ABNORMAL] push vital info mask[%d:%d:%d]",
                          pStatus->byIndex, pStatus->byKind, pStatus->dwMask);
                m_dwMask ^= pStatus->dwMask;
            }
            dwRemain ^= pStatus->dwMask;
            if (!dwRemain)
                break;
        }
        else if (pStatus->byActive)
        {
            LogPrintf(0x2000001, "[ABNORMAL] push vital info active[%d:%d:%d]",
                      pStatus->byIndex, pStatus->byKind, pStatus->dwMask);
            EndStatus(pStatus, 1);
        }
    }

    pMsg->WriteBytes(&m_dwMask, 4);
    for (std::list<BYTE>::iterator it = listLevel.begin(); it != listLevel.end(); ++it)
        pMsg->WriteBytes(&*it, 1);
}

CGObjChar* CGCharAbnormalStatusMgr::FindTickCaster(sGCharAbnormalStatus* pStatus)
{
    return Game_FindObjectByID(pStatus->dwCasterID);
}

// ---------------------------------------------------------------------------------------------
// The handlers.

void CGCharAbnormalStatusMgr::OnStatus00(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START)
    {
        GObjChar_StopActions(m_pOwner, 0);
        GObjChar_SetMotionState(m_pOwner, 10, 0xFF, 0.0f);
    }
    else if (byEvent == EVENT_END)
    {
        GObjChar_SetMotionState(m_pOwner, 10, 0, 1.5f);
    }
}

void CGCharAbnormalStatusMgr::OnStatus01(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START)
    {
        ParamKeeper_SetEntry(23, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 50.0f);
        ParamKeeper_SetEntry(24, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 50.0f);
        ParamKeeper_SetEntry(140, GObjChar_GetParamBlock(m_pOwner), 0, (void*)0, 200.0f);
        GObjChar_UpdateSpeed(m_pOwner);
        GObjChar_SendParam140(m_pOwner);
        m_bySpeedState = 1;
    }
    else if (byEvent == EVENT_END)
    {
        ParamKeeper_SetEntry(23, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 100.0f);
        ParamKeeper_SetEntry(24, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 100.0f);
        ParamKeeper_SetEntry(140, GObjChar_GetParamBlock(m_pOwner), 0, (void*)0, 100.0f);
        GObjChar_UpdateSpeed(m_pOwner);
        GObjChar_SendParam140(m_pOwner);
    }
}

void CGCharAbnormalStatusMgr::OnStatus02(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent != EVENT_TICK)
        return;
    if (GetTickCount() - pStatus->dwLastTick <= 2000)
        return;

    float fDamage = (float)((double)pStatus->w24 /
                            (GObj_Cast(m_pOwner)->GetParam(8) / 100.0 + 1.0));
    fDamage = pStatus->f20 * fDamage;
    pStatus->dwLastTick = GetTickCount();
    if (fDamage <= 0.0f)
        return;

    CGObjChar* pCaster = FindTickCaster(pStatus);
    BOOL bCompare = TRUE;
    if (!pStatus->byCasterLost)
    {
        if (pCaster && GObjChar_IsDeadOrGone(pCaster))
            pStatus->byCasterLost = 1;
        else
            bCompare = FALSE;
    }
    // Only a lethal tick keeps the attacker (once the caster is lost).
    if (bCompare && (double)fDamage < (double)GObj_Cast(m_pOwner)->GetCurHP())
        pCaster = NULL;

    if (GObj_Cast(m_pOwner)->IsPC() && pCaster && GObj_Cast(pCaster)->IsPC() &&
        !static_cast<CGObjPC*>(pCaster)->m_map2030.size() &&
        !static_cast<CGObjPC*>(m_pOwner)->CanDamageByAbnormal(pCaster, 1))
    {
        pCaster = NULL;
    }
    int nDamage = (int)fDamage;
    GObjChar_TakeDamage(m_pOwner, pCaster, nDamage, nDamage, 2, pStatus);
}

void CGCharAbnormalStatusMgr::OnStatus03(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START)
    {
        float fRate = (float)(DWORD)(100 - pStatus->dw28);
        if (fRate < 0.0f)
            fRate = 0.0f;
        else if (!(fRate < 100.0))
            fRate = 100.0f;
        ParamKeeper_SetEntry(9, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, fRate);
        GObjChar_RefreshIfPC(m_pOwner);
    }
    else if (byEvent == EVENT_END)
    {
        ParamKeeper_SetEntry(9, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 100.0f);
        GObjChar_RefreshIfPC(m_pOwner);
    }
}

void CGCharAbnormalStatusMgr::OnStatus04(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent != EVENT_TICK)
        return;
    if (GetTickCount() - pStatus->dwLastTick <= 2000)
        return;
    pStatus->dwLastTick = GetTickCount();

    int nHP = GObj_Cast(m_pOwner)->GetCurHP();
    int nLeft = nHP - (int)pStatus->dw38;
    if (nLeft <= 0)
        nLeft = 1;
    int nDamage = nHP - nLeft;
    if (nDamage <= 0)
        return;

    CGObjChar* pCaster = FindTickCaster(pStatus);
    if (pStatus->byCasterLost)
    {
        pCaster = NULL;
    }
    else if (pCaster && GObjChar_IsDeadOrGone(pCaster))
    {
        pStatus->byCasterLost = 1;
        pCaster = NULL;
    }
    GObjChar_TakeDamage(m_pOwner, pCaster, nDamage, nDamage, 2, pStatus);
}

void CGCharAbnormalStatusMgr::OnStatus06(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START)
    {
        GObjChar_StopActions(m_pOwner, 0);
        GObjChar_SetMotionState(m_pOwner, 19, 0xFF, 0.0f);
    }
    else if (byEvent == EVENT_END)
    {
        GObjChar_SetMotionState(m_pOwner, 0, 0xFF, 0.0f);
    }
}

void CGCharAbnormalStatusMgr::OnStatus07(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START && GObjChar_Slot304(m_pOwner))
        GObjChar_Slot300(m_pOwner, ((CGObjPC*)m_pOwner)->PrepareWorldEntry(), 1);
}

void CGCharAbnormalStatusMgr::OnStatus08(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_END)
    {
        if (m_bySpeedState != 8)
            return;
        ParamKeeper_SetEntry(23, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 100.0f);
        ParamKeeper_SetEntry(24, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 100.0f);
        ParamKeeper_SetEntry(140, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 100.0f);
        GObjChar_UpdateSpeed(m_pOwner);
        GObjChar_SendParam140(m_pOwner);
        return;
    }
    if (byEvent == EVENT_TICK)
    {
        if (m_bySpeedState != 1)
            return;
    }
    else if (byEvent != EVENT_START)
    {
        return;
    }
    // Not while status 01 is active.
    if (m_dwMask & 2)
        return;
    ParamKeeper_SetEntry(23, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 75.0f);
    ParamKeeper_SetEntry(24, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 75.0f);
    ParamKeeper_SetEntry(140, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 125.0f);
    GObjChar_UpdateSpeed(m_pOwner);
    GObjChar_SendParam140(m_pOwner);
    m_bySpeedState = 8;
}

void CGCharAbnormalStatusMgr::OnMonsterEvent(BYTE byEvent, sGCharAbnormalStatus* pStatus,
                                             int nKind)
{
    if (byEvent == EVENT_START)
    {
        if (GObj_Cast(m_pOwner)->IsMonster() && GObj_Cast(m_pOwner)->GetLifeState() == 1)
        {
            GObjChar_CmdSourceOnEvent(m_pOwner, 20, nKind,
                                    nKind == 9 ? pStatus->dwCasterID : 0);
        }
    }
    else if (byEvent == EVENT_END)
    {
        if (!pStatus->byCured && GObj_Cast(m_pOwner)->IsMonster() &&
            GObj_Cast(m_pOwner)->GetLifeState() == 1)
        {
            GObjChar_CmdSourceOnEvent(m_pOwner, 21, nKind, 0);
        }
    }
}

void CGCharAbnormalStatusMgr::OnStatus09(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    OnMonsterEvent(byEvent, pStatus, 9);
}

void CGCharAbnormalStatusMgr::OnStatus10(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START)
        ParamKeeper_SetEntry(183, GObjChar_GetParamBlock(m_pOwner), 0, (void*)5,
                             (float)pStatus->dw3C);
    else if (byEvent == EVENT_END)
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), 183, 5);
}

void CGCharAbnormalStatusMgr::OnStatus11(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START)
    {
        ParamKeeper_SetEntry(5, GObjChar_GetParamBlock(m_pOwner), 1, (void*)5,
                             -(float)pStatus->dw40);
        ParamKeeper_SetEntry(6, GObjChar_GetParamBlock(m_pOwner), 1, (void*)5,
                             -(float)pStatus->dw40);
        GObjChar_RefreshIfPC(m_pOwner);
    }
    else if (byEvent == EVENT_TICK)
    {
        if (GetTickCount() - pStatus->dwLastTick <= pStatus->dwInterval)
            return;
        pStatus->dwLastTick = GetTickCount();
        if (!pStatus->dw38)
            return;

        CGObjChar* pCaster = FindTickCaster(pStatus);
        BOOL bCompare = TRUE;
        if (!pStatus->byCasterLost)
        {
            if (pCaster && GObjChar_IsDeadOrGone(pCaster))
                pStatus->byCasterLost = 1;
            else
                bCompare = FALSE;
        }
        if (bCompare && (DWORD)GObj_Cast(m_pOwner)->GetCurHP() > pStatus->dw38)
            pCaster = NULL;
        GObjChar_TakeDamage(m_pOwner, pCaster, (int)pStatus->dw38, (int)pStatus->dw38, 2,
                         pStatus);
    }
    else if (byEvent == EVENT_END)
    {
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), 5, 5);
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), 6, 5);
        GObjChar_RefreshIfPC(m_pOwner);
    }
}

void CGCharAbnormalStatusMgr::OnStatus13(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START)
    {
        ParamKeeper_SetEntry(11, GObjChar_GetParamBlock(m_pOwner), 1, (void*)5,
                             -(float)pStatus->dw48);
        GObjChar_RefreshIfPC(m_pOwner);
    }
    else if (byEvent == EVENT_END)
    {
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), 11, 5);
        GObjChar_RefreshIfPC(m_pOwner);
    }
}

void CGCharAbnormalStatusMgr::OnStatus14(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START)
    {
        GObjChar_StopActions(m_pOwner, 1);
        GObjChar_SetMotionState(m_pOwner, 9, 0xFF, 0.0f);
    }
    else if (byEvent == EVENT_END)
    {
        GObjChar_SetMotionState(m_pOwner, 0, 0xFF, 0.0f);
    }
}

void CGCharAbnormalStatusMgr::OnStatus15(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    float fValue;
    if (byEvent == EVENT_START)
        fValue = (float)pStatus->dw44;
    else if (byEvent == EVENT_END)
        fValue = 0.0f;
    else
        return;
    ParamKeeper_SetEntry(169, GObjChar_GetParamBlock(m_pOwner), 0, (void*)5, fValue);
}

void CGCharAbnormalStatusMgr::OnStatus16(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    OnMonsterEvent(byEvent, pStatus, 16);
}

void CGCharAbnormalStatusMgr::OnReduceParam(BYTE byEvent, sGCharAbnormalStatus* pStatus,
                                            WORD wParam)
{
    if (byEvent == EVENT_START)
    {
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), wParam, 5);
        int nBase = (int)GObjChar_GetRefParam(m_pOwner, wParam);
        int nLimit = (int)(nBase - 0.3 * nBase);
        int nValue = (int)pStatus->dw34;
        if (nValue > nLimit)
            nValue = nLimit;
        ParamKeeper_SetEntry(wParam, GObjChar_GetParamBlock(m_pOwner), 0, (void*)5, (float)-nValue);
        GObjChar_RefreshIfPC(m_pOwner);
    }
    else if (byEvent == EVENT_END)
    {
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), wParam, 5);
        GObjChar_RefreshIfPC(m_pOwner);
    }
}

void CGCharAbnormalStatusMgr::OnStatus17(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    OnReduceParam(byEvent, pStatus, 5);
}

void CGCharAbnormalStatusMgr::OnStatus18(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    OnReduceParam(byEvent, pStatus, 6);
}

void CGCharAbnormalStatusMgr::OnStatus19(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START)
    {
        ParamKeeper_SetEntry(178, GObjChar_GetParamBlock(m_pOwner), 2, (void*)5,
                             -(float)pStatus->dw38);
        ParamKeeper_SetEntry(179, GObjChar_GetParamBlock(m_pOwner), 2, (void*)5,
                             -(float)pStatus->dw38);
    }
    else if (byEvent == EVENT_END)
    {
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), 178, 5);
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), 179, 5);
    }
}

void CGCharAbnormalStatusMgr::OnStatus20(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_START)
    {
        ParamKeeper_SetEntry(180, GObjChar_GetParamBlock(m_pOwner), 2, (void*)5,
                             (float)pStatus->dw38);
        ParamKeeper_SetEntry(181, GObjChar_GetParamBlock(m_pOwner), 2, (void*)5,
                             (float)pStatus->dw38);
    }
    else if (byEvent == EVENT_END)
    {
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), 180, 5);
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), 181, 5);
    }
}

void CGCharAbnormalStatusMgr::OnDrain(BYTE byEvent, sGCharAbnormalStatus* pStatus,
                                      WORD wRateParam, WORD wValueParam, BOOL bMP)
{
    if (byEvent == EVENT_START)
    {
        int nRate = 100 - (int)pStatus->dw2C;
        if (nRate <= 0)
            nRate = 1;
        ParamKeeper_SetEntry(wRateParam, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5,
                             (float)nRate);
        ParamKeeper_SetEntry(wValueParam, GObjChar_GetParamBlock(m_pOwner), 0, (void*)5,
                             (float)pStatus->dw34);
        int nMax = bMP ? GObj_Cast(m_pOwner)->GetMaxMP() : GObj_Cast(m_pOwner)->GetMaxHP();
        pStatus->w30 = (WORD)(int)((double)nMax * ((double)pStatus->dw38 / 100.0));
        GObjChar_RefreshIfPC(m_pOwner);
    }
    else if (byEvent == EVENT_TICK)
    {
        if (GetTickCount() - pStatus->dwLastTick <= 2000)
            return;
        pStatus->dwLastTick = GetTickCount();
        GObj_Cast(m_pOwner)->ConsumeHpMp(0, pStatus->w30, 2);
    }
    else if (byEvent == EVENT_END)
    {
        ParamKeeper_SetEntry(wRateParam, GObjChar_GetParamBlock(m_pOwner), 3, (void*)5, 100.0f);
        ParamBlock_Remove(GObjChar_GetParamBlock(m_pOwner), wValueParam, 5);
        GObjChar_RefreshIfPC(m_pOwner);
    }
}

void CGCharAbnormalStatusMgr::OnStatus21(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    OnDrain(byEvent, pStatus, 3, 143, FALSE);
}

void CGCharAbnormalStatusMgr::OnStatus22(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    OnDrain(byEvent, pStatus, 4, 144, TRUE);
}

void CGCharAbnormalStatusMgr::OnStatus24(BYTE byEvent, sGCharAbnormalStatus* pStatus)
{
    if (byEvent == EVENT_END && !pStatus->byCured &&
        GObj_Cast(m_pOwner)->GetLifeState() == 1)
    {
        m_pOwner->m_SkillBlock.OnStatus24End(pStatus);
    }
}

// ---------------------------------------------------------------------------------------------
// CGCharAbnormalStatusMgr::SendUpdate (sub_4A5C60, __stdcall; GS24's class): the 0x30D2
// message of the states to the owner; a state no longer in the mask ends (handler event 2).

void CGCharAbnormalStatusMgr::SendUpdate()
{
    CGObjChar* pOwner = m_pOwner;
    if (!pOwner)
        return;
    pOwner->m_wDirty |= GOBJCHAR_DIRTY_ABNORMAL;
    if (!pOwner->IsPC())
        return;
    CMsg* pMsg = pOwner->AllocMsgForPeer(0x30D2);
    pMsg->WriteBytes(4, &m_dwMask);
    if (m_dwMask)
    {
        for (int i = 0; i < STATUS_COUNT; ++i)
        {
            sGCharAbnormalStatus* pStatus = &m_aStatus[i];
            if (!pStatus->byActive)
                continue;
            DWORD dwDuration = (DWORD)(__int64)((double)pStatus->dwDuration / 100.0);
            DWORD dwElapsed = (WORD)(int)((double)(DWORD)(GetTickCount() - pStatus->dwStartTick)
                                          / 100.0);
            pMsg->WriteBytes(4, &dwDuration);
            pMsg->WriteBytes(2, &dwElapsed);
            if (pStatus->dwMask & m_dwMask)
            {
                if (pStatus->byKind == 2)
                {
                    DWORD dwLevel = pStatus->byLevel;
                    pMsg->WriteBytes(2, &dwLevel);
                }
                else
                {
                    pMsg->WriteBytes(2, &pStatus->wLevel2);
                }
            }
            else
            {
                pStatus->byRefreshed = 0;
                pStatus->byActive = 0;
                pStatus->byCured = 1;
                pStatus->byCasterLost = 0;
                (this->*m_apfnHandler[i])(EVENT_END, pStatus);
            }
        }
    }
    pOwner->SendMsgToPeer(pMsg);
}
