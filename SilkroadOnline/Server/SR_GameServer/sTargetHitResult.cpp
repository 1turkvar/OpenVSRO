#include "SR_GameServer/SkillData.h"

#include "BSNet/Msg.h"

#include "SR_GameServer/GCharAbnormalStatusMgr.h"
#include "SR_GameServer/GCharSkillBlock.h"         // SKILL_STATUS_RESIST_ENTRY
#include "SR_GameServer/GObjChar.h"                // Skill::sTargetHitResult::ApplyStatus
#include "SR_GameServer/GSkillObject.h"
#include "SR_GameServer/skill/SkillAction.h"

// SkillData.cpp: the New / Delete helpers of the skill data pools, the slot index of an abnormal
// status and the first fill of a target block (skill\SkillData.cpp of the original tree).

// 0xC63EC8: the mask bit of every abnormal status index. Indexes 2 and 3 have their bits swapped.
const DWORD g_adwAbnormalStatusMask[32] =
{
    0x00000001, 0x00000002, 0x00000008, 0x00000004,
    0x00000010, 0x00000020, 0x00000040, 0x00000080,
    0x00000100, 0x00000200, 0x00000400, 0x00000800,
    0x00001000, 0x00002000, 0x00004000, 0x00008000,
    0x00010000, 0x00020000, 0x00040000, 0x00080000,
    0x00100000, 0x00200000, 0x00400000, 0x00800000,
    0x01000000, 0x02000000, 0x04000000, 0x08000000,
    0x10000000, 0x20000000, 0x40000000, 0x80000000,
};

namespace
{

// The Delete helpers: the block goes back only while its in-use byte is set; the pointer is
// cleared either way.
template <class T>
inline void SkillData_Delete(CChunkAllocatorST<T>& pool, T** ppData)
{
    T* pData = *ppData;
    if (!pData)
        return;
    if (Skill::Data_InUse(pData))
    {
        Skill::Data_InUse(pData) = 0;
        pool.Free(*ppData);
    }
    *ppData = NULL;
}

} // namespace

// sub_599E50
Skill::sSkillMastery* SkillMastery_New()
{
    Skill::sSkillMastery* pMastery = g_SkillMasteryPool.Alloc();
    pMastery->byInUse = 1;
    return pMastery;
}

// sub_599E60
void SkillMastery_Delete(Skill::sSkillMastery** ppMastery)
{
    SkillData_Delete(g_SkillMasteryPool, ppMastery);
}

// sub_599EB0
Skill::sSkill* Skill_New()
{
    Skill::sSkill* pSkill = g_SkillPool.Alloc();
    pSkill->byInUse = 1;
    return pSkill;
}

// sub_599EC0
void Skill_Delete(Skill::sSkill** ppSkill)
{
    SkillData_Delete(g_SkillPool, ppSkill);
}

// sub_5A9C40
Skill::sDamageReturnData* SkillDamageReturnData_New()
{
    Skill::sDamageReturnData* pData = g_SkillDamageReturnDataPool.Alloc();
    pData->dwTargetID = 0;
    pData->dwDamage = 0;
    pData->listDamage.clear();
    pData->listJID.clear();
    pData->byInUse = 1;
    return pData;
}

// sub_5A9CC0
Skill::sParasiteData* SkillParasiteData_New()
{
    Skill::sParasiteData* pData = g_SkillParasiteDataPool.Alloc();
    pData->dw0C = 0;
    pData->dw08 = 0;
    pData->dw10 = 0;
    pData->map14.clear();
    pData->byInUse = 1;
    return pData;
}

// sub_5A9D60
Skill::sLinkSkillData* SkillLinkData_New()
{
    Skill::sLinkSkillData* pData = g_SkillLinkSkillDataPool.Alloc();
    pData->dw08 = 0;
    pData->dw0C = 0;
    pData->dw10 = 0;
    pData->dw14 = 0;
    pData->dw18 = 0;
    pData->dw38 = 0;
    pData->dw3C = 0;
    pData->dw40 = 0;
    pData->dw44 = 0;
    pData->dw48 = 0;
    pData->dw4C = 0;
    pData->strName.clear();
    pData->byInUse = 1;
    return pData;
}

// sub_5A9DF0
BYTE* SkillHealData_New()
{
    Skill::sHealData* pData = g_SkillHealDataPool.Alloc();
    pData->dw08 = 0;
    pData->nHP = 0;
    pData->nMP = 0;
    pData->byInUse = 1;
    return (BYTE*)pData;
}

// sub_5A9E60
CSkillAction* SkillAction_New()
{
    Skill::sSkillActor* pActor = g_SkillActorPool.Alloc();
    pActor->dw10 = 1;
    pActor->byInUse = 1;
    return (CSkillAction*)pActor;
}

