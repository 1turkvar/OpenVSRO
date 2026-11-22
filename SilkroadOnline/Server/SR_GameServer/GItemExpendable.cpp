#include "SR_GameServer/GItemExpendable.h"

#include <math.h>
#include <time.h>

#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/IBSNet.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefDataMisc.h"
#include "ServerCommon/GuildCommon.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObjExtern.h"
#include "SR_GameServer/Guild.h"
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/OpenMarketAgent.h"
#include "SR_GameServer/OpenMarketMgr.h"
#include "SR_GameServer/AsyncJobMgr.h"
#include "SR_GameServer/AsyncQuery_Siege.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GCharAbnormalStatusMgr.h"
#include "SR_GameServer/EventHandlers.h"
#include "SR_GameServer/AsyncQuery_LogWriter.h"
#include "NavMesh_new/RegionManagerBody.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/AsyncQuery_Storage.h"
#include "SR_GameServer/AsyncQuery_TimedJob.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/FMarketManager.h"
#include "SR_GameServer/GItemCOSSummoner.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/GItemMonsterCapsule.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjSiegeObject.h"
#include "SR_GameServer/GObjSiegeStruct.h"
#include "SR_GameServer/GSkillObject.h"
#include "SR_GameServer/GStorageOP.h"

#include <stdlib.h>
#include <string>
#include "BSNet/Msg.h"
#include "ServerCommon/GameWorldCommon.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorld_Siege.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/Game.h"
#include <set>
#include "ServerCommon/RefDataDrop.h"
#include "SR_GameServer/GObjPCTokenMap.h"
#include "SR_GameServer/MapFind.h"
#include "SR_GameServer/PotionRecovery.h"
#include "SR_GameServer/GObj.h"

namespace
{

const char s_szGItemExpendableFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GItemExpendable.cpp";

// The abnormal state manager of a character (+0xD30, sub_4A56C0 CureStatus).
inline CGCharAbnormalStatusMgr* GItemExpendable_StatusMgr(void* pChar)
{
    return (CGCharAbnormalStatusMgr*)((BYTE*)pChar + 0xD30);
}

inline CInstanceItem* GItemExpendable_Record(CGItem* pItem)
{
    return static_cast<CInstanceItem*>(pItem->m_pRecord);
}

// The stack count column (Data, +0x38) through the plain record setter.
inline void GItemExpendable_StoreCount(CGItem* pItem, int nCount)
{
    GItemExpendable_Record(pItem)->SetColumn(&InstanceItemData::Data, nCount);
}

// TypeID 3-3-13-15 (bit 1 clear).
inline BOOL GItemExpendable_Is3_3_13_15(WORD wTypeID)
{
    return !(wTypeID & 2) && (wTypeID & 0x1C) == 0xC && (wTypeID & 0x60) == 0x60 &&
           (wTypeID & 0x780) == 0x680 && (wTypeID & 0xF800) == 0x7800;
}

}  // namespace

// sub_4A0B50: the member pointer and its parameter (8 bytes in this build) are NULL / 0.
CChunkAllocatorST<CGItemExpendable> g_GItemExpendablePool(NULL, 0, 500, "CGItemExpendable");

namespace
{

// ---------------------------------------------------------------------------------------------
// The scrolls (slot 307) and the siege items


// The first DWORD of the world position of an object (slot 5), as the world manager takes it.
inline DWORD GItemExpendable_WorldRegion(CGObj* pObj)
{
    GOBJ_POSITION pos;
    return *(const DWORD*)pObj->GetWorldID(&pos);
}

inline const GOBJ_PLACE* GItemExpendable_Place(CGObj* pObj)               // +0x7C
{
    return (const GOBJ_PLACE*)((const BYTE*)pObj + 0x7C);
}

// The target of a siege guard / object item: fortress ID, region, position.
struct SIEGE_ITEM_TARGET
{
    DWORD   dwFortressID;
    WORD    wRegionID;
    float   afPos[3];
};

inline void GItemExpendable_ReadSiegeTarget(CMsg* pMsg, SIEGE_ITEM_TARGET* pTarget)
{
    pTarget->afPos[0] = 0.0f;
    pTarget->afPos[1] = 0.0f;
    pTarget->afPos[2] = 0.0f;
    pTarget->dwFortressID = 0;
    pTarget->wRegionID = 0;
    pMsg->Read(pTarget->dwFortressID);
    pMsg->Read(pTarget->wRegionID);
    pMsg->Read(pTarget->afPos[0]);
    pMsg->Read(pTarget->afPos[1]);
    pMsg->Read(pTarget->afPos[2]);
}

// The distance from the owner to pPos in *pwRegion is not over wRange.
inline BOOL GItemExpendable_IsInRange(CGObj* pOwner, const float* pPos, const WORD* pwRegion,
                                      WORD wRange)
{
    const GOBJ_PLACE* pPlace = GItemExpendable_Place(pOwner);
    float afFrom[3];
    afFrom[0] = pPlace->x;
    afFrom[1] = pPlace->y;
    afFrom[2] = pPlace->z;
    WORD wOwnerRegion;
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, afFrom, pPos, pOwner->GetRegionID(&wOwnerRegion), pwRegion);
    float fSquare = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0] +
                    afOffset[2] * afOffset[2];
    double dDistance = sqrt(fSquare);
    return !((double)(int)wRange < dDistance);
}

// sub_49DC80 / sub_49E0B0: 0x18D8 out of the item's Range, 0x18D9 when the position is refused.
BOOL GItemExpendable_CheckSiegeTarget(CGObj* pOwner, const SIEGE_ITEM_TARGET& target,
                                      const RefObjItem* pRef, WORD* pwResult)
{
    float afPos[3];
    afPos[0] = target.afPos[0];
    afPos[1] = target.afPos[1];
    afPos[2] = target.afPos[2];
    WORD wRegion = target.wRegionID;
    if (!GItemExpendable_IsInRange(pOwner, afPos, &wRegion, pRef->Range))
    {
        *pwResult = 0x18D8;
        return FALSE;
    }
    GOBJ_PLACE place;
    place.wRegionID = target.wRegionID;
    place.x = afPos[0];
    place.y = afPos[1];
    place.dw00 = 0;
    place.dw04 = 0;
    place.z = afPos[2];
    DWORD dwResult = g_pRegionManager->ResolveMove(
        0, 1, (GOBJ_PLACE*)GItemExpendable_Place(pOwner), &place, 0, NULL);
    if ((dwResult & 0x10000000) || (dwResult & 1))
    {
        *pwResult = 0x18D9;
        return FALSE;
    }
    return TRUE;
}

// The object of Params[0].Desc: NULL (5) for an empty or "xxx" name.
const BYTE* GItemExpendable_FindParamObj(const RefObjItem* pRef, WORD* pwResult)
{
    const std::string& strCodeName = pRef->Params[0].Desc;
    if (strCodeName.size())
    {
        if (!Util_StrCmpNoCase(strCodeName.c_str(), "xxx"))
        {
            *pwResult = 5;
            return NULL;
        }
        const BYTE* pObj =
            GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(), strCodeName);
        if (pObj)
            return pObj;
    }
    *pwResult = 5;
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// The checks of the data stream items (the helpers of sub_49F590, GS24)


// The rent end time of a pet record (+0x70) as a CDateTime.
inline CDateTime GItemExpendable_RentEnd(CGObj* pCOSObj)
{
    const TIMESTAMP_STRUCT& ts = static_cast<CInstanceCOS*>(pCOSObj->m_pRecord)->RentEndTime;
    return CDateTime(ts.year, ts.month, ts.day, ts.hour, ts.minute, ts.second);
}

inline CInstanceObj* GItem_GetRecordObj(CGItem* pItem)
{
    return GObj_Cast(pItem)->m_pRecord;
}

inline const RefObjItem* GItem_GetRefItem(CGItem* pItem)
{
    return (const RefObjItem*)GItem_GetRecordObj(pItem)->m_pRefObj;
}

// The owner of an item (+0x14C, CGItem::m_pOwner).
inline CGObjChar* GItem_GetOwner(CGItem* pItem)
{
    return (CGObjChar*)pItem->m_pOwner;
}

// The tags of the data streams (sDataStream::m_dw04, RefObjItem_ParseDataStreams).
enum
{
    DATA_STREAM_BCS1 = 0x42435331,      // BUF_CHARACTER_STATUS
    DATA_STREAM_BFI1 = 0x42464931,      // BUFF_ITEM
    DATA_STREAM_PSU1 = 0x50535531,      // PSU
    DATA_STREAM_UIL1 = 0x55494C31,      // UIL
    DATA_STREAM_UIU1 = 0x55495531,      // UIU
    DATA_STREAM_UQL1 = 0x55514C31,      // UQL
    DATA_STREAM_USU1 = 0x55535531,      // USU
};

// The ID of a skill (+4).
inline DWORD RefSkill_GetID(const RefSkill* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 4);
}

// The duration of a skill in seconds: the DWORD (ms) its +0x280 points to, / 1000.
inline DWORD RefSkill_GetDurationSec(const RefSkill* pSkill)
{
    return **(const DWORD* const*)((const BYTE*)pSkill + 0x280) / 1000;
}

// The TypeID test of the time limited items of sub_49F590: 3-3-13-15 and the flag of Params[5].
inline BOOL GItem_IsTimeLimitItem(CGItem* pItem, const RefObjItem* pRef, BYTE byFlag)
{
    WORD wTypeID;
    return TypeID_Is3_3_13_15(GObj_Cast(pItem)->GetTID(&wTypeID)) &&
           ((BYTE)pRef->Params[5].Param & byFlag);
}

// sub_49A390 with the 64-bit ID of the item (CGItem slot 319) and 0 as the last argument.
inline int GItem_RegisterTimedJob(CGObjPC* pPC, CGItem* pItem, int nKind, DWORD dwRefID,
                                  DWORD dwEndTime, int nArg5, int nArg6, int nArg7, int nArg8,
                                  int nArg9)
{
    __int64 nItemID = pItem->GetSerial();
    return GObjPC_RegisterTimedJob(pPC, nKind, dwRefID, dwEndTime, nArg5, nArg6, nArg7, nArg8,
                                   nArg9, nItemID, 0);
}

// The notice of a tag to the timed job manager: the reference object ID of the item, its
// inventory slot (from 13 on), then slot 5 of the manager.
inline void GItem_NotifyTimedJob(CGObjPC* pPC, CGItem* pItem, DWORD dwOp, DWORD dwTag,
                                 BYTE byValue, DWORD dwID)
{
    void* pMgr = GObjPC_GetServiceSet(pPC);
    DWORD dwRefObjID = GObj_Cast(pItem)->GetRefObjID();
    BYTE bySlot = GStorage_FindItemSlotFrom((CGStorage*)((BYTE*)pPC + 0x1C10), pItem, 13);
    TimedJobMgr_NotifyItemJob(pMgr, dwOp, bySlot, byValue, dwRefObjID, dwTag, 0, dwID, 0);
}

typedef std::map<std::string, const BYTE*> RefByNameMap;

typedef std::map<DWORD, const BYTE*> RefByIDMap;

typedef std::multimap<DWORD, const BYTE*> RefByIDMultiMap;

typedef std::map<int, std::vector<DWORD>*> RefListByIDMap;

typedef std::vector<const BYTE*> RefVector;

// The parameters of the world references: group name -> parameter record (std::string name
// +0x20, value +0x3C, type +0x58).
typedef std::multimap<std::string, const BYTE*> RefParamMap;

template <class T>
inline T& RefData_Member(CGameReferenceData* pRef, DWORD dwOffset)
{
    return *(T*)((BYTE*)pRef + dwOffset);
}

inline const std::string& RefData_String(const BYTE* p, DWORD dwOffset)
{
    return *(const std::string*)(p + dwOffset);
}

// CompareStringA(0x400, dwFlags) == CSTR_EQUAL, the length of psz2 taken first.
inline BOOL IsSameString(const char* psz1, const char* psz2, DWORD dwFlags)
{
    int n2 = lstrlenA(psz2);
    int n1 = lstrlenA(psz1);
    return CompareStringA(0x400, dwFlags, psz1, n1, psz2, n2) == CSTR_EQUAL;
}

}  // namespace

void CPotionRecovery::Init(CGObjChar* pOwner)
{
    Clear();
    m_pOwner = pOwner;
}

void CPotionRecovery::Clear()
{
    for (int i = 0; i < 2; ++i)
        m_list[i].clear();
}

void CPotionRecovery::Tick()
{
    int nHP = 0;
    int nMP = 0;
    for (int i = 0; i < 2; ++i)
    {
        RecoveryList& list = m_list[i];
        if (!list.size())
            continue;
        POTION_RECOVERY& entry = list.front();
        if (entry.nTicks <= 0)
            BSAssertFail();
        if (i == 0)
            nHP = entry.nAmount;
        else
            nMP = entry.nAmount;
        if (--entry.nTicks <= 0)
            list.erase(list.begin());
    }
    if (nHP > 0 || nMP > 0)
        GObjChar_Recover(m_pOwner, nHP, nMP, 0x20);
}

void CPotionRecovery::Add(BOOL bOverTime, int nHP, int nMP)
{
    CGObj* pOwner = GObj_Cast(m_pOwner);
    if (!bOverTime)
    {
        int nGiveHP = 0;
        int nGiveMP = 0;
        for (int i = 0; i < 2; ++i)
        {
            int nAmount = i ? nMP : nHP;
            if (!nAmount)
                continue;
            int nCur = i ? pOwner->GetCurMP() : pOwner->GetCurHP();
            int nMax = i ? pOwner->GetMaxMP() : pOwner->GetMaxHP();
            int nOver = nCur + nAmount - nMax;
            RecoveryList& list = m_list[i];
            if (nOver > 0)
            {
                list.clear();
            }
            else
            {
                // Keep the entries up to the one that overflows the maximum.
                for (RecoveryList::iterator it = list.begin(); it != list.end(); ++it)
                {
                    nOver += it->nTicks * it->nAmount;
                    if (nOver > 0)
                    {
                        ++it;
                        while (it != list.end())
                            it = list.erase(it);
                        break;
                    }
                }
            }
            if (i == 0)
                nGiveHP = nHP;
            else
                nGiveMP = nMP;
        }
        GObjChar_Recover(m_pOwner, nGiveHP, nGiveMP, 0x20);
        return;
    }

    int nGiveHP = 0;
    int nGiveMP = 0;
    if (nHP > 0)
    {
        int nMaxHP = pOwner->GetMaxHP();
        int nCurHP = pOwner->GetCurHP();
        if (nCurHP + GetQueued(0) <= nMaxHP)
        {
            POTION_RECOVERY entry(nHP);
            nGiveHP = entry.nAmount;
            m_list[0].push_back(entry);
        }
    }
    if (nMP > 0)
    {
        int nMaxMP = pOwner->GetMaxMP();
        int nCurMP = pOwner->GetCurMP();
        // BUG(GS-450): MP is queued only below the maximum, HP up to and at it.
        if (nCurMP + GetQueued(1) < nMaxMP)
        {
            POTION_RECOVERY entry(nMP);
            nGiveMP = entry.nAmount;
            m_list[1].push_back(entry);
        }
    }
    if (nGiveHP > 0 || nGiveMP > 0)
        GObjChar_Recover(m_pOwner, nGiveHP, nGiveMP, 0x20);
}

// sub_49A840
CGObj* GObjPool_New3_3()
{
    CGItemExpendable* pItem = g_GItemExpendablePool.Alloc();
    pItem->Reset();
    pItem->m_byInUse = 1;
    return pItem;
}

CGItemExpendable::CGItemExpendable()
{
}

CGItemExpendable::~CGItemExpendable()
{
}

void CGItemExpendable::Reset()
{
    CGItem::Reset();
}

