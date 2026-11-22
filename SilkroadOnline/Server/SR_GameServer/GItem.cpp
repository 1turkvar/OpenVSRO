#include "SR_GameServer/GItem.h"

#include <math.h>
#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "BSLib/Util/TimeSpan.h"           // CDateTime
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/AQAvatarSpecial.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/AQStorageUpdater.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/OpenMarketAgent.h"
#include "SR_GameServer/TradeMgr.h"

const char* GItem_GetCreaterName(CGItem* pItem)
{
    return GItem_GetRecord(pItem)->CreaterName.c_str();
}

BYTE GItem_GetOptLevel(CGItem* pItem, BOOL bTotal, BYTE byExtra)
{
    if (!bTotal)
        return GItem_GetRecord(pItem)->OptLevel;
    BYTE byOptLevel = GItem_GetRecord(pItem)->OptLevel;
    BYTE byLevel = (BYTE)(GItem_SumBindingOptionValues2(pItem) + byOptLevel + byExtra);
    // The original passes the slot of byExtra for the high WORD (it is not read again).
    WORD wHigh = 0;
    DWORD dwOut = 0;
    WORD wID = 0;
    mfunc_desc* pDesc = NULL;
    if (GItem_FindMagParam(pItem, 0x7265696E, &wHigh, &dwOut, &pDesc, &wID) == -1)
        return byLevel;
    return (BYTE)(byLevel + ((const BYTE*)pDesc)[0x10]);
}

BYTE GItem_SumBindingOptionValues2(CGItem* pItem)
{
    BYTE bySum = 0;
    CInstanceItem::BindingOptionList* pList = GItem_FindBindingOptions(pItem, 2);
    if (pList)
    {
        for (CInstanceItem::BindingOptionList::iterator it = pList->begin();
             it != pList->end(); ++it)
        {
            if (*it)
                bySum = (BYTE)(bySum + (*it)->nOptValue);
        }
    }
    return bySum;
}

BYTE GItem_GetMagParamNum(CGItem* pItem)
{
    BYTE byNum = GItem_GetRecord(pItem)->MagParamNum;
    if (byNum > 12)
    {
        LogPrintf(0x2000001, "Item's MagParamNum(%d) is out of range", byNum);
        BSAssertFail();
    }
    return byNum;
}

BOOL GItem_HasID64(CGItem* pItem)
{
    return GItem_GetRecord(pItem)->ID64 != 0;
}

int GItem_GetMaxStack(CGItem* pItem)
{
    CInstanceItem* pRecord = GItem_GetRecord(pItem);
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    return static_cast<RefObjItem*>(pRecord->m_pRefObj)->MaxStack;
}

BYTE GItem_GetReqLevel(CGItem* pItem, BYTE byIndex)
{
    CInstanceItem* pRecord = GItem_GetRecord(pItem);
    if (byIndex >= 4)
        BSAssertFail();
    const RefObjReqLevel& req = pRecord->m_pRefObj->ReqLevel[byIndex];
    if (req.Type < 0)
        return 0;
    return req.Level;
}

int GItem_GetDegree(CGItem* pItem)
{
    BYTE byClass = static_cast<RefObjItem*>(GItem_GetRecord(pItem)->m_pRefObj)->ItemClass;
    if (!byClass)
        return 0;
    if (GItem_IsEquip(pItem))
        return (byClass - 1) / 3 + 1;
    return byClass;
}

// ---------------------------------------------------------------------------------------------
// CGItem

BS_IMPLEMENT_RUNTIME_CLASS(CGItem, NULL, NULL, &CGObj::classCGObj)

CGItem::CGItem()
{
    m_byLifeState = 0;
    m_by18D = 0;
    m_pLifeState = &m_byLifeState;
}

CGItem::~CGItem()
{
}

void CGItem::Reset()
{
    CGObj::Reset();
    m_fPickOwnerTime = 0.0f;
    m_pOwner = NULL;
    m_dwPickOwnerJID = 0;
    m_dwOwnerID = 0;
    m_dwItemLock = 0;
    m_nID64 = 0;
    m_nSerial = 0;
}

BOOL CGItem::EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2, float f,
                        DWORD dwFlag)
{
    GetSingleton_CMap();
    Map_FitPlace(&place2, &dwWorldRegion, 1, place);
    if (!CGObj::EnterWorld(dwWorldRegion, place, place2, f, dwFlag))
        return FALSE;
    m_fLifeStateTime = 0.0f;
    GetSingleton_CGame()->AddItem(this);
    return TRUE;
}

