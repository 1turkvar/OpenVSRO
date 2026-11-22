#include "SR_GameServer/GObjPC.h"

#include "SR_GameServer/UsedItemLimit.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/OpenMarketAgent.h"
#include "SR_GameServer/GObjPC_Calls.h"

// GObjPC_Services.cpp: the slots of CGObjPC about the timed services of the player (the service
// set of the timed job manager +0x1DFC, slot 374; 0x4F0F30 .. 0x4F10C3): the gold time bonus
// (kind 3), the premium play state and the quests of a composite item (kind 5 with the value
// 'UQL1').

namespace
{

// Slot 29 of the composite item services.
const int SERVICE_COMPOSITE_QUEST = 0x55514C31;

// The timed job of a service entry (+0x14).
inline void* ServiceEntry_GetTimedJob(GOBJ_SERVICE_ENTRY* pEntry)
{
    return *(void**)((BYTE*)pEntry + 0x14);
}

inline GOBJ_SERVICE_SET* PC_ServiceSet(CGObjPC* pPC)
{
    return (GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr;
}

} // namespace

// 177 (0x4F0F30): the player has the composite item quest service of the ID.
int CGObjPC::IsQuestByCompositeItem(DWORD dwArg1)
{
    if (!vf374())
        return 0;
    return GObjServiceSet_FindKind5((GOBJ_SERVICE_SET*)vf374(), SERVICE_COMPOSITE_QUEST,
                                    (int)dwArg1) != NULL;
}

// 178 (0x4F0F70): one use of the quest service of the ID while it has uses left and its slot 7
// allows it (1).
int CGObjPC::UseQuestByCompositeItem(DWORD dwArg1)
{
    GOBJ_SERVICE_ENTRY* pEntry =
        GObjServiceSet_FindKind5(PC_ServiceSet(this), SERVICE_COMPOSITE_QUEST, (int)dwArg1);
    if (!pEntry)
        return 0;
    void* pJob = ServiceEntry_GetTimedJob(pEntry);
    if (!pJob || !(BYTE)((CCompositeItemWork*)pJob)->GetRemainCount()
        || TimedJob_Slot7(pJob, 0) != 1)
        return 0;
    ((CCompositeItemWork*)pJob)->UseOnce();
    return 1;
}

// 179 (0x4F0FD0): the uses left of the quest service of the ID, 0 without one.
BYTE CGObjPC::GetRemainCountOfQuestByCompositeItem(DWORD dwArg1)
{
    GOBJ_SERVICE_ENTRY* pEntry =
        GObjServiceSet_FindKind5(PC_ServiceSet(this), SERVICE_COMPOSITE_QUEST, (int)dwArg1);
    if (!pEntry)
        return 0;
    void* pJob = ServiceEntry_GetTimedJob(pEntry);
    if (!pJob)
        return 0;
    return (BYTE)((CCompositeItemWork*)pJob)->GetRemainCount();
}

// 180 (0x4F1000): the uses the quest service of the ID started with, 0 without one.
BYTE CGObjPC::GetMaxCountOfQuestByCompositeItem(DWORD dwArg1)
{
    GOBJ_SERVICE_ENTRY* pEntry =
        GObjServiceSet_FindKind5(PC_ServiceSet(this), SERVICE_COMPOSITE_QUEST, (int)dwArg1);
    if (!pEntry)
        return 0;
    void* pJob = ServiceEntry_GetTimedJob(pEntry);
    if (!pJob)
        return 0;
    return (BYTE)((CCompositeItemWork*)pJob)->GetMaxCount();
}

// 175 (0x4F1030): the gold time service (kind 3) runs its bonus time (sub_653510).
int CGObjPC::IsUsingBunusTimeOfGoldTimeItem()
{
    if (!vf374() || !reinterpret_cast<CTimedJobManager*>(vf374())->HasJobOfCategory(3))
        return 0;
    GOBJ_SERVICE_ENTRY* pEntry = GObjServiceSet_FindByKind(PC_ServiceSet(this), 3);
    if (!pEntry)
        return 0;
    return reinterpret_cast<CTJ_PremiumKeeper*>(pEntry)->IsBonusTime();
}

// 176 (0x4F1080): the gold time service (kind 3) is in its premium play state (slot 32 of its
// item is 0).
int CGObjPC::IsPremiumItemPlayState()
{
    if (!vf374() || !reinterpret_cast<CTimedJobManager*>(vf374())->HasJobOfCategory(3))
        return 0;
    GOBJ_SERVICE_ENTRY* pEntry = GObjServiceSet_FindByKind(PC_ServiceSet(this), 3);
    if (!pEntry)
        return 0;
    return GServiceItem_Slot32(pEntry->pItem) == 0;
}