void CGItemExpendable::FreeToPool(CGObj** ppObj)
{
    if (!*ppObj)
        return;
    if ((*ppObj)->m_byInUse)
    {
        (*ppObj)->m_byInUse = 0;
        (*ppObj)->Release();
        g_GItemExpendablePool.Free(static_cast<CGItemExpendable*>(*ppObj));
        *ppObj = NULL;
        return;
    }
    LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
              "CGItemExpendable");
    BSAssertFail();
    *ppObj = NULL;
}

void CGItemExpendable::Release()
{
    CGItem::Release();
}

int CGItemExpendable::CheckUnequip(WORD* pwError)
{
    *pwError = 3;
    return 0;
}

int CGItemExpendable::CheckEquip(WORD* pwError)
{
    *pwError = 3;
    return 0;
}

CGItem* CGItemExpendable::SplitStack(int nCount)
{
    WORD wTypeID;
    if (GItemExpendable_Is3_3_13_15(*GetTID(&wTypeID)))
    {
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        if (pRef->Params[5].Param & 2)
            return NULL;
    }
    int nCurCount = GetStockCount();
    if (nCurCount <= nCount)
    {
        BSAssertFail();
        if (nCount >= nCurCount)
            return NULL;
    }
    SetStockCount(nCurCount - nCount);
    CGItem* pNew = static_cast<CGItem*>(CloneItem(NULL));
    if (!pNew)
    {
        BSAssertFail();
        return NULL;
    }
    pNew->SetStockCount(nCount);
    return pNew;
}

int CGItemExpendable::DecStockCount(int nCount)
{
    int nCurCount = GetStockCount();
    if (nCurCount <= nCount &&
        !BSAssertDialog(3619, s_szGItemExpendableFile, "cur_stock_count > count_to_dec"))
    {
        DebugBreak();
    }
    nCurCount -= nCount;
    SetStockCount(nCurCount);
    return nCurCount;
}

int CGItemExpendable::GetStockCount()
{
    return GItemExpendable_Record(this)->Data;
}

int CGItemExpendable::SetStockCount(int nCount)
{
    if (nCount < 0)
    {
        BSAssertFail();
        nCount = 0;
    }
    GItemExpendable_StoreCount(this, nCount);
    return nCount;
}

int CGItemExpendable::AddStockCount(int nDelta)
{
    CInstanceItem* pRecord = GItemExpendable_Record(this);
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    // Compared unsigned against MaxStack (the sum is not negative there).
    unsigned int nMaxStack = (unsigned int)static_cast<RefObjItem*>(pRecord->m_pRefObj)->MaxStack;
    int nCount = GItemExpendable_Record(this)->Data + nDelta;
    if (nCount < 0)
        GItemExpendable_StoreCount(this, 0);
    else if ((unsigned int)nCount > nMaxStack)
        GItemExpendable_StoreCount(this, (int)nMaxStack);
    else
        GItemExpendable_StoreCount(this, nCount);
    return GItemExpendable_Record(this)->Data;
}

int CGItemExpendable::IsFullStack()
{
    return GItemExpendable_IsFullStack(this);
}

WORD CGItemExpendable::CheckEquipSlot(CGObjPC* pPC, BYTE bySlot)
{
    if (IsBullet() == 1 && bySlot == 7)
        return 1;
    return 0x180E;
}

// ---------------------------------------------------------------------------------------------
// Searches of the service set

BOOL GObjServiceSet_HasOtherKind11(GOBJ_SERVICE_SET* pSet, int nValue)
{
    for (std::set<GOBJ_SERVICE_ENTRY*>::iterator it = pSet->setEntry.begin();
         it != pSet->setEntry.end(); ++it)
    {
        CGServiceItem* pItem = (*it)->pItem;
        if (GServiceItem_GetKind(pItem) == 11 && GServiceItem_Slot27(pItem) != nValue)
            return TRUE;
    }
    return FALSE;
}

BOOL GObjServiceSet_HasKind10(GOBJ_SERVICE_SET* pSet, int nValue)
{
    for (std::set<GOBJ_SERVICE_ENTRY*>::iterator it = pSet->setEntry.begin();
         it != pSet->setEntry.end(); ++it)
    {
        CGServiceItem* pItem = (*it)->pItem;
        if (GServiceItem_GetKind(pItem) == 10 && GServiceItem_Slot29(pItem) == nValue)
            return TRUE;
    }
    return FALSE;
}

GOBJ_SERVICE_ENTRY* GObjServiceSet_FindKind5(GOBJ_SERVICE_SET* pSet, int nValue29, int nValue30)
{
    for (std::set<GOBJ_SERVICE_ENTRY*>::iterator it = pSet->setEntry.begin();
         it != pSet->setEntry.end(); ++it)
    {
        GOBJ_SERVICE_ENTRY* pEntry = *it;
        if (GServiceItem_GetKind(pEntry->pItem) == 5 &&
            GServiceItem_Slot29(pEntry->pItem) == nValue29 &&
            GServiceItem_Slot30(pEntry->pItem) == nValue30)
        {
            return pEntry;
        }
    }
    return NULL;
}

int GObjPC_RegisterTimedJob(CGObjPC* pPC, int nKind, DWORD dwRefID, DWORD dwEndTime, int nArg5,
                            int nArg6, int nArg7, int nArg8, int nArg9, __int64 nItemID,
                            int nArg12)
{
    if (!GObjPC_GetServiceSet(pPC))
        return 0;
    return GObjServiceSet_Sub655BE0(GObjPC_GetServiceSet(pPC), nKind, (int)dwRefID,
                                    (int)dwEndTime, nArg5, nArg6, nArg7, nArg8, nArg9, nItemID,
                                    nArg12);
}

// sub_49A400
int GObjPC_HasServiceOfKind(CGObjPC* pPC, BYTE byKind)
{
    if (!GObjPC_GetServiceSet(pPC))
        return 0;
    CTimedJobManager* pMgr = reinterpret_cast<CTimedJobManager*>(GObjPC_GetServiceSet(pPC));
    return pMgr->HasJobOfCategory(byKind);
}

BOOL GObjPC_HasServiceKind10(CGObjPC* pPC, int nValue)
{
    if (!GObjPC_GetServiceSet(pPC))
        return FALSE;
    return GObjServiceSet_HasKind10(GObjPC_GetServiceSet(pPC), nValue);
}

BOOL GObjPC_HasServiceKind5(CGObjPC* pPC, int nValue29, int nValue30)
{
    if (!GObjPC_GetServiceSet(pPC))
        return FALSE;
    return GObjServiceSet_FindKind5(GObjPC_GetServiceSet(pPC), nValue29, nValue30) != NULL;
}

DWORD GObjPC_Sub49A1B0(const BYTE* pBlock)
{
    const BYTE* pObj = *(const BYTE* const*)(pBlock + 0x1F0);
    if (!pObj)
        return 0;
    const BYTE* pRef = *(const BYTE* const*)(pObj + 0x18);
    if (!pRef)
        return 0;
    const BYTE* p8 = *(const BYTE* const*)(pRef + 8);
    return **(const DWORD* const*)(p8 + 0x4A4);
}

// ---------------------------------------------------------------------------------------------
// The use of the expendables

WORD CGItemExpendable::DoJob(int* pnCount, CMsg* pMsg, DWORD dwArg3)
{
    if (!OwnerPC() || !GObj_Cast(OwnerPC())->IsPC())
    {
        BSAssertFail();
        return 2;
    }
    WORD wResult = 0x183E;
    int nCount = GetStockCount();
    *pnCount = nCount;
    if (!nCount)
    {
        BSAssertFail();
        return 1;
    }
    int nUsed = 1;
    WORD wTypeID;
    switch ((*GetTID(&wTypeID) >> 7) & 0xF)
    {
    case 1:
        switch (*GetTID(&wTypeID) >> 11)
        {
        case 4:
        case 5:
        case 6:
        case 7:
        case 9:
            UsePetItem(pMsg, &wResult, dwArg3);
            break;
        case 10:
            UseSiegeSkillOnStruct(pMsg, &wResult, dwArg3);
            break;
        default:
            UsePotion(pMsg, &wResult, dwArg3);
            break;
        }
        break;
    case 2:
        if ((*GetTID(&wTypeID) & 0xF800) == 0x3800)
            UsePetItem(pMsg, &wResult, dwArg3);
        else
            UsePotion(pMsg, &wResult, dwArg3);
        break;
    case 3:
        UseSummonOrScroll(pMsg, &wResult, dwArg3);
        break;
    case 6:
        if ((*GetTID(&wTypeID) >> 11) == 2)
        {
            UseSiegeSkillOnEnemy(pMsg, &wResult, dwArg3);
            break;
        }
        if (GObj_Cast(OwnerPC())->m_pLifeState[0x11] != 1)
            return 0x186B;
        wResult = 1;
        break;
    case 9:
    case 15:
        wResult = 1;
        break;
    case 12:
        switch (*GetTID(&wTypeID) >> 11)
        {
        case 1:
        case 2:
        case 3:
            UseGuildItem(&wResult, pMsg);
            break;
        case 5:
            GItemExpendable_RegisterCollectionBook((CGObjChar*)OwnerPC(), this, &wResult);
            break;
        case 7:
            GItemExpendable_EnterInstanceWorld(this, (CGObjChar*)OwnerPC(), &wResult);
            break;
        }
        break;
    case 13:
        if ((*GetTID(&wTypeID) & 0xF800) == 0x6000)
            ExtendPetRentTime(pMsg, &wResult, &nUsed, dwArg3);
        else
            UseMiscItem(pMsg, &wResult, &nUsed, dwArg3);
        break;
    }
    if (wResult != 1)
        return wResult;
    *pnCount = nCount - nUsed;
    if (*pnCount < 0)
        BSAssertFail();
    return 1;
}

void CGItemExpendable::GetPotionAmounts(int* pnHP, BOOL* pbOverTime, int* pnMP)
{
    *pnMP = 0;
    *pnHP = 0;
    const RefObjItem* pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
    if (!pRef)
        BSAssertFail();
    CGObj* pOwner = GObj_Cast(OwnerPC());
    if (pRef->Params[0].Param || pRef->Params[2].Param)
    {
        if (pRef->Params[0].Param)
            *pnHP = pRef->Params[0].Param;
        if (pRef->Params[2].Param)
            *pnMP = pRef->Params[2].Param;
        int nLevel = pOwner->GetLevel() - 1;
        double dScale = pow(1.02, nLevel);
        *pnHP = (int)((pOwner->GetParam(1) / 416.0 + 1.0) * dScale * *pnHP);
        dScale = pow(1.02, nLevel);
        *pnMP = (int)((pOwner->GetParam(2) / 416.0 + 1.0) * dScale * *pnMP);
        *pbOverTime = 1;
        return;
    }
    if (!pRef->Params[1].Param && !pRef->Params[3].Param)
        return;
    if (pRef->Params[1].Param)
    {
        int nMaxHP = pOwner->GetMaxHP();
        float fRate = (float)(pRef->Params[1].Param / 100.0);
        *pnHP = (int)((double)nMaxHP * fRate);
    }
    if (pRef->Params[3].Param)
    {
        int nMaxMP = pOwner->GetMaxMP();
        float fRate = (float)(pRef->Params[3].Param / 100.0);
        *pnMP = (int)((double)nMaxMP * fRate);
    }
    *pbOverTime = 0;
}

void CGItemExpendable::GetParams6(int* pnParams)
{
    const RefObjItem* pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
    if (!pRef)
        BSAssertFail();
    for (int i = 0; i < 6; ++i)
        pnParams[i] = pRef->Params[i].Param;
}

void CGItemExpendable::UsePotion(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    WORD wTypeID;
    BYTE byTID3 = (BYTE)((*GetTID(&wTypeID) >> 7) & 0xF);
    BYTE byTID4 = (BYTE)((*GetTID(&wTypeID) >> 11) & 0x1F);
    CGObj* pOwner = GObj_Cast(OwnerPC());
    if (byTID3 == 1)
    {
        if (byTID4 == 8)
        {
            if (pOwner->GetBodyMode() == 1)
            {
                *pwResult = 0x18CE;
                return;
            }
            GObjPC_4E4D00((CGObjChar*)OwnerPC(), 5, 0);
            *pwResult = 1;
            return;
        }
        int nCoolID = 0;
        if (!GObjPC_CheckItemCooldown(OwnerPC(), &nCoolID, this))
        {
            *pwResult = 0x185B;
            return;
        }
        int nHP = 0;
        int nMP = 0;
        BOOL bOverTime;
        GetPotionAmounts(&nHP, &bOverTime, &nMP);
        if (nHP <= 0 && nMP <= 0)
        {
            *pwResult = 2;
            return;
        }
        if (GObjPC_GetStatusBlock(OwnerPC())[4] & 0x20)
        {
            // The owner's HP potion takes HP in this state; the MP comes back at once.
            pOwner->ConsumeHpMp(nHP, 0, 0x20);
            GObjChar_Recover((CGObjChar*)OwnerPC(), 0, nMP, 0x20);
        }
        else
        {
            GObjPC_AddPotionRecovery(OwnerPC(), nHP, nMP, bOverTime);
        }
        float fDelay;
        const RefObjCommonRow* pOwnerRef = GObj_Cast(OwnerPC())->m_pRecord->m_pRefObj;
        if (pOwnerRef->Country)
            fDelay = bOverTime ? 15.1f : 4.0999999f;
        else
            fDelay = bOverTime ? 1.1f : 4.0999999f;
        GObjPC_StartItemCooldown(OwnerPC(), nCoolID, fDelay);
        *pwResult = 1;
        return;
    }
    if (byTID3 != 2)
        return;
    int nCoolID = 0;
    if (!GObjPC_CheckItemCooldown(OwnerPC(), &nCoolID, this))
    {
        *pwResult = 0x185B;
        return;
    }
    float fDelay;
    if (byTID4 == 1)
    {
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        if (!pRef)
            BSAssertFail();
        int anParams[3];
        anParams[0] = pRef ? pRef->Params[0].Param : 0;
        anParams[2] = pRef ? pRef->Params[1].Param : 0;
        anParams[1] = pRef ? pRef->Params[2].Param : 0;
        int nFlag = 1;
        GItemExpendable_StatusMgr(OwnerPC())->CureStatus(
            NULL, NULL, (const ABNORMAL_CURE_CHANCE*)anParams, (const DWORD*)&nFlag);
        fDelay = 20.1f;
    }
    else
    {
        int anParams[6] = { 0, 0, 0, 0, 0, 0 };
        GetParams6(anParams);
        GItemExpendable_StatusMgr(OwnerPC())->CureStatus((const DWORD*)anParams, NULL, NULL, NULL);
        fDelay = 1.1f;
    }
    GObjPC_StartItemCooldown(OwnerPC(), nCoolID, fDelay);
    *pwResult = 1;
}