void CGItem::Update(float fElapsed)
{
    if (m_pOwner)
        BSAssertFail();
    if (GetLifeState() != 2)
        BSAssertFail();
    if (m_dwPickOwnerJID && m_dwPickOwnerJID != (DWORD)-1)
    {
        m_fPickOwnerTime = m_fPickOwnerTime + fElapsed;
        if (m_fPickOwnerTime >= 30.0)
            ReleasePickOwner();
    }
    CGObj::Update(fElapsed);
}

// sub_492480 (__stdcall): the options of the list that belong to the item (nItemDBID is its
// ID64) move to the record.
static void GItem_TakeBindingOptions(CGItem* pItem, CInstanceItem::BindingOptionList* pList)
{
    if (pList->empty())
        return;
    __int64 nID64 = pItem->GetID64();
    CInstanceItem::BindingOptionList::iterator it = pList->begin();
    while (it != pList->end())
    {
        CInstanceBindingOptionWithItem* pOption = *it;
        if (nID64 != pOption->nItemDBID)
        {
            ++it;
            continue;
        }
        BYTE byType = pOption->GetOptType();
        if (!byType)
        {
            BSAssertFail();
            LogPrintf(0x2000000, "Invalid bind option type value is used!! (%d)", 0);
        }
        pItem->GetRecord()->AddBindingOption(byType, pOption);
        it = pList->erase(it);
    }
}

BOOL CGItem::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord, DWORD dwArg4,
                        DWORD dwArg5)
{
    if (!CGObj::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5))
        return FALSE;
    m_nID64 = static_cast<CInstanceItem*>(pRecord)->ID64;
    if (dwArg5)
        GItem_TakeBindingOptions(this, (CInstanceItem::BindingOptionList*)dwArg5);
    return TRUE;
}

void CGItem::Release()
{
    InstanceItem_ReleaseBindingOptions(GetRecord());
    InstanceItem_ReleaseRentInfo(GetRecord());
    CGObj::Release();
    m_strDropper.clear();
    m_byLifeState = 0;
    m_by18D = 0;
}

void CGItem::LeaveWorld()
{
    GetSingleton_CGame()->RemoveItem(this);
    CGObj::LeaveWorld();
}

// The ID64 the item had goes to m_nID64; the record is set without a dirty group.
void CGItem::SetID64(__int64 nID64)
{
    CInstanceItem* pRecord = GetRecord();
    m_nID64 = pRecord->ID64;
    DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->ID64, nID64, 0);
}

__int64 CGItem::GetID64()
{
    return GetRecord()->ID64;
}

// 0x490210 (CGItem slot 226 is the same code)
void CGObj::Despawn()
{
    SetLifeState(2, 0xFF, 0.0f);
}

BYTE CGItem::SetSpawnLifeState()
{
    return SetLifeState(2, 0xFF, 0.0f);
}

void CGItem::WriteStateToStream(CByteStream* pStream, int nMode)
{
    CGObj::WriteStateToStream(pStream, nMode);
    if (nMode == 2 && !m_pOwner)
    {
        BYTE byHasPickOwner = m_dwPickOwnerJID != 0;
        pStream->Write<BYTE>(byHasPickOwner);
        if (byHasPickOwner == 1)
            pStream->Write<DWORD>(m_dwPickOwnerJID);
        pStream->Write<BYTE>(GetRarityFlags());
    }
}

void CGItem::WriteToStream(CByteStream* pStream, int nMode)
{
    switch (nMode)
    {
    case 1:
        if (!m_pOwner)
            BSAssertFail();
        m_pRecord->Write(pStream, 1);
        break;
    case 2:
        m_pRecord->Write(pStream, 2);
        if (!m_pOwner)
            WriteStateToStream(pStream, 2);
        break;
    case 4:
        if (m_pOwner)
            BSAssertFail();
        m_pRecord->Write(pStream, 4);
        break;
    default:
        BSAssertFail();
        break;
    }
}

WORD CGItem::DoJob(int* pnCount, CMsg* pMsg, DWORD dwArg3)
{
    BSAssertFail();
    return 2;
}

void CGItem::UseSummonOrScroll(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    BSAssertFail();
}

void CGItem::UsePotion(CMsg* pMsg, WORD* pwResult, DWORD dwArg3)
{
    BSAssertFail();
}

// vf309: the original leaves what the assert returns in eax; no caller reads it
// (CGItemExpendable::vf309 returns nothing).