// sub_5A9E80 (pointer in esi). eax is the Free result, the action or 0; the callers ignore it.
void SkillAction_Delete(CSkillAction** ppAction)
{
    Skill::sSkillActor* pActor = (Skill::sSkillActor*)*ppAction;
    if (!pActor)
        return;
    if (pActor->byInUse)
    {
        pActor->byInUse = 0;
        ((Skill::sSkillActor*)*ppAction)->ReleaseData();
        g_SkillActorPool.Free((Skill::sSkillActor*)*ppAction);
    }
    *ppAction = NULL;
}

// sub_5A9F20
Skill::sTargetHitResult* SkillTargetHitResult_New()
{
    Skill::sTargetHitResult* pData = g_SkillTargetHitResultPool.Alloc();
    pData->by05 = 0;
    pData->dw38 = 0;
    pData->dw3C = 0;
    pData->dw24 = 0;
    pData->dw40 = 0;
    pData->pDamageReturn = NULL;
    pData->pLinkShare = NULL;
    pData->pPartySplit = NULL;
    pData->dw1C = 0;
    pData->byInUse = 1;
    return pData;
}

// sub_5AA0C0
void SkillTargetBlock_Delete(BYTE** ppBlock)
{
    Skill::sSkillPreEngageData* pBlock = (Skill::sSkillPreEngageData*)*ppBlock;
    if (!pBlock)
        return;
    if (pBlock->byInUse)
    {
        pBlock->byInUse = 0;
        ((Skill::sSkillPreEngageData*)*ppBlock)->Clear();
        g_SkillPreEngageDataPool.Free((Skill::sSkillPreEngageData*)*ppBlock);
    }
    *ppBlock = NULL;
}

namespace
{

// The 12 bytes of a target position (CMsg::Read / PopBack of a 12-byte block).
struct SKILL_POS12
{
    float x;
    float y;
    float z;
};

} // namespace

// sub_5AA480: the vectors are emptied with erase(begin, end) (sub_48E200 / sub_5ADB00).
void Skill::sSkillPreEngageData::Read(CMsg* pMsg, BOOL bFromRequest)
{
    if (!bFromRequest)
        pMsg->Read(dwSkillID);
    pMsg->Read(byFlag);
    dw14 = 0;
    dwTargetID = 0;
    if (byFlag & 1)
    {
        vecTargets.erase(vecTargets.begin(), vecTargets.end());
        SKILLOBJ_TARGET target;
        target.dwGameID = 0;
        pMsg->Read(target.dwGameID);
        target.by04 = 0;
        target.by05 = 100;
        vecTargets.push_back(target);
        if (!dwTargetID)
            dwTargetID = target.dwGameID;
        if (!dw14)
            dw14 = target.dwGameID;
    }
    if (byFlag & 2)
    {
        vecPos.erase(vecPos.begin(), vecPos.end());
        SKILL_TARGET_POS pos;
        pos.wRegionID = 0;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        pMsg->Read(pos.wRegionID);
        pMsg->Read(*(SKILL_POS12*)&pos.x);
        vecPos.push_back(pos);
    }
}

// sub_5AA630: the first elements through checked iterators (Xran on an empty range).
void Skill::sSkillPreEngageData::Write(CMsg* pMsg)
{
    pMsg->WriteBytes(&dwSkillID, 4);
    pMsg->WriteBytes(&byFlag, 1);
    if ((byFlag & 1) && !vecTargets.empty())
        pMsg->WriteBytes(&vecTargets[0], 4);
    if ((byFlag & 2) && !vecPos.empty())
    {
        pMsg->WriteBytes(&vecPos[0].wRegionID, 2);
        pMsg->WriteBytes(&vecPos[0].x, 12);
    }
}

// sub_5A9BF0
void SkillParamStatus_Delete(SKILL_PARAM_STATUS** ppData)
{
    SkillData_Delete(g_SkillParamStatusPool, ppData);
}

// sub_5A9C70
void SkillDamageReturnData_Delete(Skill::sDamageReturnData** ppData)
{
    SkillData_Delete(g_SkillDamageReturnDataPool, ppData);
}

// sub_5A9F50: the two lists are released before the block goes back.
void SkillTargetHitResult_Delete(Skill::sTargetHitResult** ppResult)
{
    Skill::sTargetHitResult* pResult = *ppResult;
    if (!pResult)
        return;
    if (pResult->byInUse)
    {
        pResult->byInUse = 0;
        pResult->ClearHits();
        pResult->ClearStatus();
        g_SkillTargetHitResultPool.Free(*ppResult);
    }
    *ppResult = NULL;
}

// sub_593ED0
void Skill::sTargetHitResult::ApplyStatus(CGObjChar* pTarget)
{
    BOOL bAdded = FALSE;
    for (std::list<sAbnormalStatus*>::iterator it = listStatus.begin(); it != listStatus.end();
         ++it)
    {
        if (pTarget->m_AbnormalStatus.AddStatus(*it))
            bAdded = TRUE;
    }
    if (bAdded)
        pTarget->m_AbnormalStatus.SendUpdate();
}