void CGItemExpendable::UseGuildItem(WORD* pwResult, CMsg* pMsg)
{
    if (!OwnerPC())
        BSAssertFail();
    CGObjPC* pPC = OwnerPC();
    CGObj* pOwner = GObj_Cast(pPC);
    WORD wTypeID;
    switch ((*GetTID(&wTypeID) >> 11) & 0x1F)
    {
    case 1:
    {
        if (pOwner->QB_IsBlocked(0x10000))
        {
            *pwResult = 0x185F;
            return;
        }
        if (pOwner->GetTeleportState() == 1)
        {
            *pwResult = 0x1869;
            return;
        }
        if (pOwner->GetMotionState() == 4)
        {
            *pwResult = 5;
            return;
        }
        BYTE byState = pOwner->m_pLifeState[0x13];
        if (byState)
        {
            *pwResult = (byState == 2) ? 0x18AD : 0x189D;
            return;
        }
        if (GObjPC_IsInFreeBattleTeam(pPC) == 1)
        {
            *pwResult = 0x18C8;
            return;
        }
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        const std::string& strCodeName = pRef->Params[0].Desc;
        if (!strCodeName.size() || !Util_StrCmpNoCase(strCodeName.c_str(), "xxx"))
        {
            *pwResult = 5;
            return;
        }
        const BYTE* pObj =
            GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(), strCodeName);
        if (!pObj)
        {
            *pwResult = 5;
            return;
        }
        if (pOwner->GetMotionState() == 0x11 || pOwner->GetMotionState() == 0xF)
        {
            *pwResult = 5;
            return;
        }
        if (GObjPC_IsCasting(pPC) || GObjPC_GetC0C(pPC))
        {
            *pwResult = 5;
            return;
        }
        WORD wObjTypeID = *(const WORD*)(pObj + 0x80);
        if (TypeID_Is44B4B0(&wObjTypeID) != 1)
            BSAssertFail();
        WORD wResult = GObjPC_CanSummonCOS(pPC, (const RefObjCommon*)pObj);
        *pwResult = wResult;
        if (wResult != 1)
            return;
        wObjTypeID = *(const WORD*)(pObj + 0x80);
        if ((wObjTypeID & 0xF800) != 0x2800)
        {
            BSAssertFail();
            *pwResult = 2;
            return;
        }
        if (GObjChar_HasEntry(pPC, 2, 4) == 1)
        {
            *pwResult = 0x18BF;
            return;
        }
        if (pOwner->m_pRecord->m_pRefObj->Country != pObj[0x88])
        {
            *pwResult = 0x18D2;
            return;
        }
        BYTE byLevel = pOwner->GetLevel();
        const BYTE* pMercenary = (const BYTE*)RefValueListMap_Get(
            strCodeName,
            (RefValueListMap*)((BYTE*)GetSingleton_CGameReferenceData() + 0x8DC), byLevel);
        if (!pMercenary)
        {
            *pwResult = 0x1811;
            LogPrintf(0x2000001, "Trying to summon unknown mernacery codename[%s] level[%d]",
                      strCodeName.c_str(), byLevel);
            return;
        }
        AQ_COSManipulator* pJob = AQ_COSManipulator::Alloc();
        if (!pJob->Init((DWORD_PTR)this, COS_OP_ADD_NEW, pPC, (DWORD_PTR)pMercenary))
        {
            pJob->ReturnToPool();
            *pwResult = 0x1811;
            return;
        }
        *pwResult = GameDBJob_Post(pJob, 1) ? 1 : 0x1811;
        return;
    }
    case 2:
    {
        const RefObjCommonRow* pRefRow = GItemExpendable_Record(this)->m_pRefObj;
        const RefObjItem* pRef = static_cast<const RefObjItem*>(pRefRow);
        int nOp1 = pRef ? pRef->Params[0].Param : 0;
        int nOp2 = pRef ? pRef->Params[1].Param : 0;
        if (!((nOp1 == 1 || nOp1 == 2) && (nOp2 == 1 || nOp2 == 2)))
        {
            *pwResult = 5;
            return;
        }
        WORD wResult = 2;
        BYTE abBlock[0x104];
        if (nOp1 == 1)
        {
            if (nOp2 == 1)
            {
                GuildMsg_ReadStruct323(abBlock, pMsg);
                wResult = GuildManager_Op11(GetSingleton_CGuildManager(), pPC, abBlock);
            }
            else if (nOp2 == 2)
            {
                wResult = GuildManager_Op12(GetSingleton_CGuildManager(), pPC);
            }
        }
        else if (nOp1 == 2)
        {
            if (nOp2 == 1)
            {
                GuildMsg_ReadStruct323(abBlock, pMsg);
                wResult = GuildManager_Op21(GetSingleton_CGuildManager(), pPC, abBlock);
            }
            else if (nOp2 == 2)
            {
                wResult = GuildManager_Op22(GetSingleton_CGuildManager(), pPC);
            }
        }
        GuildManager_SetResult(GetSingleton_CGuildManager(), wResult, pwResult);
        return;
    }
    case 3:
    {
        *pwResult = 2;
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        if (!GObjPC_GetGuild(pPC))
        {
            *pwResult = 0x4C0D;
            return;
        }
        if (!g_pGameWorldMgr)
            BSAssertFail();
        GOBJ_POSITION pos;
        if (!g_pGameWorldMgr->CanReturnTo(pOwner->GetWorldID(&pos)->wGameWorldID))
        {
            *pwResult = 0x18C1;
            return;
        }
        if (!GObjPC_GetGuild(pPC)->IsMemberMaster(GObjPC_GetCharID(pPC)))
        {
            *pwResult = 0x18BC;
            return;
        }
        if (Guild_GetLevel(GObjPC_GetGuild(pPC)) < pRef->Params[2].Param)
        {
            *pwResult = 0x18BC;
            return;
        }
        const BYTE* pRegionData = *(const BYTE* const*)((const BYTE*)pOwner->m_pRegion + 0x10);
        if (pRegionData[2])
        {
            *pwResult = 0x18C2;
            return;
        }
        if (*(const WORD*)pRegionData == 0x60B6)
        {
            *pwResult = 0x18C7;
            return;
        }
        int nValue = pRef->Params[0].Param / 1000;
        if (GObjChar_HasEntry(pPC, 2, 3))
        {
            *pwResult = 0x185B;
            return;
        }
        __int64 nID64 = GetSerial();
        if (GObjPC_RegisterTimedJob(pPC, 2, 3, nValue, pRef->ID, 0, 0, 0, 0, nID64, 0) == 1 &&
            Manager_D6A98C_Sub5B9E00(GetSingleton_CCallUserMgr(), pPC))
        {
            *pwResult = 1;
            GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0x51, 0, 0);
        }
        return;
    }
    }
}

DWORD CGItemExpendable::FindSummonerItem(BYTE bySlot, CGItem** ppItem, WORD* pwResult)
{
    if ((BYTE)(bySlot - 13) > 0x62)
    {
        *pwResult = 3;
        return 0;
    }
    CGItem* pItem = GObjChar_GetEquippedItem((CGObjChar*)OwnerPC(), bySlot);
    *ppItem = pItem;
    if (pItem && pItem->IsContainerSummonerItem())
    {
        DWORD dwValue = *(const DWORD*)((const BYTE*)pItem->GetCharData() + 4);
        if (dwValue)
        {
            *pwResult = 1;
            return dwValue;
        }
    }
    *pwResult = 0x18B8;
    return 0;
}

BOOL CGItemExpendable::CheckSiegeAuthority(BYTE byMode, WORD* pwResult, const RefObjItem* pRef)
{
    CGObjPC* pPC = OwnerPC();
    CGuildCommon* pGuild = GObjPC_GetGuild(pPC);
    if (!pGuild)
    {
        *pwResult = 2;
        return FALSE;
    }
    if (byMode == 1)
    {
        if (!Guild_Sub5C5730(pGuild))
        {
            *pwResult = 0x18E5;
            return FALSE;
        }
    }
    else if (byMode == 2)
    {
        if (Guild_Sub5C5730(pGuild))
        {
            *pwResult = 0x18E3;
            return FALSE;
        }
    }
    CGuildMember* pMember = pGuild->FindMember(GObjPC_GetCharID(pPC));
    if (!pMember)
    {
        *pwResult = 2;
        return FALSE;
    }
    if (!(*(const BYTE*)&pRef->Params[4].Param & GuildMember_GetSiegeAuthority(pMember)))
    {
        *pwResult = 0x18E6;
        return FALSE;
    }
    return TRUE;
}

void CGItemExpendable::UseSummonOrScroll(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    CGObj* pOwner = GObj_Cast(OwnerPC());
    if (pOwner->m_pLifeState[0x11] != 1)
    {
        *pwResult = 0x186B;
        return;
    }
    const RefObjItem* pRef;
    WORD wTypeID;
    switch (*GetTID(&wTypeID) >> 11)
    {
    case 1:
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        *pwResult = GItemExpendable_UseResurrectScroll(OwnerPC(), pRef->Params[0].Param,
                                                       pRef->Params[1].Param,
                                                       &pRef->Params[2].Desc,
                                                       &pRef->Params[3].Desc);
        return;
    case 2:
        break;
    case 3:
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        *pwResult = GItemExpendable_UseReturnScroll(pMsg, OwnerPC(), pRef->Params[0].Param,
                                                    pRef->Params[1].Param);
        return;
    case 4:
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        *pwResult = OwnerPC()->m_StaticAvatar.SetParam(pRef->ID) ? 1 : 2;
        return;
    case 5:
    {
        if (GObjPC_4F0A00(OwnerPC(), 0) == 1)
        {
            *pwResult = 2;
            pMsg->SkipRemaining();
            return;
        }
        std::string strText;
        GObjChar_ReadChatText(pMsg, strText);
        CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
        pOut->SetOpcode(0x7808);
        BYTE byKind = 6;
        WORD wOpcode = 0x7025;
        pOut->WriteBytes(&wOpcode, 2);
        pOut->WriteBytes(&byKind, 1);
        *pOut << GObj_Cast(OwnerPC())->GetCharName();
        *pOut << strText.c_str();
        MainProcess_SendToShardManager(pOut);
        *pwResult = 1;
        return;
    }
    case 6:
    case 7:
        SummonSiegeGuard(pMsg, pwResult, *GetTID(&wTypeID) >> 11);
        return;
    case 8:
        UseFortressStructItem(pMsg, pwResult);
        return;
    case 9:
        SummonSiegeObject(pMsg, pwResult);
        return;
    case 10:
        GItemExpendable_UseTimedJobItem(this, pwResult);
        return;
    case 11:
        SummonSiegeMonster(pwResult);
        return;
    default:
        return;
    }

    // TypeID4 2: the summon scrolls.
    CGObjPC* pPC = OwnerPC();
    if (pOwner->QB_IsBlocked(0x10000))
    {
        *pwResult = 0x185F;
        return;
    }
    if (pOwner->GetTeleportState() == 1)
    {
        *pwResult = 0x1869;
        return;
    }
    if (pOwner->GetMotionState() == 4)
    {
        *pwResult = 5;
        return;
    }
    AJStateChanger* pJob =
        (AJStateChanger*)((CAsyncJobMgr*)((BYTE*)pPC + 0x1D8))->FindJob(AJ_STATE_SLOT343);
    if (pJob && pJob->m_byValue == 4)
    {
        *pwResult = 5;
        return;
    }
    BYTE byState = pOwner->m_pLifeState[0x13];
    if (byState)
    {
        *pwResult = (byState == 2) ? 0x18AD : 0x189D;
        return;
    }
    pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
    std::string strCodeName(pRef->Params[0].Desc);
    if (pRef->m_setSlot.size())
    {
        // The level step of the owner: the largest entry not above the level.
        BYTE byLevel = pOwner->GetLevel();
        std::set<BYTE>::const_iterator it = pRef->m_setSlot.upper_bound(byLevel);
        if (it == pRef->m_setSlot.begin() || it == pRef->m_setSlot.end())
        {
            BSAssertFail();
            *pwResult = 5;
            return;
        }
        --it;
        char szStep[260];
        if (FAILED(StringCchPrintfA(szStep, 0xFF, "_%d", *it)))
        {
            BSAssertFail();
            *pwResult = 5;
            return;
        }
        strCodeName.append(szStep);
    }
    if (!strCodeName.size())
    {
        *pwResult = 5;
        return;
    }
    if (!Util_StrCmpNoCase(strCodeName.c_str(), "xxx"))
    {
        *pwResult = 5;
        return;
    }
    const BYTE* pObj =
        GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(), strCodeName);
    if (!pObj)
    {
        *pwResult = 5;
        return;
    }
    if (pOwner->GetBodyMode() == 7 || pOwner->GetBodyMode() == 6)
    {
        *pwResult = 0x187A;
        return;
    }
    DWORD dwWorldRegion = GItemExpendable_WorldRegion(pOwner);
    WORD wObjTypeID;
    if (GetSingleton_CGameWorldMgr()->Sub5F6C90(dwWorldRegion))
    {
        wObjTypeID = *(const WORD*)(pObj + 0x80);
        if (TypeID_Is1_2_3_2(&wObjTypeID))
        {
            *pwResult = 0x1879;
            return;
        }
        wObjTypeID = *(const WORD*)(pObj + 0x80);
        if (TypeID_Is1_2_3_1(&wObjTypeID))
        {
            *pwResult = 0x1879;
            return;
        }
    }
    if (pOwner->GetJobState() == 2 && pOwner->m_pRegion &&
        !(*(const BYTE* const*)((const BYTE*)pOwner->m_pRegion + 0x10))[2])
    {
        wObjTypeID = *(const WORD*)(pObj + 0x80);
        if (TypeID_Is1_2_3_2(&wObjTypeID))
        {
            *pwResult = 0x1895;
            return;
        }
    }
    WORD wRegionID;
    if (pOwner->m_pRegion && (*pOwner->GetRegionID(&wRegionID) & 0x8000))
    {
        // In a dungeon only the automatic monster scroll.
        if (Util_StrCmpNoCase(GetCodeName(), "ITEM_ETC_AUTOMOB"))
        {
            *pwResult = 0x1879;
            return;
        }
    }
    CGObj* pObj98 = *(CGObj* const*)((const BYTE*)pOwner + 0x98);
    if (pObj98 && !pObj98->IsSkillObject())
    {
        *pwResult = 0x1879;
        return;
    }
    if (pOwner->GetMotionState() == 0x11 || pOwner->GetMotionState() == 0xF)
    {
        *pwResult = 5;
        return;
    }
    if (GObjPC_IsCasting(pPC) || GObjPC_GetC0C(pPC))
    {
        *pwResult = 5;
        return;
    }
    BYTE* pPCBytes = (BYTE*)OwnerPC();
    if (*(void**)(pPCBytes + 0xC20) && GObjPC_Sub49A1B0(pPCBytes + 0xA30) != 4)
    {
        void* pObjC20 = *(void**)((BYTE*)OwnerPC() + 0xC20);
        GObjPC_Sub59F020(pObjC20, (BYTE*)OwnerPC() + 0xA30, pObjC20);
    }
    BYTE* pObjC1C = *(BYTE**)((BYTE*)OwnerPC() + 0xC1C);
    if (pObjC1C)
        *(DWORD*)(pObjC1C + 0x10) = 0;
    wObjTypeID = *(const WORD*)(pObj + 0x80);
    if (TypeID_Is44B4B0(&wObjTypeID) == 1)
    {
        // A COS (horse, pet, ...).
        WORD wResult = GObjPC_CanSummonCOS(OwnerPC(), (const RefObjCommon*)pObj);
        *pwResult = wResult;
        if (wResult != 1)
            return;
        switch (*(const WORD*)(pObj + 0x80) >> 11)
        {
        case 1:
            if (pOwner->m_pLifeState[0xC] == 2)
            {
                *pwResult = 0x1876;
                return;
            }
            // fall through
        case 2:
        {
            if (pOwner->m_pLifeState[0xD])
            {
                *pwResult = 0x1878;
                return;
            }
            AQ_COSManipulator* pCOSJob = AQ_COSManipulator::Alloc();
            if (!pCOSJob->Init(0, COS_OP_ADD_NEW, OwnerPC(), (DWORD_PTR)pObj))
            {
                pCOSJob->ReturnToPool();
                *pwResult = 0x1811;
                return;
            }
            if (GameDBJob_Post(pCOSJob, 1))
                *pwResult = 1;
            else
                *pwResult = 0x1811;
            return;
        }
        case 3:
        case 4:
            BSAssertFail();
            LogPrintf(0x2000001, "Invalid Summon Scroll Item!! RefObjCodeName[%s]",
                      pRef->CodeName128.c_str());
            *pwResult = 0x1811;
            return;
        default:
            return;
        }
    }
    // A monster next to the first target of the owner.
    CGObj* pTarget = GObjChar_GetFirstTarget(OwnerPC());
    if (!pTarget || pTarget == GObj_Cast(OwnerPC()) || !pTarget->IsChar())
    {
        *pwResult = 0x1873;
        return;
    }
    if (!GObjPC_StartSummonDelay(OwnerPC()))
    {
        *pwResult = 0x185B;
        return;
    }
    GOBJ_PLACE place = *GItemExpendable_Place(pTarget);
    dwWorldRegion = GItemExpendable_WorldRegion(GObj_Cast(OwnerPC()));
    GetSingleton_CGameWorldMgr()->SpawnMonster(&place, dwWorldRegion, 0, pObj, 0, 0,
                                               0.0f, 70.0f, 0, 0, 0, 0.0f, 1);
    *pwResult = 1;
}