void CGItem::UseMiscItem(CMsg* pMsg, WORD* pwResult, int* pnUsed, DWORD dwArg4)
{
    BSAssertFail();
}

// 1 when the item is used up (gold, or merged into the picker's stack in the slot) and ends; 0
// when it goes to the picker. An item that is not on the ground returns 1 at once.
int CGItem::PickUp(BYTE bySlot, CGObjChar* pPicker)
{
    if (GetLifeState() != 2)
        return 1;
    int nUsed = 0;
    if (IsGold() == 1)
    {
        if (GetID64() || bySlot != 0xFE)
            BSAssertFail();
        if (GObj_Cast(pPicker)->IsPC() == 1)
            GObjPC_AddGold(pPicker, GetRecord()->Data);
        nUsed = 1;
    }
    else if (IsExpendables() == 1)
    {
        CGItem* pStack = GObjChar_GetInventoryItem(pPicker, bySlot);
        if (pStack)
        {
            if (!pStack->GetRecord()->ID64)
                BSAssertFail();
            int nCount = 0;
            if (GItem_GetMergeCount(pStack, this, &nCount) == 1)
            {
                if (nCount < GetStockCount())
                    BSAssertFail();
                pStack->AddStockCount(nCount);
            }
            else
            {
                BSAssertFail();
            }
            nUsed = 1;
        }
    }
    if (!m_pRegion)
        BSAssertFail();
    if (nUsed == 1)
    {
        SetOwner(NULL);
        SetLifeState(3, 0xFF, 0.0f);
    }
    else
    {
        SetOwner(GObj_Cast(pPicker));
        SetLifeState(0, 0xFF, 0.0f);
    }
    GetSingleton_CGame()->RemoveItem(this);
    LeaveWorld();
    return nUsed;
}

// The item lands 8 .. 20 away from the position in a random direction (a monster owner by its
// class: 3 / 8 10 .. 30, 4 10 .. 40, 5 20 .. 100); when it cannot enter there, it enters at the
// position itself.
int CGItem::DropToGround(DWORD dwWorldRegion, DWORD dwPlace00, DWORD dwPlace04, WORD wRegionID,
                  float x, float y, float z, DWORD dwFlag)
{
    float fMin = 8.0f;
    float fMax = 20.0f;
    m_WorldContext.m_dw0C = dwPlace04;
    m_WorldContext.m_wRegionID = wRegionID;
    m_WorldContext.m_fX = x;
    m_WorldContext.m_fY = y;
    m_WorldContext.m_fZ = z;
    m_WorldContext.m_dw08 = 0;
    if (m_pOwner && m_pOwner->IsMonster() == 1)
    {
        switch (m_pOwner->GetMonsterClass())
        {
        case 3:
        case 8:
            fMin = 10.0f;
            fMax = 30.0f;
            break;
        case 4:
            fMin = 10.0f;
            fMax = 40.0f;
            break;
        case 5:
            fMin = 20.0f;
            fMax = 100.0f;
            break;
        default:
            fMin = 8.0f;
            fMax = 20.0f;
            break;
        }
    }
    float fAngle = (float)((float)(rand() / 32767.0) * 6.283185482025146 + 0.0);
    float fRandom = (float)(rand() / 32767.0);
    float fDistance = fMin + (fMax - fMin) * fRandom;
    float fDX = (float)cos(fAngle) * fDistance;
    float fDZ = (float)sin(fAngle) * fDistance;
    SetID64(0);
    x = x + fDX;
    z = z + fDZ;

    if (m_pOwner)
    {
        if (m_pOwner->IsCOS() && !*(DWORD*)((BYTE*)m_pOwner + 0x1CD8))
            m_strDropper.assign("unknown pc", 10);
        else
            m_strDropper.assign(m_pOwner->GetCharName());
    }
    else
    {
        m_strDropper.assign("unknown", 7);
    }
    SetOwner(NULL);

    // The place is the stored one; the second place gets the offset position.
    GOBJ_PLACE place = *(GOBJ_PLACE*)&m_WorldContext.m_dw08;
    GOBJ_PLACE place2 = place;
    place2.dw00 = dwPlace00;
    place2.dw04 = dwPlace04;
    place2.wRegionID = wRegionID;
    place2.x = x;
    place2.y = y;
    place2.z = z;
    float fDir = (float)((float)(rand() / 32767.0) * 6.283185482025146 + 0.0);
    int nResult = EnterWorld(dwWorldRegion, place, place2, fDir, dwFlag);
    if (nResult)
        return nResult;

    place = *(GOBJ_PLACE*)&m_WorldContext.m_dw08;
    place2 = place;
    fDir = (float)((float)(rand() / 32767.0) * 6.283185482025146 + 0.0);
    return EnterWorld(dwWorldRegion, place, place2, fDir, dwFlag);
}

