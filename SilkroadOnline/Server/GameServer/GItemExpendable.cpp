#include "GameServer/GItemExpendable.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/GuildCommon.h"
#include "GameServer/AQGameJobs.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GObjExtern.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/GObjFactory.h"
#include "GameServer/OpenMarket.h"

namespace
{

const char s_szGItemExpendableFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GItemExpendable.cpp";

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

} // namespace

// sub_4A0B50: the member pointer and its parameter (8 bytes in this build) are NULL / 0.
CChunkAllocatorST<CGItemExpendable> g_GItemExpendablePool(NULL, 0, 500, "CGItemExpendable");

// sub_49A840
CGObj* GObjPool_New3_3()
{
    CGItemExpendable* pItem = g_GItemExpendablePool.Alloc();
    pItem->Reset();
    pItem->m_by140 = 1;
    return pItem;
}

int GItem_SetCount(CGItem* pItem, int nCount)
{
    GItemExpendable_StoreCount(pItem, nCount);
    return nCount;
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

void CGItemExpendable::vf213(CGObj** ppObj)
{
    if (!*ppObj)
        return;
    if ((*ppObj)->m_by140)
    {
        (*ppObj)->m_by140 = 0;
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

int CGItemExpendable::vf301(WORD* pwError)
{
    *pwError = 3;
    return 0;
}

int CGItemExpendable::vf302(WORD* pwError)
{
    *pwError = 3;
    return 0;
}

CGItem* CGItemExpendable::vf312(int nCount)
{
    WORD wTypeID;
    if (GItemExpendable_Is3_3_13_15(*GetTID(&wTypeID)))
    {
        const RefObjItem* pRef =
            static_cast<const RefObjItem*>(GItemExpendable_Record(this)->m_pRefObj);
        if (pRef->Params[5].Param & 2)
            return NULL;
    }
    int nCurCount = vf314();
    if (nCurCount <= nCount)
    {
        BSAssertFail();
        if (nCount >= nCurCount)
            return NULL;
    }
    vf315(nCurCount - nCount);
    CGItem* pNew = static_cast<CGItem*>(CloneItem(NULL));
    if (!pNew)
    {
        BSAssertFail();
        return NULL;
    }
    pNew->vf315(nCount);
    return pNew;
}

int CGItemExpendable::vf313(int nCount)
{
    int nCurCount = vf314();
    if (nCurCount <= nCount &&
        !BSAssertDialog(3619, s_szGItemExpendableFile, "cur_stock_count > count_to_dec"))
    {
        DebugBreak();
    }
    nCurCount -= nCount;
    vf315(nCurCount);
    return nCurCount;
}

int CGItemExpendable::vf314()
{
    return GItemExpendable_Record(this)->Data;
}

int CGItemExpendable::vf315(int nCount)
{
    if (nCount < 0)
    {
        BSAssertFail();
        nCount = 0;
    }
    GItemExpendable_StoreCount(this, nCount);
    return nCount;
}

int CGItemExpendable::vf316(int nDelta)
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

int CGItemExpendable::vf325()
{
    return GItemExpendable_IsFullStack(this);
}

WORD CGItemExpendable::vf317(DWORD dwArg1, DWORD dwArg2)
{
    if (IsBullet() == 1 && dwArg2 == 7)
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

int GObjPC_ServiceSetCall655BE0(CGObjPC* pPC, int nArg1, int nArg2, int nArg3, int nArg4,
                                int nArg5, int nArg6, int nArg7, int nArg8, __int64 nID64,
                                int nArg11)
{
    if (!GObjPC_GetServiceSet(pPC))
        return 0;
    return GObjServiceSet_Sub655BE0(GObjPC_GetServiceSet(pPC), nArg1, nArg2, nArg3, nArg4, nArg5,
                                    nArg6, nArg7, nArg8, nID64, nArg11);
}

int GObjPC_ServiceSetCall656570(CGObjPC* pPC, BYTE byKind)
{
    if (!GObjPC_GetServiceSet(pPC))
        return 0;
    return GObjServiceSet_Sub656570(GObjPC_GetServiceSet(pPC), byKind);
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

WORD CGItemExpendable::vf306(int* pnCount, CMsg* pMsg, DWORD dwArg3)
{
    if (!m_pOwner || !GObj_Cast(m_pOwner)->IsPC())
    {
        BSAssertFail();
        return 2;
    }
    WORD wResult = 0x183E;
    int nCount = vf314();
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
            vf327(pMsg, &wResult, dwArg3);
            break;
        case 10:
            vf330(pMsg, &wResult, dwArg3);
            break;
        default:
            vf308(pMsg, &wResult, dwArg3);
            break;
        }
        break;
    case 2:
        if ((*GetTID(&wTypeID) & 0xF800) == 0x3800)
            vf327(pMsg, &wResult, dwArg3);
        else
            vf308(pMsg, &wResult, dwArg3);
        break;
    case 3:
        vf307(pMsg, &wResult, dwArg3);
        break;
    case 6:
        if ((*GetTID(&wTypeID) >> 11) == 2)
        {
            vf329(pMsg, &wResult, dwArg3);
            break;
        }
        if (GObj_Cast(m_pOwner)->m_pLifeState[0x11] != 1)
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
            GItemExpendable_RegisterCollectionBook((CGObjChar*)m_pOwner, this, &wResult);
            break;
        case 7:
            GItemExpendable_EnterInstanceWorld(this, (CGObjChar*)m_pOwner, &wResult);
            break;
        }
        break;
    case 13:
        if ((*GetTID(&wTypeID) & 0xF800) == 0x6000)
            vf328(pMsg, &wResult, &nUsed, dwArg3);
        else
            vf309(pMsg, &wResult, &nUsed, dwArg3);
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
    CGObj* pOwner = GObj_Cast(m_pOwner);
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

void CGItemExpendable::vf308(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    WORD wTypeID;
    BYTE byTID3 = (BYTE)((*GetTID(&wTypeID) >> 7) & 0xF);
    BYTE byTID4 = (BYTE)((*GetTID(&wTypeID) >> 11) & 0x1F);
    CGObj* pOwner = GObj_Cast(m_pOwner);
    if (byTID3 == 1)
    {
        if (byTID4 == 8)
        {
            if (pOwner->GetBodyMode() == 1)
            {
                *pwResult = 0x18CE;
                return;
            }
            GObjPC_Sub4E4D00(m_pOwner, 5, 0);
            *pwResult = 1;
            return;
        }
        int nCoolID = 0;
        if (!GObjPC_CheckItemCooldown(m_pOwner, &nCoolID, this))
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
        if (GObjPC_GetStatusBlock(m_pOwner)[4] & 0x20)
        {
            // The owner's HP potion takes HP in this state; the MP comes back at once.
            pOwner->ConsumeHpMp(nHP, 0, 0x20);
            GObjChar_Recover((CGObjChar*)m_pOwner, 0, nMP, 0x20);
        }
        else
        {
            GObjPC_AddPotionRecovery(m_pOwner, nHP, nMP, bOverTime);
        }
        float fDelay;
        const RefObjCommonRow* pOwnerRef = GObj_Cast(m_pOwner)->m_pRecord->m_pRefObj;
        if (pOwnerRef->Country)
            fDelay = bOverTime ? 15.1f : 4.0999999f;
        else
            fDelay = bOverTime ? 1.1f : 4.0999999f;
        GObjPC_StartItemCooldown(m_pOwner, nCoolID, fDelay);
        *pwResult = 1;
        return;
    }
    if (byTID3 != 2)
        return;
    int nCoolID = 0;
    if (!GObjPC_CheckItemCooldown(m_pOwner, &nCoolID, this))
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
        GObjCharStatus_ApplyPotion(GObjPC_GetStatusBlock(m_pOwner), NULL, 0, anParams, &nFlag);
        fDelay = 20.1f;
    }
    else
    {
        int anParams[6] = { 0, 0, 0, 0, 0, 0 };
        GetParams6(anParams);
        GObjCharStatus_ApplyPotion(GObjPC_GetStatusBlock(m_pOwner), anParams, 0, NULL, NULL);
        fDelay = 1.1f;
    }
    GObjPC_StartItemCooldown(m_pOwner, nCoolID, fDelay);
    *pwResult = 1;
}

void CGItemExpendable::UseGuildItem(WORD* pwResult, CMsg* pMsg)
{
    if (!m_pOwner)
        BSAssertFail();
    CGObjPC* pPC = m_pOwner;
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
        if (GObjPC_Sub4959D0(pPC) == 1)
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
        if (GObjPC_Slot360(pPC) || GObjPC_Field0C0C(pPC))
        {
            *pwResult = 5;
            return;
        }
        WORD wObjTypeID = *(const WORD*)(pObj + 0x80);
        if (TypeID_Is44B4B0(&wObjTypeID) != 1)
            BSAssertFail();
        WORD wResult = GObjPC_CanSummonCOS(pPC, pObj);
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
        const BYTE* pMercenary = RefMercenary_Find(
            (BYTE*)GetSingleton_CGameReferenceData() + 0x8DC, strCodeName, byLevel);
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
        if (!GameWorldMgr_CanReturnTo(g_pGameWorldMgr, pOwner->GetWorldID(&pos)->wGameWorldID))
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
        __int64 nID64 = vf319();
        if (GObjPC_ServiceSetCall655BE0(pPC, 2, 3, nValue, pRef->ID, 0, 0, 0, 0, nID64, 0) == 1 &&
            Manager_D6A98C_Sub5B9E00(GetSingleton_D6A98C(), pPC))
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
    CGItem* pItem = GObjChar_GetEquippedItem((CGObjChar*)m_pOwner, bySlot);
    *ppItem = pItem;
    if (pItem && pItem->IsContainerSummonerItem())
    {
        DWORD dwValue = *(const DWORD*)(pItem->vf303() + 4);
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
    CGObjPC* pPC = m_pOwner;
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