void CGItemExpendable::SummonSiegeGuard(CMsg* pMsg, WORD* pwResult, int nTID4)
{
    SIEGE_ITEM_TARGET target;
    GItemExpendable_ReadSiegeTarget(pMsg, &target);
    *pwResult = 1;
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
    if (!pRef)
    {
        *pwResult = 2;
        return;
    }
    BYTE byMode;
    if (nTID4 == 6)
    {
        if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
        {
            *pwResult = 0x18E2;
            return;
        }
        byMode = 0;
    }
    else
    {
        if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
        {
            *pwResult = 0x18EE;
            return;
        }
        byMode = 1;
    }
    if (!CheckSiegeAuthority(byMode, pwResult, pRef))
        return;
    CGObj* pOwner = GObj_Cast(OwnerPC());
    if (!GItemExpendable_CheckSiegeTarget(pOwner, target, pRef, pwResult))
        return;
    const BYTE* pObj = GItemExpendable_FindParamObj(pRef, pwResult);
    if (!pObj)
        return;
    if (!GameReferenceData_HasA0CValue(GetSingleton_CGameReferenceData(),
                                       *(const DWORD*)(pObj + 8), target.dwFortressID))
    {
        *pwResult = 0x18E7;
        return;
    }
    BYTE byLevel = pOwner->GetLevel();
    const BYTE* pGuard = (const BYTE*)RefValueListMap_Get(
        pRef->Params[0].Desc,
        (RefValueListMap*)((BYTE*)GetSingleton_CGameReferenceData() + 0x904), byLevel);
    if (!pGuard)
    {
        *pwResult = 0x1811;
        LogPrintf(0x2000001, "Trying to summon unknown SiegeGuarder codename[%s] level[%d]",
                  pRef->Params[0].Desc.c_str(), byLevel);
        return;
    }
    CSiegeFortress* pFortress =
        GetSingleton_CSiegeFortressMgr()->FindFortress(target.dwFortressID);
    if (!pFortress)
    {
        *pwResult = 0x18D7;
        return;
    }
    if (nTID4 == 7 &&
        pFortress->CountGuards() >= pFortress->GetRef()->MaxGuard)
    {
        *pwResult = 0x18EF;
        return;
    }
    CGObjPC* pPC = OwnerPC();
    byLevel = GObj_Cast(pPC)->GetLevel();
    pFortress->SpawnGuard(target.afPos, pPC, GObjPC_GetGuildID(pPC),
                             *(const DWORD*)(pGuard + 8), *(const DWORD*)(pGuard + 0x19C),
                             target.wRegionID, 0.0f, byLevel);
}

void CGItemExpendable::SummonSiegeObject(CMsg* pMsg, WORD* pwResult)
{
    SIEGE_ITEM_TARGET target;
    GItemExpendable_ReadSiegeTarget(pMsg, &target);
    *pwResult = 1;
    if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        *pwResult = 0x18E2;
        return;
    }
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
    if (!pRef)
    {
        *pwResult = 2;
        return;
    }
    if (!CheckSiegeAuthority(0, pwResult, pRef))
        return;
    if (!GItemExpendable_CheckSiegeTarget(GObj_Cast(OwnerPC()), target, pRef, pwResult))
        return;
    const BYTE* pObj = GItemExpendable_FindParamObj(pRef, pwResult);
    if (!pObj)
        return;
    CSiegeFortress* pFortress =
        GetSingleton_CSiegeFortressMgr()->FindFortress(target.dwFortressID);
    if (!pFortress)
    {
        *pwResult = 0x18D7;
        return;
    }
    CGObjPC* pPC = OwnerPC();
    BYTE byLevel = GObj_Cast(pPC)->GetLevel();
    pFortress->SpawnGuard(target.afPos, pPC, GObjPC_GetGuildID(pPC),
                             *(const DWORD*)(pObj + 8), *(const DWORD*)(pObj + 0x19C),
                             target.wRegionID, 0.0f, byLevel);
}

void CGItemExpendable::UseFortressStructItem(CMsg* pMsg, WORD* pwResult)
{
    DWORD dwFortressID = 0;
    DWORD dwSpotID = 0;
    pMsg->Read(dwFortressID);
    pMsg->Read(dwSpotID);
    *pwResult = 1;
    if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        *pwResult = 0x18E2;
        return;
    }
    const BYTE* pSpot = GameReferenceData_Find0D0(GetSingleton_CGameReferenceData(), dwSpotID);
    const RefObjItem* pRef =
        pSpot ? static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj) : NULL;
    if (!pRef)
    {
        *pwResult = 2;
        return;
    }
    // The position of the spot: +0xDC, its region +0xC and position +0x10.
    const BYTE* pSpotPos = *(const BYTE* const*)(pSpot + 0xDC);
    if (!GItemExpendable_IsInRange(GObj_Cast(OwnerPC()), (const float*)(pSpotPos + 0x10),
                                   (const WORD*)(pSpotPos + 0xC), pRef->Range))
    {
        *pwResult = 0x18D8;
        return;
    }
    const BYTE* pObj = GameReferenceData_FindObjByCodeName(
        GetSingleton_CGameReferenceData(), *(const std::string*)(pSpot + 0x50));
    if (!pObj)
    {
        *pwResult = 2;
        return;
    }
    WORD wObjTypeID = *(const WORD*)(pObj + 0x80);
    if (TypeID_Is1_2_5_6(&wObjTypeID))
    {
        if (CheckSiegeAuthority(1, pwResult, pRef))
            BuildFortressStruct(dwFortressID, pSpot, pObj, pwResult);
        return;
    }
    wObjTypeID = *(const WORD*)(pObj + 0x80);
    if (TypeID_Is1_2_5_5(&wObjTypeID))
    {
        if (CheckSiegeAuthority(2, pwResult, pRef))
            UpgradeFortressStruct(dwFortressID, pSpot, pObj, pwResult);
        return;
    }
    *pwResult = 0x18D6;
}

void CGItemExpendable::BuildFortressStruct(DWORD dwFortressID, const BYTE* pSpot,
                                           const BYTE* pObj, WORD* pwResult)
{
    if (GameReferenceData_FindFortressIDOfWorld(GetSingleton_CGameReferenceData(),
                                                *(const std::string*)(pSpot + 0x6C)) !=
        dwFortressID)
    {
        *pwResult = 0x18D7;
        return;
    }
    CSiegeFortress* pFortress =
        GetSingleton_CSiegeFortressMgr()->FindFortress(dwFortressID);
    if (!pFortress)
    {
        *pwResult = 0x18D7;
        return;
    }
    if (pFortress->CountBarricades() >= pFortress->GetRef()->MaxBarricade)
    {
        *pwResult = 0x18EF;
        return;
    }
    DWORD dwSpotID = *(const DWORD*)pSpot;
    CGObj* pStruct = pFortress->FindStruct(dwSpotID);
    if (pStruct && pStruct->IsSiegeStructType6())
    {
        *pwResult = 0x18F4;
        return;
    }
    CGObjPC* pPC = OwnerPC();
    pFortress->BuildStruct(pPC, GObjPC_GetGuildID(pPC), dwSpotID,
                              *(const DWORD*)(pObj + 8), *(const DWORD*)(pObj + 0x19C));
}

void CGItemExpendable::UpgradeFortressStruct(DWORD dwFortressID, const BYTE* pSpot,
                                             const BYTE* pObj, WORD* pwResult)
{
    if (dwFortressID != GameReferenceData_FindFortressIDOfWorld(
                            GetSingleton_CGameReferenceData(), *(const std::string*)(pSpot + 0x6C)))
    {
        *pwResult = 0x18D7;
        return;
    }
    CSiegeFortress* pFortress =
        GetSingleton_CSiegeFortressMgr()->FindFortress(dwFortressID);
    if (!pFortress)
    {
        *pwResult = 0x18D7;
        return;
    }
    if (pFortress->Sub620270(GObjPC_GetGuildID(OwnerPC())))
    {
        *pwResult = 0x18E8;
        return;
    }
    DWORD dwSpotID = *(const DWORD*)pSpot;
    CGObj* pStruct = pFortress->FindStruct(dwSpotID);
    if (!pStruct || ((CGObjSiegeStruct*)pStruct)->GetRefEventStructID() != dwSpotID)
    {
        *pwResult = 2;
        return;
    }
    if (pStruct->GetLevel())
    {
        *pwResult = 0x18F1;
        return;
    }
    const BYTE* pEntry = GameReferenceData_FindA34ByName(GetSingleton_CGameReferenceData(),
                                                         std::string(pStruct->GetCodeName()));
    if (!pEntry)
    {
        *pwResult = 2;
        return;
    }
    const BYTE* pNext = GameReferenceData_FindObjByCodeName(
        GetSingleton_CGameReferenceData(), *(const std::string*)(pEntry + 0x3C));
    if (!pObj)
    {
        *pwResult = 2;
        return;
    }
    if (pFortress->IsAllianceGuild(GObjPC_GetGuildID(OwnerPC())))
    {
        *pwResult = 0x18E3;
        return;
    }
    BYTE* pRequest = (BYTE*)SiegeFortressStruct_Alloc();
    *(DWORD*)(pRequest + 0x08) = dwFortressID;
    *(DWORD*)(pRequest + 0x0C) = GObjPC_GetGuildID(OwnerPC());
    *(DWORD*)(pRequest + 0x10) = *(const DWORD*)pSpot;
    // BUG(GS-451): pNext is not checked (pObj is): an entry without a known next object crashes.
    *(DWORD*)(pRequest + 0x14) = *(const DWORD*)(pNext + 8);
    *(DWORD*)(pRequest + 0x18) = *(const DWORD*)(pNext + 0x19C);
    *(WORD*)(pRequest + 0x2C) = 0;
    GM_GetLocalTimestamp((TIMESTAMP_STRUCT*)(pRequest + 0x1C));
    pFortress->AddRequest(OwnerPC(), pRequest, 0);
}

void CGItemExpendable::SummonSiegeMonster(WORD* pwResult)
{
    if (!OwnerPC())
    {
        BSAssertFail();
        LogPrintf(0x2000001, "SiegeSummonMonster Scroll Owner is NULL!!. ");
        *pwResult = 5;
        return;
    }
    if (!GObj_Cast(OwnerPC())->IsPC())
    {
        BSAssertFail();
        LogPrintf(0x2000001, "SiegeSummonMonster Scroll Owner is not PC. ");
        *pwResult = 5;
        return;
    }
    *pwResult = 1;
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
    if (!pRef)
    {
        BSAssertFail();
        *pwResult = 2;
        return;
    }
    if (!CheckSiegeAuthority(1, pwResult, pRef))
        return;
    const std::string& strCodeName = pRef->Params[0].Desc;
    if (!strCodeName.size())
    {
        BSAssertFail();
        LogPrintf(0x2000001, "SiegeSummonMonster is NULL");
        *pwResult = 5;
        return;
    }
    if (!Util_StrCmpNoCase(strCodeName.c_str(), "xxx"))
    {
        BSAssertFail();
        LogPrintf(0x2000001, "Abnormal siege summon monster Original code name : xxx");
        *pwResult = 5;
        return;
    }
    const BYTE* pSummon = (const BYTE*)GameReferenceData_GetObjListValue(
        strCodeName, GetSingleton_CGameReferenceData(), GObj_Cast(OwnerPC())->GetLevel());
    if (!pSummon)
    {
        BSAssertFail();
        LogPrintf(0x2000001,
                  "Not found RefsummonMonster. Item Owner Level : %d, SiegeSummonMonster Org "
                  "CodeName : %s",
                  GObj_Cast(OwnerPC())->GetLevel(), strCodeName.c_str());
        *pwResult = 5;
        return;
    }
    const BYTE* pMonster =
        GameReferenceData_FindObj(GetSingleton_CGameReferenceData(), *(const DWORD*)(pSummon + 4));
    if (!pMonster)
    {
        BSAssertFail();
        LogPrintf(0x2000001,
                  "Not found pRefSiegeSummonMonster. ObjID : %d, SiegeSummonMonster Org "
                  "CodeName : %s",
                  *(const DWORD*)(pSummon + 4), strCodeName.c_str());
        *pwResult = 5;
        return;
    }
    switch (pRef->Params[2].Param)                                  // e_SISFPI_Time
    {
    case 0:
        break;
    case 1:
        if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
        {
            *pwResult = 0x18E2;
            return;
        }
        break;
    case 2:
        if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning() == 1)
        {
            *pwResult = 0x18EE;
            return;
        }
        break;
    default:
        BSAssertFail();
        LogPrintf(0x2000001, "Check FreeParam[ (%d)e_SISFPI_Time ] of RefItem", 2);
        *pwResult = 5;
        return;
    }
    GOBJ_POSITION pos;
    switch (pRef->Params[1].Param)                                  // e_SISFPI_Place
    {
    case 0:
        break;
    case 1:
        if (!GetSingleton_CGameWorldMgr()->IsSiegeWorld(
                GObj_Cast(OwnerPC())->GetWorldID(&pos)->wGameWorldID))
        {
            *pwResult = 0x18E1;
            return;
        }
        break;
    case 2:
        if (GetSingleton_CGameWorldMgr()->IsSiegeWorld(
                GObj_Cast(OwnerPC())->GetWorldID(&pos)->wGameWorldID) == 1)
        {
            *pwResult = 0x18F3;
            return;
        }
        break;
    default:
        BSAssertFail();
        LogPrintf(0x2000001, "Check FreeParam[ (%d)e_SISFPI_Place ] of RefItem", 1);
        *pwResult = 5;
        return;
    }
    BYTE byRarity = (BYTE)(pMonster[0x89] & 0xF);
    CGObj* pOwner = GObj_Cast(OwnerPC());
    DWORD dwWorldRegion = GItemExpendable_WorldRegion(pOwner);
    if (!GetSingleton_CGameWorldMgr()->SpawnMonster((GOBJ_PLACE*)GItemExpendable_Place(pOwner),
                                                    dwWorldRegion, 0, pMonster, 0, 0, 0.0f, 0.0f,
                                                    byRarity, 0, 0, 0.0f, 1))
    {
        BSAssertFail();
        // BUG(GS-452): the code name goes to "%s" as the std::string object itself (0x1C
        // bytes by value): the format reads its first DWORD, not the text.
        struct STRING_COPY
        {
            DWORD adw[7];
        } codeName;
        memcpy(&codeName, pMonster + 0x10, sizeof(codeName));
        LogPrintf(0x2000001,
                  "Failed to SpawnNPC. It's Siege Summon Monster. RefObjID : %d, CodeName : %s",
                  *(const DWORD*)(pMonster + 8), codeName);
        *pwResult = 5;
        return;
    }
    GetSingleton_CLogBuilder()->LogChar(pRef->ObjName128.c_str(), OwnerPC(), 0xED, 0, 0);
}

// ---------------------------------------------------------------------------------------------
// The items of slot 309 (TypeID3 13)