CGItem* CGItem::SplitStack(int nCount)
{
    BSAssertFail();
    return NULL;
}

int CGItem::DecStockCount(int nCount)
{
    BSAssertFail();
    return 1;
}

__int64 CGItem::GetSerial()
{
    return GetRecord()->Serial64;
}

void CGItem::SetSerial(__int64 nSerial)
{
    CInstanceItem* pRecord = GetRecord();
    m_nSerial = pRecord->Serial64;
    DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->Serial64, nSerial, 0);
}

void CGItem::SetOwner(CGObj* pOwner)
{
    m_pOwner = pOwner;
    if (pOwner)
        m_dwOwnerID = pOwner->m_dwGameID;
}

void CGItem::SetItemLock(int nValue)
{
    m_dwItemLock = nValue;
}

BOOL CGItem::IsRentItem()
{
    return GItem_GetRentType(this) != 0;
}

// The original tests slot 49 (CanTrade) first.
void CGItem::ReleasePickOwner()
{
    if (!CanTrade() || !m_dwPickOwnerJID)
        return;
    m_dwPickOwnerJID = 0;
    CMsg* pMsg = GameMsg_Alloc(0x304D);
    pMsg->WriteBytes(&m_dwGameID, 4);
    GObj_SendToRegion((CGObjChar*)this, pMsg);
}

BYTE CGItem::GetRarityFlags()
{
    BYTE byRarity = m_pRecord->m_pRefObj->Rarity;
    if (HasMagParam() == 1 && !(byRarity & 2))
        byRarity |= 1;
    return byRarity;
}

// ---------------------------------------------------------------------------------------------
// The item slot calls of the other parts

int GItem_HasMagParam(CGItem* pItem)
{
    return pItem->HasMagParam();
}

void* GItem_GetCharData(CGItem* pItem)
{
    return pItem->GetCharData();
}

WORD GItem_GetStockCount(CGItem* pItem)
{
    return (WORD)pItem->GetStockCount();
}

__int64 GItem_GetSerial(CGItem* pItem)
{
    return pItem->GetSerial();
}

void GItem_SetSerial(CGItem* pItem, __int64 nSerial)
{
    pItem->SetSerial(nSerial);
}

void GItem_SetOwner(CGItem* pItem, CGObjPC* pOwner)
{
    pItem->SetOwner(GObj_Cast(pOwner));
}

void GItem_SetItemLock(CGItem* pItem, int nValue)
{
    pItem->SetItemLock(nValue);
}

int GItem_IsRentItem(CGItem* pItem)
{
    return pItem->IsRentItem();
}

// ---------------------------------------------------------------------------------------------
// Stacks and rent

// Util_StrCompareLocale (0x426F30, pszA in edi, pszB in esi): 0 when the strings are equal.
static inline int Util_StrCompareLocale(const char* pszA, const char* pszB)
{
    int nLenB = lstrlenA(pszB);
    int nLenA = lstrlenA(pszA);
    return CompareStringA(0x400, 0, pszA, nLenA, pszB, nLenB) - 2;
}

BOOL GItem_GetMergeCount(CGItem* pDest, CGItem* pSrc, int* pnCount)
{
    *pnCount = 0;
    if (!pSrc || !pDest)
        return FALSE;
    if (pSrc->IsExpendables() != 1 || pDest->IsExpendables() != 1)
        return FALSE;
    if (pSrc->GetRefObjID() != pDest->GetRefObjID())
        return FALSE;
    if (pDest->GetStockCount() >= GItem_GetMaxStack(pDest))
        return FALSE;
    if (pSrc->IsSpecialty() &&
        Util_StrCompareLocale(pSrc->GetRecord()->CreaterName.c_str(),
                              pDest->GetRecord()->CreaterName.c_str()))
    {
        return FALSE;
    }
    WORD wTypeID;
    if (TypeID_Is3_3_13_15(pDest->GetTID(&wTypeID)) &&
        (((const BYTE*)pDest->m_pRecord->m_pRefObj)[0x340] & 2))
    {
        return FALSE;
    }
    int nSrcRent = GItem_GetRentType(pSrc);
    int nDestRent = GItem_GetRentType(pDest);
    if (nSrcRent != nDestRent || (nSrcRent & 2) ||
        (nSrcRent == 1 && !GItem_IsSameRent(pDest, pSrc)))
    {
        return FALSE;
    }
    int nSrcCount = pSrc->GetStockCount();
    int nDestCount = pDest->GetStockCount();
    int nCount = GItem_GetMaxStack(pDest) - nDestCount;
    *pnCount = nCount;
    if (nCount > nSrcCount)
        nCount = nSrcCount;
    *pnCount = nCount;
    return TRUE;
}