// sub_5A9BC0
SKILL_PARAM_STATUS* SkillParamStatus_New()
{
    SKILL_PARAM_STATUS* pData = g_SkillParamStatusPool.Alloc();
    pData->dwTick = 0;
    pData->pSkill = NULL;
    pData->dw10 = 0;
    pData->apParam[0] = NULL;
    pData->apParam[1] = NULL;
    pData->apParam[2] = NULL;
    pData->apParam[4] = NULL;
    pData->apParam[5] = NULL;
    pData->apParam[6] = NULL;
    pData->apParam[7] = NULL;
    pData->byInUse = 1;
    return pData;
}

// sub_5A9FF0
SKILL_STATUS_RESIST_ENTRY* SkillRecoveryStatus_New()
{
    SKILL_STATUS_RESIST_ENTRY* pEntry = g_SkillRecoveryStatusPool.Alloc();
    pEntry->byInUse = 1;
    return pEntry;
}

// sub_5AA000 (pointer in esi). eax is the Free result or the entry; the callers ignore it.
void SkillRecoveryStatus_Delete(SKILL_STATUS_RESIST_ENTRY** ppEntry)
{
    SkillData_Delete(g_SkillRecoveryStatusPool, ppEntry);
}

// sub_5AA0B0
BYTE* SkillTargetBlock_New()
{
    Skill::sSkillPreEngageData* pBlock = g_SkillPreEngageDataPool.Alloc();
    pBlock->byInUse = 1;
    return (BYTE*)pBlock;
}

// sub_5AA130
Skill::sSingleHitResult* SkillSingleHitResult_New()
{
    Skill::sSingleHitResult* pData = g_SkillSingleHitResultPool.Alloc();
    pData->byInUse = 1;
    return pData;
}

// sub_5AA190
Skill::sAbnormalStatus* SkillAbnormalStatus_New()
{
    Skill::sAbnormalStatus* pData = g_SkillAbnormalStatusPool.Alloc();
    pData->byInUse = 1;
    return pData;
}

// sub_5AA1F0
Skill::sHitResult* SkillHitResult_New()
{
    Skill::sHitResult* pData = g_SkillHitResultPool.Alloc();
    pData->byInUse = 1;
    return pData;
}

// sub_597950
Skill::sAbnormalStatus* Skill::sTargetHitResult::NewStatus()
{
    sAbnormalStatus* pStatus = SkillAbnormalStatus_New();
    listStatus.push_back(pStatus);
    return pStatus;
}

// sub_597A00
Skill::sTargetHitResult* Skill::sHitResult::NewTarget()
{
    sTargetHitResult* pTarget = SkillTargetHitResult_New();
    listTarget.push_back(pTarget);
    return pTarget;
}

// sub_597990
void Skill::sHitResult::ClearTargets()
{
    for (std::list<sTargetHitResult*>::iterator it = listTarget.begin(); it != listTarget.end();
         ++it)
    {
        SkillTargetHitResult_Delete(&*it);
    }
    listTarget.clear();
}

// sub_5AA140
void SkillSingleHitResult_Delete(Skill::sSingleHitResult** ppResult)
{
    SkillData_Delete(g_SkillSingleHitResultPool, ppResult);
}

// sub_5AA1A0
void SkillAbnormalStatus_Delete(Skill::sAbnormalStatus** ppStatus)
{
    SkillData_Delete(g_SkillAbnormalStatusPool, ppStatus);
}

// sub_5AA270
BYTE* SkillPlace_New()
{
    Skill::sMoveResult* pPlace = g_SkillMoveResultPool.Alloc();
    pPlace->byInUse = 1;
    return (BYTE*)pPlace;
}

// sub_5AA2D0
BYTE* SkillFlight_New()
{
    Skill::sBowShotResult* pFlight = g_SkillBowShotResultPool.Alloc();
    pFlight->byInUse = 1;
    return (BYTE*)pFlight;
}

// sub_5AA450: the binary leaves the status in eax (the callers ignore it).
void AbnormalStatus_SetIndex(Skill::sAbnormalStatus* pStatus, BYTE byIndex)
{
    pStatus->byIndex = byIndex;
    DWORD dwMask = g_adwAbnormalStatusMask[byIndex];
    pStatus->dwMask = dwMask;
    pStatus->byKind = 0;
    if (dwMask & 0x3F)
        pStatus->byKind = 1;
    else if (dwMask & 0x17FEFC0)
        pStatus->byKind = 2;
}

// sub_5AA600: the binary leaves the target ID or the eax of the push_back in eax (the callers
// ignore it).
void SkillTargetBlock_Init(BYTE* pBlock, DWORD dwSkillID, DWORD dwTargetID, BYTE bTarget)
{
    Skill::sSkillPreEngageData* pData = (Skill::sSkillPreEngageData*)pBlock;
    if (bTarget == 1 && dwTargetID)
    {
        SKILLOBJ_TARGET target;
        target.dwGameID = dwTargetID;
        target.by04 = 0;
        target.by05 = 100;
        pData->vecTargets.push_back(target);
    }
    pData->dwSkillID = dwSkillID;
    pData->byFlag = bTarget;
}