void CGItemExpendable::UseMiscItem(CMsg* pMsg, WORD* pwResult, int* pnUsed, DWORD dwArg4)
{
    *pwResult = 2;
    *pnUsed = 1;
    CGObjPC* pPC = OwnerPC();
    CGObj* pOwner = GObj_Cast(pPC);
    if (pOwner->m_pLifeState[0x11] != 1)
    {
        *pwResult = 0x186B;
        return;
    }
    const RefObjItem* pRef;
    WORD wTypeID;
    switch (*GetTID(&wTypeID) >> 11)
    {
    case 1:
    case 2:
    case 3:
    {
        // A skill (buff) of the item: Params[0] is the skill ID.
        *pwResult = 2;
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        if (!pRef || !pRef->Params[0].Param)
            break;
        int nSkillID = pRef->Params[0].Param;
        const CReferenceData::RefSkillMap& skills =
            reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
        CReferenceData::RefSkillMap::const_iterator it = skills.find(nSkillID);
        const RefSkill* pSkill = it == skills.end() ? NULL : it->second;
        if (!pSkill)
            break;
        __int64 nID64 = GetSerial();
        if (!pPC->m_SkillBlock.UseSkill(reinterpret_cast<const CSkillData*>(pSkill), nID64, 0))
            return;
        *pwResult = 1;
        CLogBuilder* pLog = GetSingleton_CLogBuilder();
        DWORD dwRefObjID = GetRefObjID();
        BYTE bySlot = GStorage_FindItemSlotFrom((CGStorage*)((BYTE*)pPC + 0x1C10), this, 13);
        // The skill ID goes in the item argument of the log.
        pLog->LogItem((CGObjChar*)pPC, NULL, 0x6E, bySlot, 0, dwRefObjID, 0,
                      (CGItem*)(DWORD_PTR)nSkillID, NULL, 0);
        return;
    }
    case 4:
    {
        *pwResult = 2;
        if (GObjPC_HasServiceOfKind(pPC, 3))
        {
            *pwResult = 0x1894;
            return;
        }
        if (1.0f != pPC->m_fDropRate)
        {
            *pwResult = 0x1894;
            return;
        }
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        int nParam0 = pRef->Params[0].Param;
        __int64 nID64 = GetSerial();
        if (GObjPC_RegisterTimedJob(pPC, 3, pRef->ID, nParam0, 0, 0, 0, 0, 0, nID64, 0) == 1)
            *pwResult = 1;
        return;
    }
    case 5:
    {
        *pwResult = 2;
        if (GObjPC_HasServiceOfKind(pPC, 9))
        {
            *pwResult = 0x1894;
            return;
        }
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        int nParam0 = pRef->Params[0].Param;
        __int64 nID64 = GetSerial();
        if (GObjPC_RegisterTimedJob(pPC, 9, pRef->ID, nParam0, 0, 0, 0, 0, 0, nID64, 0) == 1)
            *pwResult = 1;
        return;
    }
    case 6:
    {
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        DWORD dwRecoverRate = pRef ? pRef->Params[1].Param : 0;
        DWORD dwAmount = pRef ? pRef->Params[0].Param : 0;
        DWORD dwExpRate = pRef ? pRef->Params[2].Param : 0;
        *pwResult = GItemExpendable_UseResurrection(dwAmount, (CGObjChar*)pPC, dwExpRate,
                                                    dwRecoverRate);
        return;
    }
    case 7:
    {
        // The repair of every equipped item of the inventory.
        int nRepaired = 0;
        int nSlots = *(const int*)((const BYTE*)pPC + 0x1C2C);
        for (int i = 0; i < nSlots; ++i)
        {
            CGItem* pItem = GObjChar_GetEquippedItem((CGObjChar*)pPC, i);
            if (!pItem || !pItem->IsEquip() || !pItem->CanRepair())
                continue;
            int nDur = *(const int*)((const BYTE*)pItem + 0x194);
            int nData = static_cast<CInstanceItem*>(pItem->m_pRecord)->Data;
            if (nDur == nData)
                continue;
            if (GObjPC_OffsetItemDurability(pPC, i, nDur - nData) == 1)
            {
                nRepaired += 1;
                GItem_UseRepairCount(pItem);
            }
        }
        *pwResult = nRepaired ? 1 : 0x1888;
        return;
    }
    case 8:
    {
        BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
        if ((BYTE)(bySlot - 13) > 0x62)
        {
            *pwResult = 0x1882;
            return;
        }
        CGItem* pItem = GObjChar_GetEquippedItem((CGObjChar*)pPC, bySlot);
        if (!pItem || !pItem->IsEquip() || !pItem->IsArmor())
        {
            *pwResult = 0x1884;
            return;
        }
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        int nMaxDegree = pRef ? pRef->Params[0].Param : 0;
        if (GItem_GetDegree(pItem) > nMaxDegree)
        {
            *pwResult = 0x1883;
            return;
        }
        std::string strCodeName(pItem->m_pRecord->m_pRefObj->OrgObjCodeName128);
        if (!strCodeName.size())
        {
            *pwResult = 2;
            return;
        }
        if (pOwner->MutateItemAt(bySlot, (DWORD)(DWORD_PTR)strCodeName.c_str()) == 1)
            *pwResult = 1;
        return;
    }
    case 9:
    {
        DWORD dwRefObjID = pMsg->ReadForwardOnly<DWORD>();
        BYTE byScale = pMsg->ReadForwardOnly<BYTE>();
        *pwResult = DB_Update_CHAR(dwRefObjID, pPC, byScale);
        return;
    }
    case 10:
    case 11:
        *pwResult = 2;
        return;
    case 13:
        *pwResult = 2;
        BSAssertFail();
        return;
    case 14:
        *pwResult = GItemExpendable_UseDataStreams(NULL, this, pnUsed);
        return;
    case 15:
    {
        // The data stream item used on the summoned COS of a summoner item.
        BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
        CGItem* pSummoner = NULL;
        DWORD dwData = FindSummonerItem(bySlot, &pSummoner, pwResult);
        if (*pwResult != 1)
            return;
        CGObj* pCOS = GObj_Cast(GObjPC_FindCOS(pPC, *(const DWORD*)(dwData + 0x20)));
        if (!pCOS)
        {
            *pwResult = 0x18B8;
            return;
        }
        *pwResult = GItemExpendable_UseDataStreams((CGObjPC*)pCOS, this, pnUsed);
        return;
    }
    case 16:
    {
        // The extension of the period of a 3-1-14 item.
        BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
        if ((BYTE)(bySlot - 13) > 0x62)
        {
            *pwResult = 0x1882;
            return;
        }
        CGItem* pItem = GObjChar_GetEquippedItem((CGObjChar*)pPC, bySlot);
        WORD wItemTypeID;
        if (!pItem || !InstanceItem_IsTypeID(*pItem->GetTID(&wItemTypeID), 1, 14))
        {
            *pwResult = 3;
            return;
        }
        CInstanceItem* pRecord = static_cast<CInstanceItem*>(pItem->m_pRecord);
        if (!pRecord->Data)
        {
            *pwResult = 0x18F8;
            return;
        }
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        CTimeSpan span(0, 0, 0, pRef->Params[0].Param);
        CDateTime dtFrom;
        if (GItem_IsAvatarPeriodValid(pItem) == 1)
            dtFrom = (__time32_t)pRecord->Data;
        else
            dtFrom = CDateTime(CDateTime::GetCurrent());
        __time32_t tEnd = (dtFrom + span).GetTime();
        pRecord->SetColumn(&InstanceItemData::Data, (int)tEnd);
        int nRemain = (int)(tEnd - CDateTime::GetCurrent().GetTime());
        AQ_AvatarSpecial* pJob = AQ_AvatarSpecial::Alloc();
        if (!pJob->Init(pOwner->GetJID(), pRecord, 1, pItem))
        {
            pJob->ReturnToPool();
            *pwResult = 0x1811;
            return;
        }
        GetSingleton_CLogBuilder()->LogItem((CGObjChar*)pPC, NULL, 0x99, 0xFF, bySlot, 0, 0,
                                            this, NULL, 0);
        if (!GameDBJob_Post(pJob, 1))
        {
            *pwResult = 0x1811;
            return;
        }
        CMsg* pOut = GObj_Cast(OwnerPC())->AllocMsgForPeer(0x3078);
        BYTE byKind = 2;
        pOut->WriteBytes(&byKind, 1);
        pOut->WriteBytes(&bySlot, 1);
        pOut->WriteBytes(&nRemain, 4);
        GObj_Cast(OwnerPC())->SendMsgToPeer(pOut);
        *pwResult = 1;
        return;
    }
    case 17:
    {
        // The expansion of the inventory (Params[0] slots; Params[1] 0 or 1).
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        if (!pRef)
            BSAssertFail();
        BYTE byCount = (BYTE)pRef->Params[0].Param;
        int nKind;
        if (!pRef->Params[1].Param)
            nKind = 0;
        else if (pRef->Params[1].Param == 1)
            nKind = 3;
        else
        {
            *pwResult = 3;
            return;
        }
        *pwResult = GObj_Cast(OwnerPC())->ExpandInventory(byCount, nKind);
        return;
    }
    case 19:
    {
        // A service of kind 11 (Params[0] seconds, Params[1] .. [3]): extended or registered.
        pRef = static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        if (!pRef)
        {
            *pwResult = 2;
            return;
        }
        int nID = pRef->ID;
        if (GObjPC_GetServiceSet(pPC) &&
            GObjServiceSet_HasOtherKind11(GObjPC_GetServiceSet(pPC), nID) == 1)
        {
            *pwResult = 0x1894;
            return;
        }
        int nSeconds = pRef->Params[0].Param;
        int nParam2 = pRef->Params[2].Param;
        int nParam3 = pRef->Params[3].Param;
        int nParam1 = pRef->Params[1].Param;
        GOBJ_SERVICE_ENTRY* pEntry = GObjServiceSet_FindByKind(GObjPC_GetServiceSet(pPC), 11);
        if (pEntry)
        {
            CGServiceItem* pService = pEntry->pItem;
            if (!pService)
            {
                *pwResult = 2;
                return;
            }
            GServiceItem_Slot13(pService, GServiceItem_Slot28(pService) + nSeconds);
            CMsg* pOut = pOwner->AllocMsgForPeer(0x3531);
            __time32_t tNow = (__time32_t)time(NULL);
            DWORD dwLeft = GServiceItem_GetRemain(GServiceItem_Slot28(pService), (int)tNow);
            DWORD dwValue = (DWORD)GServiceItem_Slot27(pService);
            pOut->WriteBytes(&dwValue, 4);
            pOut->WriteBytes(&dwLeft, 4);
            pOwner->SendMsgToPeer(pOut);
            *pwResult = 1;
        }
        else
        {
            CTimeSpan span(0, 0, 0, nSeconds);
            CDateTime dtNow((__time32_t)time(NULL));
            CDateTime dtEnd = dtNow + span;
            DWORD dwJID = pOwner->GetJID();
            __int64 nID64 = GetSerial();
            if (GObjPC_RegisterTimedJob(pPC, 11, pRef->ID, (int)dtEnd.GetTime(), nParam1,
                                            nParam2, nParam3, 0, 0, nID64, (int)dwJID) != 1)
            {
                return;
            }
            *pwResult = 1;
            pEntry = GObjServiceSet_FindByKind(GObjPC_GetServiceSet(pPC), 11);
        }
        CGServiceItem* pService = pEntry->pItem;
        GetSingleton_CLogBuilder()->LogItem((CGObjChar*)pPC, NULL, 0xAA, 0xFF, 0xFF, 0, 0, this,
                                            pService, 0);
        return;
    }
    default:
        BSAssertFail();
        return;
    }
    // TypeID4 1 .. 3 without the reference, Params[0] or the skill.
    BSAssertFail();
}

// ---------------------------------------------------------------------------------------------
// The COS items (slots 327 and 328)

void CGItemExpendable::UsePetItem(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    // The third argument of slot 306 is the out pointer of the target ID here.
    DWORD* pdwTarget = (DWORD*)(DWORD_PTR)dwArg3;
    WORD wTypeID;
    BYTE byTID3 = (BYTE)((*GetTID(&wTypeID) >> 7) & 0xF);
    BYTE byTID4 = (BYTE)((*GetTID(&wTypeID) >> 11) & 0x1F);
    if (byTID3 == 2)
    {
        if (byTID4 != 7)
        {
            BSAssertFail();
            return;
        }
        // The status potion of a pet of the owner.
        DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
        CGObj* pTarget = GObj_Cast(Game_FindObjectByID(dwTargetID));
        if (!pTarget || !pTarget->IsCOS() || GObjChar_IsSilkPet((CGObjChar*)pTarget) == 1 ||
            pTarget->IsMercenary() == 1 ||
            *(CGObjPC* const*)((const BYTE*)pTarget + 0x1CD8) != OwnerPC())
        {
            *pwResult = 3;
            return;
        }
        int anParams[6] = { 0, 0, 0, 0, 0, 0 };
        GetParams6(anParams);
        GItemExpendable_StatusMgr(pTarget)->CureStatus((const DWORD*)anParams, NULL, NULL, NULL);
        *pdwTarget = dwTargetID;
        *pwResult = 1;
        return;
    }
    if (byTID3 != 1)
    {
        BSAssertFail();
        return;
    }
    switch (byTID4)
    {
    case 4:
    case 5:
    case 7:
    {
        // The HP / MP potion of a pet of the owner (the game ID in the packet).
        int nCoolID = 0;
        if (!GObjPC_CheckItemCooldown(OwnerPC(), &nCoolID, this))
        {
            *pwResult = 0x185B;
            return;
        }
        int nHP = 0;
        int nMP = 0;
        BOOL bOverTime;
        GetPotionAmounts(&nHP, &bOverTime, &nMP);
        if (nHP <= 0 && nMP <= 0)
        {
            *pwResult = 2;
            return;
        }
        if ((WORD)(pMsg->m_wWritePos - pMsg->m_wReadPos) < 4)
        {
            *pwResult = 0x1811;
            return;
        }
        DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
        CGObj* pTarget = GObj_Cast(Game_FindObjectByID(dwTargetID));
        if (!pTarget || *(CGObjPC* const*)((const BYTE*)pTarget + 0x1CD8) != OwnerPC())
        {
            *pwResult = 0x1871;
            return;
        }
        if (pTarget->IsMercenary() == 1)
        {
            *pwResult = 3;
            return;
        }
        if (GObjChar_IsSilkPet((CGObjChar*)pTarget) == 1)
        {
            *pwResult = 3;
            return;
        }
        if (((const BYTE*)pTarget)[0xD34] & 0x20)
        {
            // In this state the HP potion takes HP; the MP comes back at once.
            pTarget->ConsumeHpMp(nHP, 0, 0x20);
            GObjChar_Recover((CGObjChar*)pTarget, 0, nMP, 0x20);
        }
        else
        {
            GObjChar_Recover((CGObjChar*)pTarget, nHP, nMP, 0x20);
        }
        GObjPC_StartItemCooldown(OwnerPC(), nCoolID, 1.1f);
        *pdwTarget = pTarget->m_dwGameID;
        *pwResult = 1;
        return;
    }
    case 6:
    {
        // The revival of the dead pet of a summoner item in the inventory.
        if (GObj_Cast(OwnerPC())->IsPC() != 1)
            BSAssertFail();
        BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
        CGStorage* pStorage = (CGStorage*)((BYTE*)OwnerPC() + 0x1C10);
        if (!pStorage)
            BSAssertFail();
        if (bySlot == 0xFF || bySlot > *(const int*)((const BYTE*)pStorage + 0x1C))
        {
            BSAssertFail();
            *pwResult = 0x1806;
            return;
        }
        CGItem* pItem = GStorage_GetItem(pStorage, bySlot);
        if (!pItem || !pItem->IsContainerSummonerItem())
        {
            *pwResult = 3;
            return;
        }
        BYTE* pData = (BYTE*)pItem->GetCharData();
        if (!pData)
        {
            *pwResult = 3;
            return;
        }
        CInstanceCOS* pCOS = *(CInstanceCOS**)(pData + 4);
        if (!pCOS || (pCOS->State & 1))
        {
            *pwResult = 3;
            return;
        }
        const RefObjChar* pRefChar = static_cast<const RefObjChar*>(pCOS->m_pRefObj);
        pCOS->SetColumn(&InstanceCOSData::State, (BYTE)(pCOS->State ^ 1));
        pCOS->SetColumn(&InstanceCOSData::HP, pRefChar->MaxHP);
        pCOS->SetColumn(&InstanceCOSData::MP, pRefChar->MaxMP);
        float fHGP = (float)((int)((WORD)pCOS->HGP * 100) / 10000.0);
        if (fHGP < 30.0)
            pCOS->SetColumn(&InstanceCOSData::HGP, (short)3000);
        std::string strName(pCOS->GetName());
        AQ_COSManipulator* pJob = AQ_COSManipulator::Alloc();
        if (!pJob->Init((DWORD_PTR)pCOS, COS_OP_UPDATE, OwnerPC(), (DWORD_PTR)pItem))
        {
            pJob->ReturnToPool();
            *pwResult = 0x1811;
            return;
        }
        if (!GameDBJob_Post(pJob, 1))
        {
            *pwResult = 0x1811;
            return;
        }
        GetSingleton_CLogBuilder()->LogChar(strName.c_str(), OwnerPC(), 0xD9, 0, 0);
        *pwResult = 1;
        return;
    }
    case 9:
    {
        // The HGP of a summoned pet: Params[0] percent more, up to 100 (10000).
        DWORD dwCOSID = pMsg->ReadForwardOnly<DWORD>();
        if (GObj_Cast(OwnerPC())->IsPC() != 1)
            BSAssertFail();
        CGObj* pCOSObj = GObj_Cast(GObjPC_FindPetByID((BYTE*)&OwnerPC()->m_COSManager, dwCOSID));
        if (!pCOSObj || !GObjChar_Slot270(pCOSObj))
        {
            *pwResult = 3;
            return;
        }
        CInstanceCOS* pCOS = static_cast<CInstanceCOS*>(pCOSObj->m_pRecord);
        float fHGP = (float)((int)((WORD)pCOS->HGP * 100) / 10000.0);
        if (!(fHGP < 99.0f))
        {
            *pwResult = 0x18B3;
            return;
        }
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        int nAdd = pRef->Params[0].Param * 10000 / 100;
        if (nAdd < 1 || nAdd >= 10000)
            BSAssertFail();
        DWORD dwOldHGP = (WORD)pCOS->HGP;
        DWORD dwHGP = dwOldHGP + nAdd;
        if (dwHGP < 1)
            dwHGP = 1;
        else if (dwHGP >= 10000)
            dwHGP = 10000;
        pCOS->SetColumn(&InstanceCOSData::HGP, (short)dwHGP);
        // The subject of the job is the old HGP value (the record is not passed).
        AQ_COSManipulator* pJob = AQ_COSManipulator::Alloc();
        if (!pJob->Init(dwOldHGP, COS_OP_UPDATE_HGP, OwnerPC(), (DWORD_PTR)pCOSObj))
        {
            pJob->ReturnToPool();
            *pwResult = 0x1811;
            return;
        }
        if (!GameDBJob_Post(pJob, 1))
        {
            *pwResult = 0x1811;
            return;
        }
        *pdwTarget = dwCOSID;
        *pwResult = 1;
        return;
    }
    default:
        BSAssertFail();
        return;
    }
}