int GItem_GetRentType(CGItem* pItem)
{
    return InstanceItem_GetRentType(pItem->GetRecord());
}

BOOL GItem_IsSameRent(CGItem* pItem, CGItem* pOther)
{
    if (!pItem)
        return FALSE;
    return InstanceItem_IsSameRent(pOther->GetRecord(), pItem->GetRecord());
}

// sub_492680
int GItem_GetRentState(CGItem* pItem)
{
    return InstanceItem_845BA0(pItem->GetRecord());
}

BYTE GItem_AttachRentInfo(CGItem* pItem, CInstanceRentItemInfo* pRentInfo)
{
    return InstanceItem_AttachRentInfo(pItem->GetRecord(), pRentInfo);
}

WORD* TypeID_Make(WORD* pwOut, BYTE byTypeID1, WORD wTypeID4, BYTE byTypeID3, BYTE byBionic,
                  BYTE byTypeID2)
{
    DWORD dw = (byTypeID3 & 0xF) | ((DWORD)wTypeID4 << 4);
    dw = (dw << 2) | (byTypeID2 & 3);
    dw = (dw << 3) | (byTypeID1 & 7);
    dw = (dw << 1) | (byBionic & 1);
    *pwOut = (WORD)(dw << 1);
    return pwOut;
}

// ---------------------------------------------------------------------------------------------
// The magic parameters

static inline RefMagicOptTables& GameRef_GetMagicOpt()
{
    return reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_MagicOpt;
}

// The MagParamNum of the record; above 12 it is logged and asserted (and used).
static inline BYTE InstanceItem_GetMagParamNumChecked(CInstanceItem* pRecord)
{
    BYTE byNum = pRecord->MagParamNum;
    if (byNum > 12)
    {
        LogPrintf(0x2000001, "Item's MagParamNum(%d) is out of range", byNum);
        BSAssertFail();
    }
    return byNum;
}

mfunc_desc* GItem_GetMagParamAt(CGItem* pItem, int nIndex, WORD* pwID, WORD* pwHigh,
                                DWORD* pdwValue)
{
    if (nIndex < 0)
        return NULL;
    BYTE byNum = InstanceItem_GetMagParamNumChecked(pItem->GetRecord());
    if (nIndex >= byNum)
        return NULL;
    *pwID = 0;
    *pwHigh = 0;
    *pdwValue = 0;
    unsigned __int64 nParam = pItem->GetRecord()->MagParam[nIndex];
    *pdwValue = (DWORD)(nParam >> 32);
    *pwID = (WORD)nParam;
    *pwHigh = (WORD)((DWORD)nParam >> 16);
    return GameRef_GetMagicOpt().FindMagicOption(*pwID, NULL);
}

mfunc_desc* GItem_GetMagParamDesc(CGItem* pItem, int nIndex, WORD* pwHigh, DWORD* pdwValue,
                                  DWORD* pdwMLevel)
{
    if (nIndex < 0)
        return NULL;
    BYTE byNum = InstanceItem_GetMagParamNumChecked(pItem->GetRecord());
    if (nIndex >= byNum)
        return NULL;
    unsigned __int64 nParam = pItem->GetRecord()->MagParam[nIndex];
    *pdwValue = (DWORD)(nParam >> 32);
    *pwHigh = (WORD)((DWORD)nParam >> 16);
    return GameRef_GetMagicOpt().FindMagicOption((WORD)nParam, pdwMLevel);
}

int GItem_FindMagParam(CGItem* pItem, DWORD dwCode, WORD* pwHigh, DWORD* pdwValue,
                       mfunc_desc** ppDesc, WORD* pwID)
{
    for (int i = 0; ; ++i)
    {
        BYTE byNum = InstanceItem_GetMagParamNumChecked(pItem->GetRecord());
        if (i >= byNum)
        {
            *pwID = 0;
            *pwHigh = 0;
            *pdwValue = 0;
            return -1;
        }
        unsigned __int64 nParam = pItem->GetRecord()->MagParam[i];
        *pdwValue = (DWORD)(nParam >> 32);
        *pwID = (WORD)nParam;
        *pwHigh = (WORD)((DWORD)nParam >> 16);
        mfunc_desc* pDesc = GameRef_GetMagicOpt().FindMagicOption(*pwID, NULL);
        if (pDesc && pDesc->m_dwCode == dwCode)
        {
            if (ppDesc)
                *ppDesc = pDesc;
            return i;
        }
    }
}

