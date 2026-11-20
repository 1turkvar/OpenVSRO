#include "GameServer/GItemExpendable.h"

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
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

int g_nGItemExpendableNew = 0;

// sub_49A840
CGObj* GObjPool_New3_3()
{
    CGItemExpendable* pItem = GItemExpendablePool_Pop();
    if (!pItem)
    {
        GItemExpendablePool_Grow();
        pItem = GItemExpendablePool_Pop();
    }
    g_nGItemExpendableNew += 1;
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
        GItemExpendablePool_Push(*ppObj);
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