void CGItemExpendable::ExtendPetRentTime(CMsg* pMsg, WORD* pwResult, int* pnUsed, DWORD dwArg4)
{
    WORD wTypeID;
    if (((*GetTID(&wTypeID) >> 11) & 0x1F) != 12)
    {
        BSAssertFail();
        return;
    }
    // The rent time of the pet of a summoner item: Params[0] minutes more.
    BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
    CGItem* pSummoner = NULL;
    CInstanceCOS* pCOS = (CInstanceCOS*)(DWORD_PTR)FindSummonerItem(bySlot, &pSummoner, pwResult);
    if (*pwResult != 1)
        return;
    const RefObjCommonRow* pRefCOS = pCOS->m_pRefObj;
    if (!pRefCOS)
        BSAssertFail();
    WORD wCOSTypeID = pRefCOS->TypeID;
    if (!RefTypeID_Is(wCOSTypeID, 1, 1, 2, 3, 4))
    {
        *pwResult = 0x18B8;
        return;
    }
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
    TIMESTAMP_STRUCT ts = pCOS->RentEndTime;
    CDateTime dtNow = CDateTime::GetCurrent();
    CDateTime dtEnd(ts.year, ts.month, ts.day, ts.hour, ts.minute, ts.second);
    if ((dtEnd - dtNow).GetTotalSeconds() <= 0)
        dtEnd = CDateTime(dtNow);
    CDateTime dtNew = dtEnd + CTimeSpan(0, 0, pRef->Params[0].Param, 0);
    ts.year = (SQLSMALLINT)dtNew.GetYear();
    ts.month = (SQLUSMALLINT)dtNew.GetMonth();
    ts.day = (SQLUSMALLINT)dtNew.GetDay();
    ts.hour = (SQLUSMALLINT)dtNew.GetHour();
    ts.minute = (SQLUSMALLINT)dtNew.GetMinute();
    ts.second = (SQLUSMALLINT)dtNew.GetSecond();
    pCOS->SetColumn(&InstanceCOSData::RentEndTime, ts);
    if (!(pCOS->State & 1))
        pCOS->SetColumn(&InstanceCOSData::State, (BYTE)(pCOS->State | 1));
    AQ_COSManipulator* pJob = AQ_COSManipulator::Alloc();
    if (!pJob->Init(*(const DWORD*)((const BYTE*)pSummoner + 8), COS_OP_UPDATE_RENTTIME,
                    OwnerPC(), (DWORD_PTR)pCOS))
    {
        pJob->ReturnToPool();
        *pwResult = 2;
        return;
    }
    if (!GameDBJob_Post(pJob, 1))
    {
        *pwResult = 2;
        return;
    }
    std::string strName("!!Nonamed!!");
    if (pCOS->GetName() && lstrlenA(pCOS->GetName()) > 0)
        strName.assign(pCOS->GetName());
    char szDesc[0x400];
    StringCchPrintfA(szDesc, 0x400, " TargetCOS ID[%d] Name[%s]", pCOS->ID, strName.c_str());
    std::string strLog;
    GM_FormatTimestamp(&strLog, &ts);
    strLog.append(szDesc);
    GetSingleton_CLogBuilder()->LogChar(strLog.c_str(), OwnerPC(), 0xDB, 0, 0);
    *pwResult = 1;
}

// ---------------------------------------------------------------------------------------------
// The siege skill items (slots 329 and 330)

void CGItemExpendable::UseSiegeSkillOnEnemy(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    // A skill (Params[0]) on an enemy of the siege (game ID DWORD).
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    if (GObj_Cast(OwnerPC())->IsPC() != 1)
        BSAssertFail();
    if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        *pwResult = 0x18E2;
        return;
    }
    CGObj* pTarget = GObj_Cast(Game_FindObjectByID(dwTargetID));
    if (!pTarget)
    {
        *pwResult = 3;
        return;
    }
    if (pTarget->IsSiegeObjectType2() || pTarget->IsSiegeStruct() || pTarget->IsNPCNPC())
    {
        *pwResult = 0x18ED;
        return;
    }
    if (!g_pRegionManager->CanSee((GOBJ_PLACE*)GItemExpendable_Place(GObj_Cast(OwnerPC())),
                                  (GOBJ_PLACE*)GItemExpendable_Place(pTarget), 0))
    {
        *pwResult = 0x18ED;
        return;
    }
    if (GObjPC_IsRiding(OwnerPC()) == 1)
    {
        *pwResult = 0x183E;
        return;
    }
    CGObjPC* pPC = OwnerPC();
    if (pTarget->IsPC())
    {
        // No skill on the own guild or alliance.
        if (GObjPC_GetGuildID(pPC) &&
            GObjPC_GetGuildID((CGObjPC*)pTarget) == GObjPC_GetGuildID(pPC))
        {
            *pwResult = 0x18EC;
            return;
        }
        if (GObjPC_GetAllianceID(pPC) &&
            GObjPC_GetAllianceID(pPC) == GObjPC_GetAllianceID((CGObjPC*)pTarget))
        {
            *pwResult = 0x18EC;
            return;
        }
    }
    else if (pTarget->IsCOS())
    {
        // The guild or alliance of the pet's owner.
        CGObjPC* pCOSOwner = *(CGObjPC* const*)((const BYTE*)pTarget + 0x1CD8);
        if (GObjPC_GetGuildID(pPC) && GObjPC_GetGuildID(pCOSOwner) == GObjPC_GetGuildID(pPC))
        {
            *pwResult = 0x18EC;
            return;
        }
        if (GObjPC_GetAllianceID(pPC) &&
            GObjPC_GetAllianceID(pCOSOwner) == GObjPC_GetAllianceID(pPC))
        {
            *pwResult = 0x18EC;
            return;
        }
    }
    else if (pTarget->IsSiegeObject())
    {
        // A siege object: the guild of slot 402.
        CGuild* pGuild = GetSingleton_CGuildManager()->FindGuild(
            ((CGObjSiegeObject*)pTarget)->GetOwnerGuildID());
        if (pGuild)
        {
            if (((CGObjSiegeObject*)pTarget)->GetOwnerGuildID() == GObjPC_GetGuildID(pPC))
            {
                *pwResult = 0x18EC;
                return;
            }
            if (GObjPC_GetAllianceID(pPC) &&
                Guild_GetAllianceID(pGuild) == GObjPC_GetAllianceID(pPC))
            {
                *pwResult = 0x18EC;
                return;
            }
        }
    }
    GOBJ_POSITION pos;
    if (!GetSingleton_CGameWorldMgr()->IsSiegeWorld(GObj_Cast(pPC)->GetWorldID(&pos)->wGameWorldID))
    {
        *pwResult = 0x18E1;
        return;
    }
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
    int nSkillID = pRef ? pRef->Params[0].Param : 0;
    if (!GObjChar_UseSiegeSkill(nSkillID, (BYTE*)OwnerPC() + 0xA30, dwTargetID))
        return;
    *pwResult = 1;
}

void CGItemExpendable::UseSiegeSkillOnStruct(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    // A skill (Params[0]) on a damaged structure of the own fortress within Range.
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    if (GObj_Cast(OwnerPC())->IsPC() != 1)
        BSAssertFail();
    if (!GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        *pwResult = 0x18E2;
        return;
    }
    CGObj* pTarget = GObj_Cast(Game_FindObjectByID(dwTargetID));
    if (!pTarget)
    {
        *pwResult = 3;
        return;
    }
    if (!pTarget->IsSiegeStruct() || (GObjChar_Slot405((CGObjChar*)pTarget) & 1) ||
        pTarget->GetMaxHP() == pTarget->GetCurHP())
    {
        *pwResult = 0x18ED;
        return;
    }
    CGObjPC* pPC = OwnerPC();
    CGObj* pOwner = GObj_Cast(pPC);
    GOBJ_POSITION pos;
    if (!GetSingleton_CGameWorldMgr()->IsSiegeWorld(pOwner->GetWorldID(&pos)->wGameWorldID))
    {
        *pwResult = 0x18E1;
        return;
    }
    DWORD dwFortressID = GetSingleton_CGameWorldMgr()->OnLoginInSiegeWorld(
        pOwner->GetWorldID(&pos)->wGameWorldID);
    CSiegeFortress* pFortress =
        GetSingleton_CSiegeFortressMgr()->FindFortress(dwFortressID);
    if (!pFortress)
    {
        *pwResult = 3;
        return;
    }
    if (pFortress->GetOwnerGuild() &&
        Guild_GetID(pFortress->GetOwnerGuild()) != GObjPC_GetGuildID(pPC))
    {
        *pwResult = 0x18E5;
        return;
    }
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
    if (!pRef)
    {
        *pwResult = 2;
        return;
    }
    CGuildMember* pMember = GObjPC_GetGuild(pPC)->FindMember(GObjPC_GetCharID(pPC));
    if (!pMember)
        BSAssertFail();
    if (!(GuildMember_GetSiegeAuthority(pMember) & *(const BYTE*)&pRef->Params[4].Param))
    {
        *pwResult = 0x18E6;
        return;
    }
    if (!g_pRegionManager->CanSee((GOBJ_PLACE*)GItemExpendable_Place(pOwner),
                                  (GOBJ_PLACE*)GItemExpendable_Place(pTarget), 0))
    {
        *pwResult = 0x18ED;
        return;
    }
    const GOBJ_PLACE* pTo = GItemExpendable_Place(pTarget);
    const GOBJ_PLACE* pFrom = GItemExpendable_Place(pOwner);
    float afTo[3];
    afTo[0] = pTo->x;
    afTo[1] = pTo->y;
    afTo[2] = pTo->z;
    float afFrom[3];
    afFrom[0] = pFrom->x;
    afFrom[1] = pFrom->y;
    afFrom[2] = pFrom->z;
    WORD wTargetRegion;
    WORD wOwnerRegion;
    const WORD* pwTargetRegion = pTarget->GetRegionID(&wTargetRegion);
    const WORD* pwOwnerRegion = pOwner->GetRegionID(&wOwnerRegion);
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, afFrom, afTo, pwOwnerRegion, pwTargetRegion);
    float fDistance = Vec3_Length(afOffset);
    if (!((double)(int)pRef->Range >= fDistance))
    {
        *pwResult = 0x18EA;
        return;
    }
    int nSkillID = pRef->Params[0].Param;
    if (!GObjChar_UseSiegeSkill(nSkillID, (BYTE*)OwnerPC() + 0xA30, dwTargetID))
        return;
    *pwResult = 1;
}

CDateTime* GItemExpendable_GetRentExtension(CGObj* pCOSObj, CGItem* pItem, int* pnMinutes,
                                            CDateTime* pdtEnd)
{
    CDateTime dtNow = CDateTime::GetCurrent();
    CDateTime dtEnd = GItemExpendable_RentEnd(pCOSObj);
    int nMinutes = (dtEnd - dtNow).GetTotalMinutes();
    int nCount = pItem->GetStockCount() < nMinutes ? pItem->GetStockCount() : nMinutes;
    *pnMinutes = nCount;
    *pdtEnd += CTimeSpan(nCount * 60);
    return pdtEnd;
}

WORD GItemExpendable_CheckRentTime(CGObj* pCOSObj, CGItem* pItem, const RefObjItem* pRef)
{
    WORD wTypeID;
    if (!GObjChar_IsSilkPet((CGObjChar*)pCOSObj) ||
        !GItemExpendable_Is3_3_13_15(*pItem->GetTID(&wTypeID)) || !(pRef->Params[5].Param & 2))
    {
        return 3;
    }
    CDateTime dtNow = CDateTime::GetCurrent();
    CDateTime dtEnd = GItemExpendable_RentEnd(pCOSObj);
    return (WORD)(((dtEnd - dtNow).GetTotalMinutes() <= 2) + 1);
}