RefMagicOptLevel* GItem_FindMagicOptLevel3(const std::string& strName)
{
    RefMagicOptGroupByName* pGroup = GameRef_GetMagicOpt().FindMagicOptByCodeName(strName);
    if (!pGroup)
    {
        BSAssertFail();
        LogPrintf(0x2000001, "Can't find Magic [%s] option from Ref Table!", strName.c_str());
        return NULL;
    }
    RefMagicOptLevel* pLevel = MagOptEachLevel_FindByID(pGroup, 3);
    if (!pLevel)
    {
        BSAssertFail();
        // BUG(GS-411): the level goes to the %s and the name to the %d of the format.
        LogPrintf(0x2000001, "Can't find [%s] Level [%d]  Item Magic Option!", (const char*)3,
                  strName.c_str());
        return NULL;
    }
    return pLevel;
}

BOOL __stdcall GItem_AddMagParam(CGItem* pItem, DWORD dwLow, DWORD dwHigh)
{
    if (!pItem->IsEquip())
        return FALSE;
    BYTE byNum = InstanceItem_GetMagParamNumChecked(pItem->GetRecord());
    if (byNum >= GItem_GetMagParamCapacity(pItem))
        return FALSE;
    CInstanceItem* pRecord = pItem->GetRecord();
    InstanceItem_SetMagParam(pRecord, byNum, ((__int64)dwHigh << 32) | dwLow);
    pRecord = pItem->GetRecord();
    DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->MagParamNum,
                       (BYTE)(pRecord->MagParamNum + 1), 5);
    return TRUE;
}

BOOL GItem_SetMagParam(int nIndex, CGItem* pItem, DWORD dwLow, DWORD dwHigh)
{
    if (!pItem->IsEquip() || nIndex < 0 || nIndex >= GItem_GetMagParamCapacity(pItem) ||
        nIndex >= GItem_GetMagParamNum(pItem))
    {
        return FALSE;
    }
    InstanceItem_SetMagParam(pItem->GetRecord(), nIndex, ((__int64)dwHigh << 32) | dwLow);
    return TRUE;
}

BOOL GItem_RemoveMagParam(int nIndex, CGItem* pItem)
{
    if (!pItem->IsEquip() || nIndex < 0 || nIndex >= GItem_GetMagParamCapacity(pItem) ||
        nIndex >= GItem_GetMagParamNum(pItem))
    {
        return FALSE;
    }
    int nNum = GItem_GetMagParamNum(pItem);
    for (int i = nIndex + 1; i < nNum; ++i)
    {
        CInstanceItem* pRecord = pItem->GetRecord();
        InstanceItem_SetMagParam(pRecord, i - 1, pRecord->MagParam[i]);
    }
    InstanceItem_SetMagParam(pItem->GetRecord(), nNum - 1, 0);
    CInstanceItem* pRecord = pItem->GetRecord();
    DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->MagParamNum,
                       (BYTE)(pRecord->MagParamNum - 1), 5);
    return TRUE;
}

BOOL GItem_IsCreatedBy(CGObjChar* pPC, CGItem* pItem)
{
    if (pItem->GetRecord()->CreaterName.size() == 0)
        return FALSE;
    const char* pszCreator = pItem->GetRecord()->CreaterName.c_str();
    const char* pszName = pItem->IsSpecialty() ? GObj_Cast(pPC)->GetNickName()
                                               : GObj_Cast(pPC)->GetCharName();
    int nNameLen = lstrlenA(pszName);
    int nCreatorLen = lstrlenA(pszCreator);
    return CompareStringA(0x400, 0, pszCreator, nCreatorLen, pszName, nNameLen) == 2;
}

BYTE __stdcall GItem_GetMagParamCapacity(CGItem* pItem)
{
    if (!pItem->IsEquip())
        return 0;
    CInstanceItem* pRecord = pItem->GetRecord();
    BYTE byNum = pRecord->MagParamNum;
    BYTE byMax = static_cast<RefObjItem*>(pRecord->m_pRefObj)->MaxMagicOptCount;
    if (byNum > 12)
    {
        LogPrintf(0x2000001, "Item's MagParamNum(%d) is out of range", byNum);
        BSAssertFail();
    }
    BYTE byExtra = 0;
    for (int i = 0; i < byNum; ++i)
    {
        WORD wID = (WORD)pItem->GetRecord()->MagParam[i];
        DWORD dwMLevel;
        mfunc_desc* pDesc = GameRef_GetMagicOpt().FindMagicOption(wID, &dwMLevel);
        if (!pDesc)
        {
            LogPrintf(0x2000001, "Magopt ID = %d is not exist!!", wID);
            BSAssertFail();
        }
        else if (pDesc->m_dwCode == 0x64757261 /* 'dura' */ ||
                 pDesc->m_dwCode == 0x6E726570 /* 'nrep' */)
        {
            ++byExtra;
        }
    }
    BYTE byCapacity = (BYTE)(byMax + byExtra);
    if (byCapacity >= 12)
        byCapacity = 12;
    return byCapacity;
}

// The new parameter keeps only the ID of the low DWORD (the high WORD of it is dropped).
void GItem_UseRepairCount(CGItem* pItem)
{
    WORD wID = 0;
    DWORD dwValue = 0;
    WORD wHigh;
    mfunc_desc* pDesc;
    int nIndex = GItem_FindMagParam(pItem, 0x726570 /* 'rep' */, &wHigh, &dwValue, &pDesc, &wID);
    if (nIndex == -1 || dwValue <= 1)
        return;
    GItem_SetMagParam(nIndex, pItem, wID, dwValue - 1);
    static_cast<CGItemEquip*>(pItem)->UpdateStats(0);
    std::string strQuery;
    pItem->GetRecord()->BuildUpdate(strQuery, -1);                      // sub_9742D0
    if (strQuery.size())
        AQ_BrutalQuery::Post(strQuery);
    CGObj* pOwner = pItem->m_pOwner;
    if (pOwner)
    {
        CPCInventory* pInventory = GObjPC_GetInventory((CGObjPC*)pOwner);
        BYTE bySlot = GStorage_FindItemSlotFrom((CGStorage*)pInventory, pItem, 0);
        if (bySlot == 0xFF)
            BSAssertFail();
        GObjPC_SendItemChange(pInventory, pOwner, bySlot, 0x20, 0, 0);
    }
}

BOOL __stdcall GItem_CheckReqLevel(CGItem* pItem, CGObjChar* pChar, WORD* pwError)
{
    *pwError = 2;
    if (!pChar)
        return FALSE;
    if (!pItem->IsItem())
        return FALSE;
    DWORD dwRequired = 0;
    DWORD dwMet = 0;
    int nNone = 0;
    for (int i = 0; i < 4; ++i)
    {
        int nType = pItem->m_pRecord->m_pRefObj->ReqLevel[i].Type;
        if (nType == -1)
        {
            ++nNone;
            continue;
        }
        const RefObjReqLevel& req = pItem->m_pRecord->m_pRefObj->ReqLevel[i];
        BYTE byLevel = req.Type >= 0 ? req.Level : 0;
        if (nType > 16)
        {
            if (nType >= 0x201 && nType <= 0x206)
            {
                dwRequired |= 2;
                if (byLevel <= pChar->m_SkillBlock.GetMasteryLevel(nType))
                    dwMet |= 2;
                continue;
            }
            if (nType == 0x301)
            {
                dwRequired |= 4;
                if (byLevel > GObjPC_GetField1C58(pChar))
                {
                    *pwError = 0x18F7;
                    return FALSE;
                }
                dwMet |= 4;
                continue;
            }
        }
        else if (nType == 16 || (nType >= 2 && nType <= 4))
        {
            continue;
        }
        else if (nType == 1)
        {
            dwRequired |= 1;
            if (byLevel <= GObj_Cast(pChar)->GetLevel())
                dwMet |= 1;
            continue;
        }
        LogPrintf(0x2000001,
                  "This Mastery Type is not exist! (DEC:%d)(Hex:%x), Item's RefObjID(%d)", nType,
                  nType, pItem->GetRefObjID());
        BSAssertFail();
        return FALSE;
    }
    if (nNone == 4)
        return TRUE;
    for (int nBit = 0; nBit < 3; ++nBit)
    {
        if (((dwRequired >> nBit) & 1) && !((dwMet >> nBit) & 1))
        {
            *pwError = 0x186C;
            return FALSE;
        }
    }
    return TRUE;
}