WORD __stdcall GItemExpendable_CheckDataStreams(CGItemExpendable* pItem, CGObj* pTarget)
{
    if (!pTarget)
    {
        pTarget = GObj_Cast(pItem->m_pOwner);
        if (!pTarget)
            return 2;
    }
    const RefObjItem* pRef =
        static_cast<const RefObjItem*>(GObj_Cast(pItem)->m_pRecord->m_pRefObj);
    CGObjPC* pPC = (CGObjPC*)pTarget;
    if (GObjPC_GetServiceSet(pPC) &&
        GObjServiceSet_HasEntry(GObjPC_GetServiceSet(pPC), 5, pRef->ID))
    {
        return 0x1894;
    }
    WORD wTypeID;
    const RefObjItemLinkTables::DataStreamMap& streams = pRef->pLinkTables->mapAll;
    for (RefObjItemLinkTables::DataStreamMap::const_iterator it = streams.begin();
         it != streams.end(); ++it)
    {
        sDataStream* pStream = it->second;
        DWORD dwTag = pStream->m_dw04;
        switch (dwTag)
        {
        case 'BCS1':
        {
            // INC_INVENTORY_SIZE (1): the inventory grows by the first value.
            int nKind = DataStream_GetBCSKind(pStream);
            if (!nKind)
                return 2;
            if (GObjPC_HasServiceKind5(pPC, 'BCS1', nKind))
                return 0x1894;
            if (GObjChar_Slot270(pTarget))
            {
                if (!GItemExpendable_Is3_3_13_15(*pItem->GetTID(&wTypeID)) ||
                    !(pRef->Params[5].Param & 1))
                    return 3;
            }
            else
            {
                if (!GObjChar_IsSilkPet((CGObjChar*)pTarget))
                {
                    BSAssertFail();
                    return 2;
                }
                WORD wResult = GItemExpendable_CheckRentTime(pTarget, pItem, pRef);
                if (wResult != 1)
                    return wResult;
            }
            if (nKind == 1)
            {
                DWORD dwSize = *(const DWORD*)((const BYTE*)pTarget + 0x1C2C);
                DWORD dwUsed = *(const DWORD*)((const BYTE*)pTarget + 0x1C30);
                const std::vector<int>& vecValue =
                    *(const std::vector<int>*)((const BYTE*)pStream + 0x2C);
                if (dwSize < dwUsed + vecValue.at(0))
                    return 2;
            }
            break;
        }
        case 'PSU1':
        {
            // A skill of the target's level ("%s_%03d" with a value) or of the name.
            const RefSkill* pSkill;
            if (static_cast<PSU*>(pStream)->m_nValue)
            {
                char szName[260];
                if (FAILED(StringCchPrintfA(szName, 0xFF, "%s_%03d", pStream->m_strName.c_str(),
                                            pTarget->GetLevel())))
                {
                    BSAssertFail();
                    return 5;
                }
                pSkill = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                               std::string(szName));
            }
            else
            {
                pSkill = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                               pStream->m_strName);
            }
            if (!pSkill)
            {
                BSAssertFail();
                return 2;
            }
            if (GObjChar_HasEntry(pPC, 0, *(const DWORD*)((const BYTE*)pSkill + 4)))
                return 0x1894;
            if (!GObjChar_CanTakeSkill(*(const DWORD*)((const BYTE*)pSkill + 4), pTarget))
                return 2;
            if (GObjChar_IsSilkPet((CGObjChar*)pTarget))
            {
                WORD wResult = GItemExpendable_CheckRentTime(pTarget, pItem, pRef);
                if (wResult != 1)
                    return wResult;
            }
            else
            {
                if (!GObjChar_Slot270(pTarget))
                {
                    BSAssertFail();
                    return 2;
                }
                if (!GItemExpendable_Is3_3_13_15(*pItem->GetTID(&wTypeID)) ||
                    !(pRef->Params[5].Param & 1))
                    return 3;
            }
            break;
        }
        case 'UIL1':
        case 'BFI1':
        {
            const BYTE* pObj = GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            if (GObjPC_HasServiceKind5(pPC, (int)dwTag, *(const int*)(pObj + 8)))
                return 0x1894;
            break;
        }
        case 'UIU1':
        {
            const BYTE* pObj = GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            WORD wObjTypeID = *(const WORD*)(pObj + 0x80);
            if (InstanceItem_IsTypeID(wObjTypeID, 3, 13) && (wObjTypeID & 0xF800) == 0x2000 &&
                GObjPC_HasServiceOfKind(pPC, 3))
            {
                return 0x1894;
            }
            break;
        }
        case 'USU1':
        {
            const RefSkill* pSkill = GameReferenceData_FindSkillByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pSkill)
            {
                BSAssertFail();
                return 2;
            }
            if (GObjChar_HasEntry(pPC, 0, *(const DWORD*)((const BYTE*)pSkill + 4)))
                return 0x1894;
            if (!GObjChar_CanTakeSkill(*(const DWORD*)((const BYTE*)pSkill + 4), pTarget))
                return 2;
            break;
        }
        case 'UQL1':
            if (!g_pQuestManager)
                BSAssertFail();
            if (!QuestManager_FindQuestByName(pStream->m_strName.c_str(), g_pQuestManager))
            {
                BSAssertFail();
                return 2;
            }
            break;
        case 'USL1':
            break;
        default:
            BSAssertFail();
            break;
        }
    }
    return 1;
}

// CGItemExpendable::vf325
BOOL GItemExpendable_IsFullStack(CGItem* pItem)
{
    CInstanceObj* pRecord = GItem_GetRecordObj(pItem);
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    int nMaxStack = ((const RefObjItem*)pRecord->m_pRefObj)->MaxStack;
    if (!nMaxStack)
        BSAssertFail();
    return ((CInstanceItem*)GItem_GetRecordObj(pItem))->Data == nMaxStack;
}

// sub_49F590
WORD GItemExpendable_UseDataStreams(CGObjPC* pPC, CGItem* pItem, int* pnMinutes)
{
    WORD wResult = GItemExpendable_CheckDataStreams((CGItemExpendable*)pItem, GObj_Cast(pPC));
    if (wResult != 1)
        return wResult;
    if (!pPC)
    {
        pPC = (CGObjPC*)GItem_GetOwner(pItem);
        if (!pPC)
            return 2;
    }

    const RefObjItem* pRef = GItem_GetRefItem(pItem);
    CDateTime dtBase((__time32_t)time(NULL));
    dtBase += CTimeSpan(pRef->Params[0].Param);

    const RefObjItemLinkTables::DataStreamMap& mapStreams = pRef->pLinkTables->mapAll;
    CDateTime dtEnd;
    for (RefObjItemLinkTables::DataStreamMap::const_iterator it = mapStreams.begin();
         it != mapStreams.end(); ++it)
    {
        const sDataStream* pStream = it->second;
        DWORD dwTag = pStream->m_dw04;
        DWORD dwID = 0;
        switch (dwTag)
        {
        case DATA_STREAM_PSU1:
        {
            const RefSkill* pSkill;
            if (((const PSU*)pStream)->m_nValue)
            {
                // The skill of the level: "<name>_<level>".
                char szName[256];
                const char* pszName = pStream->m_strName.c_str();
                if (StringCchPrintfA(szName, 0xFF, "%s_%03d", pszName,
                                     GObj_Cast(pPC)->GetLevel()))
                {
                    BSAssertFail();
                    return 5;
                }
                std::string strName(szName);
                pSkill = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                               strName);
            }
            else
            {
                pSkill = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                               pStream->m_strName);
            }
            if (!pSkill)
            {
                BSAssertFail();
                return 2;
            }
            dwID = RefSkill_GetID(pSkill);
            dtEnd = (__time32_t)time(NULL);
            if (GItem_IsTimeLimitItem(pItem, pRef, 2))
            {
                GItemExpendable_GetRentExtension(GObj_Cast(pPC), pItem, pnMinutes, &dtEnd);
            }
            else
            {
                if (!GItem_IsTimeLimitItem(pItem, pRef, 1))
                {
                    BSAssertFail();
                    return 2;
                }
                dtEnd += CTimeSpan((LONG)RefSkill_GetDurationSec(pSkill));
            }
            if (!GItem_RegisterTimedJob(pPC, pItem, 0, RefSkill_GetID(pSkill), dtEnd.GetTime(),
                                        0, 1, 0, 0, 0))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_USU1:
        {
            const RefSkill* pSkill =
                GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                      pStream->m_strName);
            if (!pSkill)
            {
                BSAssertFail();
                return 2;
            }
            dwID = RefSkill_GetID(pSkill);
            dtEnd = (__time32_t)time(NULL);
            dtEnd += CTimeSpan((LONG)RefSkill_GetDurationSec(pSkill));
            if (!GItem_RegisterTimedJob(pPC, pItem, 0, RefSkill_GetID(pSkill), dtEnd.GetTime(),
                                        0, 1, 0, 0, 0))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_BFI1:
        {
            const RefObjCommon* pObj = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            WORD wTypeID = pObj->TypeID;
            dwID = pObj->ID;
            // Only a 3-3-3 object of TypeID4 4 gets a timed job; the notice is sent anyway.
            if (TypeID_Is3_3_3(&wTypeID) && (wTypeID & 0xF800) == 0x2000)
            {
                dtEnd = (__time32_t)time(NULL);
                dtEnd += CTimeSpan(((const BUFF_ITEM*)pStream)->m_nValue);
                if (!GItem_RegisterTimedJob(pPC, pItem, 5, pRef->ID, dtEnd.GetTime(),
                                            DATA_STREAM_BFI1, pObj->ID, 0, 0, 0))
                {
                    BSAssertFail();
                    return 2;
                }
            }
            break;
        }
        case DATA_STREAM_BCS1:
        {
            const BUF_CHARACTER_STATUS* pStatus = (const BUF_CHARACTER_STATUS*)pStream;
            BYTE byKind = BufCharacterStatus_GetKind(pStream);
            dwID = byKind;
            if (!byKind)
                return 2;
            dtEnd = (__time32_t)time(NULL);
            if (!GItem_IsTimeLimitItem(pItem, pRef, 2))
            {
                BSAssertFail();
                return 2;
            }
            GItemExpendable_GetRentExtension(GObj_Cast(pPC), pItem, pnMinutes, &dtEnd);
            int nValue = pStatus->m_vecStatus.at(0);
            // A failed registration returns 2 without an assert here.
            if (!GItem_RegisterTimedJob(pPC, pItem, 5, pRef->ID, dtEnd.GetTime(),
                                        DATA_STREAM_BCS1, byKind, nValue, 0, 0))
            {
                return 2;
            }
            break;
        }
        case DATA_STREAM_UIL1:
        {
            const UsedObjectLimit* pLimit = (const UsedObjectLimit*)pStream;
            const RefObjCommon* pObj = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            dwID = pObj->ID;
            // The remaining count: one less for the target P.
            DWORD dwRemain = (WORD)pLimit->m_nValue2;
            if (pLimit->m_nTarget == sDataStream::TARGET_P)
            {
                if ((WORD)dwRemain)
                    dwRemain += 0xFFFF;
                else
                    BSAssertFail();
            }
            dtEnd = (__time32_t)time(NULL);
            dtEnd += CTimeSpan(pLimit->m_nValue1);
            DWORD dwCounts = ((DWORD)(WORD)dwRemain << 16) | (WORD)pLimit->m_nValue2;
            if (!GItem_RegisterTimedJob(pPC, pItem, 5, pRef->ID, dtBase.GetTime(),
                                        DATA_STREAM_UIL1, pObj->ID, pLimit->m_nValue1,
                                        dtEnd.GetTime(), dwCounts))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_UQL1:
        {
            const UsedObjectLimit* pLimit = (const UsedObjectLimit*)pStream;
            const char* pszName = pStream->m_strName.c_str();
            const BYTE* pQuest =
                QuestManager_FindQuestByName(pszName, GetSingleton_CQuestManager());
            if (!pQuest)
            {
                BSAssertFail();
                return 2;
            }
            WORD wCount = (WORD)pLimit->m_nValue2;
            dwID = *(const DWORD*)(pQuest + 4);
            dtEnd = (__time32_t)time(NULL);
            dtEnd += CTimeSpan(pLimit->m_nValue1);
            __time32_t tEnd = dtEnd.GetTime();
            DWORD dwCounts = ((DWORD)wCount << 16) | (WORD)pLimit->m_nValue2;
            if (!GItem_RegisterTimedJob(pPC, pItem, 5, pRef->ID, tEnd, DATA_STREAM_UQL1,
                                        *(const DWORD*)(pQuest + 4), pLimit->m_nValue1, tEnd,
                                        dwCounts))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_UIU1:
        {
            const RefObjItem* pObj = (const RefObjItem*)GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            WORD wTypeID = pObj->TypeID;
            dwID = pObj->ID;
            if (TypeID_Is3_3_13(&wTypeID) && (wTypeID & 0xF800) == 0x2000)
            {
                // Kind 3: Params[0] of the object as the end time.
                if (!GItem_RegisterTimedJob(pPC, pItem, 3, pObj->ID, pObj->Params[0].Param, 0, 0,
                                            0, 0, 0))
                {
                    BSAssertFail();
                    return 2;
                }
            }
            else
            {
                if (!TypeID_Is3_3_3_10(&wTypeID))
                    break;
                const RefObjItem* pJobObj = (const RefObjItem*)GameReferenceData_FindObjByCodeName(
                    GetSingleton_CGameReferenceData(), pStream->m_strName);
                if (!pJobObj)
                {
                    BSAssertFail();
                    return 2;
                }
                int nJobID = pJobObj->Params[1].Param;
                int nValue = pJobObj->Params[2].Param;
                int nSeconds = pJobObj->Params[0].Param;
                dtEnd = (__time32_t)time(NULL);
                dtEnd += CTimeSpan(nSeconds);
                if (GObjChar_HasEntry((CGObjPC*)GItem_GetOwner(pItem), 10, nJobID))
                    return 6292;
                if (!GItem_RegisterTimedJob(pPC, pItem, 10, pJobObj->ID, dtEnd.GetTime(), nJobID,
                                            nValue, 0, 0, 0))
                {
                    BSAssertFail();
                    return 2;
                }
            }
            break;
        }
        default:
            BSAssertFail();
            return 2;
        }

        if (!dwID || !GObjPC_GetServiceSet(pPC))
        {
            BSAssertFail();
            return 2;
        }
        switch (dwTag)
        {
        case DATA_STREAM_BCS1:
            GItem_NotifyTimedJob(pPC, pItem, 0x79, dwTag, 0, dwID);
            break;
        case DATA_STREAM_PSU1:
        case DATA_STREAM_USU1:
            GItem_NotifyTimedJob(pPC, pItem, 0x6E, dwTag, 0, dwID);
            break;
        case DATA_STREAM_UIL1:
        case DATA_STREAM_BFI1:
        case DATA_STREAM_UQL1:
            // The low byte of UsedObjectLimit::m_nValue2 (+0x2C).
            // BUG(GS-473): a BFI1 tag is a BUFF_ITEM of 0x2C bytes; the byte is read past it.
            GItem_NotifyTimedJob(pPC, pItem, 0x79, dwTag, *((const BYTE*)pStream + 0x2C),
                                 dwID);
            break;
        }
    }
    return 1;
}

// sub_49FF20
WORD GItemExpendable_UseResurrection(DWORD dwAmount, CGObjChar* pPC, DWORD dwExpRate,
                                     DWORD dwRecoverRate)
{
    if (GObj_Cast(pPC)->GetLifeState() != 2)
        return 6279;

    DWORD dwLostExp = (DWORD)abs((int)static_cast<CGObjPC*>(pPC)->m_dwLostExp); // +0x1CE0
    GObjChar_ReturnToTown(pPC, 1);
    float fRate = (float)((double)dwExpRate / 100.0);
    if (GObj_Cast(pPC)->m_pLifeState[0x0C] == 2)
        fRate = (float)(fRate * 0.5);
    float fExp = (float)((double)dwLostExp * fRate);
    DWORD dwExp = (DWORD)(int)fExp;
    float fRest = (float)(fExp - (double)dwExp);
    if (fRest > 0.000001f)
        ++dwExp;
    if (dwExp)
        GObj_Cast(pPC)->OffsetExpPoint(0, dwExp, 0, 0, 0, 0);

    int nHP = 0;
    int nMP = 0;
    if (dwAmount)
    {
        nHP = (int)dwAmount;
        nMP = (int)dwAmount;
    }
    else if (dwRecoverRate)
    {
        float fRecover = (float)((double)dwRecoverRate / 100.0);
        nHP = (int)((double)GObj_Cast(pPC)->GetMaxHP() * fRecover);
        nMP = (int)((double)GObj_Cast(pPC)->GetMaxMP() * fRecover);
    }
    GObjChar_Recover(pPC, nHP, nMP, 8);

    CTrainingCampCommon* pCamp = static_cast<CGObjPC*>(pPC)->m_pTrainingCamp;
    if (pCamp && pCamp->IsMemberLeader((DWORD)GObj_Cast(pPC)->GetID64()) == 1)
        TrainingCamp_5DD8B0(pCamp);
    return 1;
}

// sub_4A00C0
WORD GItemExpendable_UseReturnScroll(CMsg* pMsg, CGObjPC* pPC, int nParam0, int nParam1)
{
    GOBJ_POSITION pos;
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    if (!pMgr->CanReturnTo(GObjPC_GetPosition(pPC, &pos)->wGameWorldID))
        return 6389;
    pMgr = GetSingleton_CGameWorldMgr();
    if (pMgr->Sub5F6C90(*(const DWORD*)GObjPC_GetPosition(pPC, &pos)))
        return 6266;
    if (GObjPC_QB_IsBlocked(pPC, 0x20000))
        return 6239;
    if (GObjPC_GetTeleportState(pPC))
        return 6237;
    if (GObjPC_StateBlock(pPC)[0x0C] == 2)
        return 6261;
    if (GObj_Cast(pPC)->IHaveCart())
        return 6238;

    const BYTE* pTeleport = NULL;
    BYTE byKind;
    *pMsg >> byKind;
    WORD wRegionID;
    float afPos[3];
    WORD wWorldID;
    switch (byKind)
    {
    case 2:
        if (!GObjChar_GetReturnPointA((CGObjChar*)pPC, &wRegionID, afPos, &wWorldID))
            return 6277;
        break;
    case 3:
        if (!GObjChar_GetReturnPointB((CGObjChar*)pPC, &wRegionID, afPos, &wWorldID))
            return 6278;
        break;
    case 7:
    {
        // An optional teleport of the reference data (+0xA8C) by the DWORD of the packet.
        DWORD dwTeleportID;
        *pMsg >> dwTeleportID;
        pTeleport = GameReferenceData_FindOptionalTeleport(GetSingleton_CGameReferenceData(),
                                                           dwTeleportID);
        if (!pTeleport || !**(const WORD* const*)(pTeleport + 0x20))
        {
            BSAssertFail();
            return 2;
        }
        if (!RefOptionalTeleport_IsLevelInRange(pTeleport, GObjPC_GetLevel(pPC)))
            return 6397;
        wWorldID = *(const WORD*)(pTeleport + 0x2C);
        break;
    }
    default:
        return 2;
    }

    // BUG(GS-472): the game world of the target is not checked for NULL before its slot 21.
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(wWorldID);
    DWORD dwResult = 0;
    if (!pWorld->CanEnter(pPC, &dwResult))
        return (WORD)dwResult;
    if (GetSingleton_CGameWorldMgr()->IsSiegeWorld(wWorldID) == 1)
    {
        if (GObj_Cast(pPC)->GetJobState() != 4)
            return 6377;
        if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning() == 1)
            return 6386;
    }

    GObjChar_Slot300((CGObjChar*)pPC, GObjPC_PrepareWorldEntry(pPC), 1);
    GObjChar_4E0B50((CGObjChar*)pPC, (DWORD)pTeleport, (BYTE)((nParam1 == 0) + 1), 3,
                    (float)(DWORD)nParam0, byKind);
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 11, 4, byKind);
    return 1;
}