// sub_490390
BOOL GItem_IsVisibleEquip(CGItem* pItem)
{
    if (!pItem->IsEquip())
        return FALSE;
    if (pItem->IsAvatarItem() == 1 || pItem->IsDevilSpirit() == 1)
        return TRUE;
    int n = GItem_GetEquipSlot(pItem);
    return n < 9 && n != -1;
}

// ---------------------------------------------------------------------------------------------
// The binding options

CInstanceItem::BindingOptionList* GItem_FindBindingOptions(CGItem* pItem, BYTE byType)
{
    return InstanceItem_FindBindingOptions(pItem->GetRecord(), byType);
}

CInstanceBindingOptionWithItem* GItem_GetBindOption(CGItem* pItem, BYTE bySlot)
{
    CInstanceBindingOptionWithItem* pOption =
        InstanceItem_FindBindingOption(pItem->GetRecord(), bySlot);
    if (pOption)
        return pOption;
    LogPrintf(0x1000000,
              "##Invalid arguments used!![ItemDBID:%I64d][OptType:%d][idx:%d]## %s %s %d",
              pItem->GetID64(), 1, bySlot,
              "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GItem.cpp",
              "CGItem::GetBindOption", 2105);
    return NULL;
}

void GItem_AddBindingOption(CGItem* pItem, BYTE byType, CInstanceBindingOptionWithItem* pOption)
{
    pItem->GetRecord()->AddBindingOption(byType, pOption);
}

// sub_4925D0: the size of the type 1 list (the sockets).
DWORD GItem_GetBindingOption1(CGItem* pItem)
{
    CInstanceItem::BindingOptionList* pList =
        InstanceItem_FindBindingOptions(pItem->GetRecord(), 1);
    if (!pList)
        return 0;
    return (DWORD)pList->size();
}

BYTE GItem_GetSocketState(CGItem* pItem, BYTE bySlot)
{
    CInstanceItem::BindingOptionList* pList =
        InstanceItem_FindBindingOptions(pItem->GetRecord(), 1);
    if (!pList)
        return 0;
    CInstanceItem::BindingOptionList::iterator it = pList->begin();
    while (it != pList->end() && (*it)->nSlot != bySlot)
        ++it;
    if (it == pList->end())
        return 0;
    return (BYTE)(((*it)->nOptID != 0) + 1);
}

// ---------------------------------------------------------------------------------------------
// The rent period of an item (CInstanceRentItemInfo, ServerCommon/InstanceRecords.h)

namespace
{

// The CDateTime of a record time (the year sign-extended, the rest unsigned).
CDateTime RentTime_ToDateTime(const TIMESTAMP_STRUCT& ts)
{
    return CDateTime((short)ts.year, (WORD)ts.month, (WORD)ts.day, (WORD)ts.hour,
                     (WORD)ts.minute, (WORD)ts.second);
}

} // namespace

// sub_85F9B0
int CInstanceRentItemInfo::CheckPeriod()
{
    CDateTime now = CDateTime::GetCurrent();
    short nYear = (short)now.GetYear();
    WORD wMonth = (WORD)now.GetMonth();
    WORD wDay = (WORD)now.GetDay();
    WORD wHour = (WORD)now.GetHour();
    WORD wMinute = (WORD)now.GetMinute();
    WORD wSecond = (WORD)now.GetSecond();

    // Without rent type bit 0 the binary returns an uninitialised stack value when bit 1 is
    // clear too; 0 here.
    int nResult = 0;
    if ((BYTE)nRentType & 1)
    {
        CDateTime timeBegin = RentTime_ToDateTime(PeriodBeginTime);
        CDateTime timeNow(nYear, wMonth, wDay, wHour, wMinute, wSecond);
        if ((timeNow - timeBegin).m_lSpan < 0)
            return 0;
        CDateTime timeEnd = RentTime_ToDateTime(PeriodEndTime);
        CDateTime timeNow2(nYear, wMonth, wDay, wHour, wMinute, wSecond);
        if ((timeNow2 - timeEnd).m_lSpan >= 0)
            return 2;
        nResult = 1;
    }
    if ((BYTE)nRentType & 2)
    {
        CDateTime timeMeter = RentTime_ToDateTime(MeterRateTime);
        CDateTime timeNow(nYear, wMonth, wDay, wHour, wMinute, wSecond);
        return ((timeNow - timeMeter).m_lSpan >= 0) + 1;
    }
    return nResult;
}