// sub_4A0380
WORD GItemExpendable_UseResurrectScroll(CGObjPC* pPC, int nParam0, int nParam1,
                                        const std::string* pDesc2, const std::string* pDesc3)
{
    if (GObjPC_QB_IsBlocked(pPC, 0x20000))
        return 6239;
    if (GObjPC_GetTeleportState(pPC))
        return 6237;
    if (GObjPC_StateBlock(pPC)[0x0C] == 2)
        return 6261;
    GOBJ_POSITION pos;
    if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning() == 1)
    {
        WORD wWorldID = GObjPC_GetPosition(pPC, &pos)->wGameWorldID;
        if (GetSingleton_CGameWorldMgr()->IsSiegeWorld(wWorldID) == 1)
            return 6379;
    }
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    if (pMgr->Sub5F6C90(*(const DWORD*)GObjPC_GetPosition(pPC, &pos)))
        return 6266;

    BYTE byState = (BYTE)((nParam1 == 0) + 1);
    if (Util_StrCmpNoCase(pDesc2->c_str(), "RESURRECT") &&
        Util_StrCmpNoCase(pDesc2->c_str(), "THIEFDEN"))
    {
        return 2;
    }

    DWORD dwTeleport;
    DWORD dwThiefDen;
    if (!Util_StrCmpNoCase(pDesc2->c_str(), "THIEFDEN"))
    {
        if (GObj_Cast(pPC)->GetJobState() != 2)
            return 6250;
        // The teleport (+0x190) of the reference object named by Params[3].
        const RefObjCommon* pObj = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
            GetSingleton_CGameReferenceData(), *pDesc3);
        if (!pObj || !pObj->pTeleport)
            return 2;
        dwThiefDen = 1;
        dwTeleport = (DWORD)pObj->pTeleport;
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 11, 2, 0);
    }
    else
    {
        if (GObj_Cast(pPC)->IHaveCart())
            return 6238;
        dwThiefDen = 0;
        dwTeleport = 0;
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 11, 1, 0);
    }
    GObj_Cast(pPC)->SaveCurPosAsLastTelPosition();
    GObjChar_Slot300((CGObjChar*)pPC, GObjPC_PrepareWorldEntry(pPC), 1);
    GObjChar_4E0B50((CGObjChar*)pPC, dwTeleport, byState, 3, (float)(DWORD)nParam0,
                    dwThiefDen);
    return 1;
}

// sub_4A05B0
WORD GItemExpendable_CheckHwanItem(CGObjChar* pPC)
{
    if (!pPC)
        return 2;
    if (GObj_Cast(pPC)->GetLifeState() == 2)
        return 6281;
    if (GObj_Cast(pPC)->GetBodyMode() == 1)
        return 6350;
    return ((CInstancePC*)GObj_Cast(pPC)->m_pRecord)->RemainHwanCount != 5 ? 1 : 6206;
}

// sub_4A0600
WORD GItemExpendable_UseHwanItem(CGObjChar* pPC, BYTE byValue)
{
    WORD wResult = GItemExpendable_CheckHwanItem(pPC);
    if (wResult == 1)
    {
        GObjChar_Slot300(pPC, GObjPC_PrepareWorldEntry((CGObjPC*)pPC), 1);
        GObjPC_4E4D00(pPC, byValue, 0);
    }
    return wResult;
}

// sub_4A0650
void GItemExpendable_UseTimedJobItem(CGItem* pItem, WORD* pwResult)
{
    *pwResult = 2;
    const RefObjItem* pRef = GItem_GetRefItem(pItem);
    int nSeconds = pRef->Params[0].Param;
    int nJobID = pRef->Params[1].Param;
    int nValue = pRef->Params[2].Param;
    CDateTime dtEnd((__time32_t)time(NULL));
    dtEnd += CTimeSpan(nSeconds);

    CGObjPC* pOwner = (CGObjPC*)GItem_GetOwner(pItem);
    if (GObjPC_GetServiceSet(pOwner) &&
        GObjServiceSet_HasKind10(GObjPC_GetServiceSet(pOwner), nJobID))
    {
        *pwResult = 6292;
        return;
    }
    __int64 nItemID = pItem->GetSerial();
    if (GObjPC_RegisterTimedJob(pOwner, 10, pRef->ID, dtEnd.GetTime(), nJobID, nValue, 0, 0, 0,
                                nItemID, 0) == 1)
    {
        *pwResult = 1;
    }
}

// sub_4A0780
void GItemExpendable_RegisterCollectionBook(CGObjChar* pPC, CGItem* pItem, WORD* pwResult)
{
    if (!pPC || !GObj_Cast(pPC)->IsPC())
    {
        *pwResult = 6206;
        return;
    }
    if (GObj_Cast(pPC)->IsRegisteredCollectionBook_Item2(
            (DWORD)GObj_Cast(pItem)->GetCodeName()) == 1)
    {
        *pwResult = 6168;
        return;
    }
    if (!GObjPC_RegisterCollectionBookItem(pPC, GObj_Cast(pItem)->GetCodeName()))
    {
        *pwResult = 2;
        return;
    }
    *pwResult = 1;

    std::string strCodeName(GObj_Cast(pItem)->GetCodeName());
    const BYTE* pQuest =
        GameReferenceData_FindQuestByName(GetSingleton_CGameReferenceData(), strCodeName);
    if (pQuest)
    {
        GetSingleton_CLogBuilder()->LogChar(GObj_Cast(pItem)->GetCodeName(), (CGObjPC*)pPC, 243,
                                            *(const DWORD*)(pQuest + 0x94),
                                            *(const DWORD*)(pQuest + 0x58));
    }
}

// sub_4A08E0
void __stdcall GItemExpendable_EnterInstanceWorld(CGItem* pItem, CGObjChar* pPC,
                                                  WORD* pwResult)
{
    if (!pPC || !GObj_Cast(pPC)->IsPC())
    {
        *pwResult = 6206;
        return;
    }
    const BYTE* pRegion = (const BYTE*)GObj_Cast(pPC)->m_pRegion;
    if (pRegion && (*(const BYTE* const*)(pRegion + 0x10))[2] == 1)
    {
        *pwResult = 6219;
        return;
    }

    const RefObjItem* pRef = GItem_GetRefItem(pItem);
    const BYTE* pWorld =
        GameReferenceData_FindWorldByCodeName(pRef->Params[1].Desc,
                                              GetSingleton_CGameReferenceData());
    if (!pWorld || !pRef)
    {
        *pwResult = 6206;
        return;
    }
    BYTE byMaxLevel = (BYTE)pRef->Params[3].Param;
    BYTE byMinLevel = (BYTE)pRef->Params[2].Param;
    if (byMinLevel > GObj_Cast(pPC)->GetLevel() || GObj_Cast(pPC)->GetLevel() > byMaxLevel)
    {
        *pwResult = 6225;
        return;
    }
    if ((BYTE)pRef->Params[5].Param == 7)
    {
        const BYTE* pParty = GObjPC_GetParty(pPC);
        if (!pParty || GObj_Cast(pPC)->GetJID() != *(const DWORD*)(pParty + 0x0C))
        {
            *pwResult = 6223;
            return;
        }
    }

    sGameWorldCreateParam param;
    param.m_dw0 = GObj_Cast(pPC)->GetJID();
    param.m_b4 = 9;
    param.m_dw8 = pRef->ID;
    param.m_b12 = 5;
    param.m_b13 = 0;
    param.m_dwDuration = *(const DWORD*)(pWorld + 0x2C);
    param.m_dwEmptyRemainTime = *(const DWORD*)(pWorld + 0x30);
    param.m_b24 = 0;
    DWORD dwKey = GameWorld_MakeKey(*(const DWORD*)pWorld, 1);
    WORD wResult = GetSingleton_CGameWorldMgr()->CreateInstanceWorld(pPC, &dwKey,
                                                                     &param);
    if (wResult == 1)
    {
        *pwResult = 1;
    }
    else
    {
        *pwResult = 6206;
        if (wResult == 7)
            *pwResult = 6226;
    }
}

// sub_4A1D30
const BYTE* GameReferenceData_FindQuestByName(CGameReferenceData* pRef,
                                              const std::string& strName)
{
    return MapFindValue(RefData_Member<RefByNameMap>(pRef, 0xB7C), strName);
}

// sub_4A1F00
const BYTE* GameReferenceData_FindOptionalTeleport(CGameReferenceData* pRef, DWORD dwID)
{
    return MapFindValue(RefData_Member<RefByIDMap>(pRef, 0xA8C), dwID);
}

// sub_4A1ED0
BOOL RefOptionalTeleport_IsLevelInRange(const BYTE* pTeleport, BYTE byLevel)
{
    WORD wMin = *(const WORD*)(pTeleport + 0x2E);
    if (wMin)
    {
        WORD wMax = *(const WORD*)(pTeleport + 0x30);
        if (wMax && (byLevel < wMin || byLevel > wMax))
            return FALSE;
    }
    return TRUE;
}

// sub_4A2030
const BYTE* GameReferenceData_FindA34ByName(CGameReferenceData* pRef, const std::string& strName)
{
    RefVector& vec = RefData_Member<RefVector>(pRef, 0xA34);
    for (RefVector::iterator it = vec.begin(); it != vec.end(); ++it)
    {
        const BYTE* pEntry = *it;
        if (IsSameString(RefData_String(pEntry, 0x04).c_str(), strName.c_str(), 0x10001))
            return pEntry;
    }
    return NULL;
}

// sub_4A21E0
DWORD GameReferenceData_FindFortressIDOfWorld(CGameReferenceData* pRef,
                                              const std::string& strWorldCodeName)
{
    const BYTE* pWorld = GameReferenceData_FindWorldByCodeName(strWorldCodeName, pRef);
    if (!pWorld)
        return 0;
    std::string strFortress("");
    if (!GameReferenceData_GetParamString("REF_SIEGE_FORTRESS", pRef,
                                          RefData_String(pWorld, 0x34), strFortress))
    {
        return 0;
    }
    RefVector& vec = RefData_Member<RefVector>(pRef, 0x9FC);
    for (RefVector::iterator it = vec.begin(); it != vec.end(); ++it)
    {
        const BYTE* pFortress = *it;
        if (IsSameString(RefData_String(pFortress, 0x08).c_str(), strFortress.c_str(), 0x10001))
            return *(const DWORD*)(pFortress + 4);
    }
    return 0;
}

// sub_4A23D0 / sub_4A2490
BOOL GameReferenceData_GetParamString(const char* pszGroup, CGameReferenceData* pRef,
                                      const std::string& strName, std::string& strOut)
{
    std::string strGroup(pszGroup, strlen(pszGroup));
    RefParamMap& params = RefData_Member<RefParamMap>(pRef, 0xABC);
    RefParamMap::iterator itEnd = params.upper_bound(strGroup);
    for (RefParamMap::iterator it = params.lower_bound(strGroup); it != itEnd; ++it)
    {
        const BYTE* pParam = it->second;
        if (IsSameString(RefData_String(pParam, 0x20).c_str(), strName.c_str(), 0) &&
            IsSameString(RefData_String(pParam, 0x58).c_str(), "STRING", 0))
        {
            strOut.assign(RefData_String(pParam, 0x3C), 0, std::string::npos);
            return TRUE;
        }
    }
    return FALSE;
}

// sub_4A25C0
DWORD GameReferenceData_GetObjListValue(const std::string& strCodeName, CGameReferenceData* pRef,
                                        BYTE byIndex)
{
    if (!strCodeName.size() || (BYTE)(byIndex - 1) > 0x6D)
        return 0;
    const BYTE* pObj = GameReferenceData_FindObjByCodeName(pRef, strCodeName);
    if (!pObj)
        return 0;
    RefListByIDMap& lists = RefData_Member<RefListByIDMap>(pRef, 0xA44);
    RefListByIDMap::iterator it = lists.find(*(const int*)(pObj + 0x0C));
    if (it == lists.end() || !it->second)
        return 0;
    return it->second->at(byIndex - 1);
}

// sub_4A2B00
BOOL GameReferenceData_HasA0CValue(CGameReferenceData* pRef, DWORD dwValue, DWORD dwKey)
{
    RefByIDMultiMap& entries = RefData_Member<RefByIDMultiMap>(pRef, 0xA0C);
    std::pair<RefByIDMultiMap::iterator, RefByIDMultiMap::iterator> range =
        entries.equal_range(dwKey);
    for (RefByIDMultiMap::iterator it = range.first; it != range.second; ++it)
    {
        if (*(const DWORD*)(it->second + 8) == dwValue)
            return TRUE;
    }
    return FALSE;
}

// sub_4A2CE0
DWORD RefValueListMap_Get(const std::string& strKey, RefValueListMap* pMap, BYTE byIndex)
{
    RefValueListMap::iterator it = pMap->find(strKey);
    if (it == pMap->end())
        return 0;
    std::vector<DWORD>* pList = it->second;
    // BUG(GS-471): the size is checked against byIndex, the entry read is byIndex - 1: the last
    // entry is never returned and byIndex 0 throws out_of_range.
    if (pList->size() <= byIndex)
        return 0;
    return pList->at(byIndex - 1);
}
