#include "SR_GameServer/GObjPC.h"

#include <string>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefDataShop.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/GObjPoolT.h"
#include "SR_GameServer/OpenMarketAgent.h"

BS_IMPLEMENT_RUNTIME_CLASS(CGObjPC, NULL, NULL, &CGObjChar::classCGObjChar)

// The pool of the players (0xCD3A20). Its dynamic initializer, AllocItemBlock (sub_4F6530) and
// the other template members are those of BSLib/ChunkAllocator.h.
CChunkAllocatorST<CGObjPC> CGObjPC::s_Pool(NULL, 0, 500, "CGObjPC");

namespace
{

// The record of a player.
inline CInstancePC* PCRecord(CInstanceObj* pRecord)
{
    return (CInstancePC*)pRecord;
}

// The value slot 29 of the service of sub_4DD620 is compared with.
const int SERVICE_KIND10_VALUE = 0x706874;

} // namespace

// ---------------------------------------------------------------------------------------------
// CGObjPC

// CGObjPC::ctor (0x4DE300): the members in offset order (their constructors), the bytes of the
// state block (+0x0F is 4), the chat limiter, the transform, the place +0x2284 (+0x228E is not
// set) and the state block as the life state of CGObj (+0x30).
CGObjPC::CGObjPC()
{
    memset(m_StateBlock.ab00, 0, sizeof(m_StateBlock.ab00));
    m_StateBlock.dw08 = 0;
    m_StateBlock.ab0C[0] = 0;
    m_StateBlock.ab0C[1] = 0;
    m_StateBlock.ab0C[2] = 0;
    m_StateBlock.ab0C[3] = 4;
    m_StateBlock.ab0C[4] = 0;
    m_StateBlock.ab0C[5] = 0;
    m_StateBlock.ab0C[6] = 0;
    m_StateBlock.ab0C[7] = 0;
    m_StateBlock.ab0C[8] = 0;

    m_ChatLimiter.by00 = 0;
    for (int i = 0; i < 2; ++i)
    {
        (&m_ChatLimiter.dwFirstShort)[i] = 0;
        (&m_ChatLimiter.byShortCount)[i] = 0;
    }
    m_ChatLimiter.dwBlockedUntil = 0;

    m_adw2188[0] = 0;
    m_adw2188[1] = 0;
    m_adw2188[2] = 0;

    m_Transform.fWalkSpeed = 0.0f;
    m_Transform.fRunSpeed = 0.0f;
    m_Transform.pRefObj = NULL;
    m_Transform.bFixedSpeed = 0;
    m_Transform.by05 = 0;
    for (int i = 0; i < 9; ++i)
        m_Transform.adwItem[i] = 0;

    m_fDropRate = 0.0f;
    m_Place2284.z = 0.0f;
    m_Place2284.dw00 = 0;
    m_Place2284.y = 0.0f;
    m_Place2284.dw04 = 0;
    m_Place2284.wRegionID = 0;
    m_Place2284.x = 0.0f;

    m_pLifeState = (BYTE*)&m_StateBlock;
}

// sub_4DDCC0 (slot 224, the same code in the vftables of the COS classes): CharID of the
// record (the DWORD +0x20), zero-extended.
__int64 CGObjPC::GetID64()
{
    return (unsigned int)PCRecord(m_pRecord)->CharID;
}

// CGObjPC::vf60 (0x4DDC50): NickName16 of the record.
const char* CGObjPC::GetNickName()
{
    return PCRecord(m_pRecord)->NickName16.c_str();
}

// CGObjPC::vf71 / vf72 (0x4DDC80 / 0x4DDC90): bytes 0x0F / 0x10 of the state block.
BYTE CGObjPC::GetJobState()
{
    return m_pLifeState[0x0F];
}

BYTE CGObjPC::GetTeleportState()
{
    return m_pLifeState[0x10];
}

// CGObjPC::vf143 .. vf145 (0x4DDD10 .. 0x4DDD30): the blocked operations (+0x217C). 143 / 144
// return what they leave in eax: the flag / its complement.
BOOL CGObjPC::QB_ForceBlockOperation(DWORD dwArg1)
{
    m_dw217C |= dwArg1;
    return dwArg1;
}

BOOL CGObjPC::QB_ReleaseBlockedJob(DWORD dwArg1)
{
    m_dw217C &= ~dwArg1;
    return ~dwArg1;
}

int CGObjPC::QB_IsBlocked(DWORD dwFlag)
{
    return (m_dw217C & dwFlag) != 0;
}

// CGObjPC::vf189 (0x4DDC70): sub_4FD760 on the COS manager.
int CGObjPC::IHaveMercenary()
{
    return m_COSManager.HasMercenary();
}

// CGObjPC::vf205 (0x4DDD00): RemainSkillPoint of the record.
int CGObjPC::GetRemainSkillPoint()
{
    return PCRecord(m_pRecord)->RemainSkillPoint;
}

// CGObjPC::vf213 (0x4DE2A0): back to s_Pool.
void CGObjPC::FreeToPool(CGObj** ppObj)
{
    GObjPool_Delete(s_Pool, ppObj, "CGObjPC");
}

// CGObjPC::vf321 (0x4DDCD0): byte 0x0C of the state block is 2 or 1.
int CGObjPC::vf321()
{
    BYTE by = m_pLifeState[0x0C];
    return by == 2 || by == 1;
}

// CGObjPC::vf336 (0x4DDCA0): a ridden object (+0x1D18) and byte 0x0E of the state block 1.
int CGObjPC::IsRiding()
{
    if (*(DWORD*)((BYTE*)this + 0x1D18) == 0)
        return 0;
    return m_pLifeState[0x0E] == 1 ? 1 : 0;
}

// CGObjPC::vf351 (0x4DDCF0): GStorage_ItemExists of the inventory from slot 13 (the slots
// after the equipment).
BOOL CGObjPC::InventoryHasItem()
{
    return GStorage_ItemExists(&m_Inventory, 13);
}

// CGObjPC::vf374 (0x4DDD50): the timed job manager (GOBJ_SERVICE_SET of OpenMarket.h).
int CGObjPC::vf374()
{
    return (int)&m_TimedJobMgr;
}

// CGObjPC::vf375 (0x4DDBA0): the COS with the ID (+0x0C of its entry), 0 without one.
int CGObjPC::vf375(DWORD dwArg1)
{
    BYTE* pEntry = (BYTE*)m_COSManager.FindDataByCOSID(dwArg1);
    if (!pEntry)
        return 0;
    return *(int*)(pEntry + 0x0C);
}

// sub_4DE260 (the factory's TypeID 1-1): a player from the pool, reset and in use.
CGObj* GObjPool_NewPC()
{
    return GObjPool_New(CGObjPC::s_Pool);
}

// ---------------------------------------------------------------------------------------------
// The blocks of CGObjPC

// sub_4DD8F0: the entries, then Reset.
PC_MAKESTUFF_STATE::PC_MAKESTUFF_STATE()
{
    for (int i = 0; i < 5; ++i)
    {
        aEntry[i].dwSlot = 0xFF;
        aEntry[i].dw4 = 0;
        aEntry[i].dw8 = 0;
    }
    Reset();
}

// sub_4DE6A0: only the two vectors are freed (the elements of the first stay).
PC_MAKESTUFF_STATE::~PC_MAKESTUFF_STATE()
{
}

void PC_MAKESTUFF_STATE::Reset()
{
    by00 = 0;
    by01 = 0;
    dw02 = 0;
    dw06 = 0;
    dw0A = 0;
    dw0E = 0;
    for (std::vector<PC_MAKESTUFF_ENTRY*>::iterator it = vecOwned.begin(); it != vecOwned.end(); ++it)
    {
        if (*it)
            ::operator delete(*it);
    }
    vecOwned.clear();
    vec22.clear();
    for (int i = 0; i < 5; ++i)
    {
        aEntry[i].dwSlot = 0xFF;
        aEntry[i].dw4 = 0;
        aEntry[i].dw8 = 0;
    }
}

// sub_4DDAE0: refused while the block lasts; the fourth message within 4 s or the sixth within
// 10 s blocks the chat for 10 s (and refuses that message). Both counters start their window
// at their first message.
BYTE PC_CHAT_LIMITER::Check()
{
    DWORD dwNow = GetTickCount();
    if (dwBlockedUntil >= GetTickCount())
        return 0;

    BYTE byShort = ++byShortCount;
    BYTE byLong = ++byLongCount;
    if (byShort == 1)
        dwFirstShort = dwNow;
    if (byLong == 1)
        dwFirstLong = dwNow;

    if (byShort == 4)
    {
        if (dwNow - dwFirstShort <= 4000)
        {
            dwBlockedUntil = dwNow + 10000;
            byShortCount = 0;
            byLongCount = 0;
            return 0;
        }
        byShortCount = 0;
        dwFirstShort = dwNow;
    }
    if (byLong >= 6)
    {
        if (dwNow - dwFirstLong <= 10000)
        {
            dwBlockedUntil = dwNow + 10000;
            byShortCount = 0;
            byLongCount = 0;
            return 0;
        }
        dwFirstLong = dwNow;
        byLongCount = 0;
    }
    return 1;
}

// ---------------------------------------------------------------------------------------------
// Helpers of the CGObjPC parts

BOOL TypeID_Is1_2_3_8(const WORD* pwTypeID)
{
    return RefTypeID_Is(*pwTypeID, 1, 1, 2, 3, 8);
}

BOOL Map20_HasLowerBound(void* pObj, DWORD dwKey)
{
    std::map<DWORD, void*>& map = *(std::map<DWORD, void*>*)((BYTE*)pObj + 0x20);
    return map.lower_bound(dwKey) != map.end();
}

GOBJ_SERVICE_ENTRY* GObjServiceSet_FindKind10Entry(GOBJ_SERVICE_SET* pSet)
{
    for (std::set<GOBJ_SERVICE_ENTRY*>::iterator it = pSet->setEntry.begin();
         it != pSet->setEntry.end(); ++it)
    {
        GOBJ_SERVICE_ENTRY* pEntry = *it;
        if (GServiceItem_GetKind(pEntry->pItem) == 10 &&
            GServiceItem_Slot29(pEntry->pItem) == SERVICE_KIND10_VALUE)
            return pEntry;
    }
    return NULL;
}

// The count byte is written as 0 and patched at its position (the low WORD of the write
// position) after the items.
void PCTransform_Write(CByteStream* pStream, const PC_TRANSFORM* pTransform)
{
    pStream->Write<DWORD>(pTransform->pRefObj->ID);
    WORD wTypeID = pTransform->pRefObj->TypeID;
    if (!(wTypeID & 2) || (wTypeID & 0x1C) != 4 || (wTypeID & 0x60) != 0x20)
        return;

    pStream->Write<BYTE>(pTransform->by05);
    WORD wCountPos = (WORD)pStream->m_nWritePos;
    BYTE byCount = 0;
    pStream->Write<BYTE>(0);
    for (int i = 0; i < 9; ++i)
    {
        DWORD dwItem = pTransform->adwItem[i];
        if (dwItem)
        {
            pStream->Write<DWORD>(dwItem);
            ++byCount;
        }
    }
    pStream->m_pBuffer[wCountPos] = byCount;
}

const char* GItem_GetRefParamDesc(int nIndex, CGObj* pItem)
{
    if (nIndex >= RefObjItem::PARAM_COUNT)
        return NULL;
    RefObjItem* pRef = (RefObjItem*)pItem->m_pRecord->m_pRefObj;
    if (!pRef)
        return NULL;
    return pRef->Params[nIndex].Desc.c_str();
}

void GObj_PassTextToRecord(const char* pszText, CGObj* pObj)
{
    Record_Sub4F9980(pObj->m_pRecord, std::string(pszText));
}

int Vector3C_Size(const void* pObj)
{
    const DWORD* pFirst = *(DWORD* const*)((const BYTE*)pObj + 0x40);
    if (!pFirst)
        return 0;
    const DWORD* pLast = *(DWORD* const*)((const BYTE*)pObj + 0x44);
    return (int)(pLast - pFirst);
}

void* Map14_GetAtLowerBound(void* pObj, DWORD dwKey)
{
    if (!dwKey)
        return NULL;
    std::map<DWORD, void*>& map = *(std::map<DWORD, void*>*)((BYTE*)pObj + 0x14);
    // STL_tree_LowerBound_3 (0x5A2090) checks the key: a find.
    std::map<DWORD, void*>::iterator it = map.find(dwKey);
    if (it == map.end())
        return NULL;
    return it->second;
}

void Game_AddPCName2(const char* pszName, CGame* pGame, CGObjPC* pPC)
{
    GamePCNameMap::iterator it = pGame->m_mapPCByName2.find(std::string(pszName));
    if (it == pGame->m_mapPCByName2.end())
        pGame->m_mapPCByName2.insert(GamePCNameMap::value_type(std::string(pszName), pPC));
}

void Game_RemovePCName2(const char* pszName, CGame* pGame)
{
    GamePCNameMap::iterator it = pGame->m_mapPCByName2.find(std::string(pszName));
    if (it != pGame->m_mapPCByName2.end())
        pGame->m_mapPCByName2.erase(it);
}

unsigned __int64 PackBytes3Dword(const BYTE* pData)
{
    unsigned __int64 n = *(const DWORD*)(pData + 4);
    n = (n << 8) | pData[2];
    n = (n << 8) | pData[1];
    return (n << 8) | pData[0];
}

BOOL ShopGoods_IsSingleScrap(const void* pGoods)
{
    const RefPackageItem* pPackage = *(RefPackageItem* const*)((const BYTE*)pGoods + 4);
    return pPackage->m_vecAssignedScrapOfPackageItems.size() == 1;
}

// 0x616E50
CGItem* ShopGoods_GetFirstItem(const void* pGoods)
{
    const std::vector<CGItem*>& vecItem =
        *(const std::vector<CGItem*>*)((const BYTE*)pGoods + 0x2C);
    if (vecItem.empty())
        return NULL;
    return vecItem.at(0);
}

void ShopStock_SetQuantity(short nQuantity, void* pStock)
{
    CInstanceShopItemStockQuantity* pRecord =
        *(CInstanceShopItemStockQuantity**)((BYTE*)pStock + 0x18);
    if (!pRecord)
        return;
    DBRecord_SetColumn(pRecord, CInstanceShopItemStockQuantity::s_TableInfo,
                       pRecord->StockQuantity, nQuantity, 2);
    pRecord->m_qwDirty = 0;
}

// sub_865D50
void ShopStock_ReduceQuantity(void* pStock, BYTE byCount)
{
    CInstanceShopItemStockQuantity* pRecord =
        *(CInstanceShopItemStockQuantity**)((BYTE*)pStock + 0x18);
    WORD wQuantity = pRecord ? pRecord->StockQuantity : 0;
    if (wQuantity <= byCount)
        ShopStock_SetQuantity(0, pStock);
    else if (pRecord)
        ShopStock_SetQuantity((short)(pRecord->StockQuantity - byCount), pStock);
    else
        ShopStock_SetQuantity((short)-byCount, pStock);
}

BYTE ShopGoods_ClampBuyCount(short nCount, const void* pGoods)
{
    const RefPackageItem* pPackage = *(RefPackageItem* const*)((const BYTE*)pGoods + 4);
    const std::vector<RefScrapOfPackageItem*>& vec = pPackage->m_vecAssignedScrapOfPackageItems;
    if (vec.size() == 1)
    {
        if (vec.empty())
            BSAssertFail();
        WORD wTypeID = vec.at(0)->m_pRefObjItem->TypeID;
        if (!(wTypeID & 2) && (wTypeID & 0x1C) == 0x0C && (wTypeID & 0x60) == 0x60 &&
            vec.at(0)->m_dwData == 0)
            return 1;
    }
    if (nCount < 1)
        return 1;
    if (nCount >= 5)
        return 5;
    return (BYTE)nCount;
}

// ---------------------------------------------------------------------------------------------
// The storage operation request (sub_4D8BF0)

namespace
{

// The fields a storage operation request carries after the operation byte, in read order.
enum STORAGE_REQUEST_FIELD
{
    SRF_END,
    SRF_BY02,       // BYTE  +02 m_by02
    SRF_BY03,       // BYTE  +03 m_bySrcSlot
    SRF_BY04,       // BYTE  +04 m_bySlot
    SRF_W06,        // WORD  +06 m_wCount
    SRF_DW0C,       // DWORD +0C m_dw0C
    SRF_DW30,       // DWORD +30 m_dw30
    SRF_DW34,       // DWORD +34 m_dwOwnerID
    SRF_DW44,       // DWORD +44 m_adwParam[3]
    SRF_DW118,      // DWORD +118 m_dw118
    SRF_GOLD,       // __int64: the gold price (currency 0)
    SRF_SHOP,       // operation 0x18: WORD +12, BYTE +14, +02, +03, the string +11C, WORD +06,
                    // __int64 (the price of currency 4), DWORD +0C
    SRF_INVALID     // BSAssertFail (cases 25, 37, 38 and every operation above 43)
};

const int STORAGE_REQUEST_OPERATION_COUNT = 44;
const int STORAGE_REQUEST_MAX_FIELDS = 6;

// The switch of sub_4D8BF0 (44 cases, byte_4D9000 / jpt_4D8C36) as a table, one row per
// operation; the shared tails of the asm give each row the read order below.
const BYTE s_abyStorageRequestFields[STORAGE_REQUEST_OPERATION_COUNT]
                                    [STORAGE_REQUEST_MAX_FIELDS] =
{
    { SRF_BY03, SRF_BY04, SRF_W06, SRF_END },                       // 0x00
    { SRF_BY03, SRF_BY04, SRF_W06, SRF_DW0C, SRF_END },             // 0x01
    { SRF_BY03, SRF_BY04, SRF_DW0C, SRF_END },                      // 0x02
    { SRF_BY03, SRF_BY04, SRF_DW0C, SRF_END },                      // 0x03
    { SRF_BY03, SRF_END },                                          // 0x04
    { SRF_BY03, SRF_END },                                          // 0x05
    { SRF_DW0C, SRF_END },                                          // 0x06
    { SRF_BY03, SRF_END },                                          // 0x07
    { SRF_BY02, SRF_BY03, SRF_W06, SRF_DW0C, SRF_END },             // 0x08
    { SRF_BY03, SRF_W06, SRF_DW0C, SRF_END },                       // 0x09
    { SRF_GOLD, SRF_END },                                          // 0x0A
    { SRF_GOLD, SRF_END },                                          // 0x0B
    { SRF_GOLD, SRF_END },                                          // 0x0C
    { SRF_GOLD, SRF_END },                                          // 0x0D
    { SRF_BY04, SRF_END },                                          // 0x0E
    { SRF_BY03, SRF_END },                                          // 0x0F
    { SRF_DW30, SRF_BY03, SRF_BY04, SRF_W06, SRF_END },             // 0x10
    { SRF_DW30, SRF_DW0C, SRF_END },                                // 0x11
    { SRF_DW30, SRF_BY03, SRF_END },                                // 0x12
    { SRF_DW30, SRF_BY02, SRF_BY03, SRF_W06, SRF_DW0C, SRF_END },   // 0x13
    { SRF_DW30, SRF_BY03, SRF_W06, SRF_DW0C, SRF_END },             // 0x14
    { SRF_BY04, SRF_END },                                          // 0x15
    { SRF_BY03, SRF_END },                                          // 0x16
    { SRF_DW118, SRF_BY03, SRF_END },                               // 0x17
    { SRF_SHOP, SRF_END },                                          // 0x18
    { SRF_INVALID, SRF_END },                                       // 0x19
    { SRF_DW0C, SRF_BY03, SRF_BY04, SRF_END },                      // 0x1A
    { SRF_DW0C, SRF_BY03, SRF_BY04, SRF_END },                      // 0x1B
    { SRF_DW34, SRF_DW0C, SRF_END },                                // 0x1C
    { SRF_BY03, SRF_BY04, SRF_W06, SRF_DW0C, SRF_END },             // 0x1D
    { SRF_BY03, SRF_BY04, SRF_DW0C, SRF_END },                      // 0x1E
    { SRF_BY03, SRF_BY04, SRF_DW0C, SRF_END },                      // 0x1F
    { SRF_GOLD, SRF_END },                                          // 0x20
    { SRF_GOLD, SRF_END },                                          // 0x21
    { SRF_END },                                                    // 0x22
    { SRF_BY03, SRF_BY04, SRF_END },                                // 0x23
    { SRF_BY03, SRF_BY04, SRF_END },                                // 0x24
    { SRF_INVALID, SRF_END },                                       // 0x25
    { SRF_INVALID, SRF_END },                                       // 0x26
    { SRF_BY03, SRF_BY04, SRF_W06, SRF_END },                       // 0x27
    { SRF_DW44, SRF_BY03, SRF_BY04, SRF_W06, SRF_END },             // 0x28
    { SRF_END },                                                    // 0x29
    { SRF_BY04, SRF_END },                                          // 0x2A
    { SRF_BY02, SRF_BY03, SRF_W06, SRF_DW0C, SRF_END },             // 0x2B
};

// The gold limits of a request: operations 0x0A and 0x18 / the others.
const __int64 STORAGE_REQUEST_GOLD_LIMIT_SMALL = 100000000;
const __int64 STORAGE_REQUEST_GOLD_LIMIT = 1000000000;

// RefPrice_SetCost (0x49F5B0, ServerCommon/RefDataShop.cpp) inlined on the price block +0x88 of
// the update (StorageUpdate_GetPrice; the currency is a constant, so its two range asserts are
// gone): a second silk price is asserted and nothing is set.
void StorageRequest_SetCost(STORAGE_UPDATE* pUpdate, int nCurrency, __int64 nCost)
{
    if (nCost >= 0x7FFFFFFFFFFFFFFFi64)
        BSAssertFail();
    if (RefPrice_GetCurrencyTypeTable()[nCurrency] == 3 &&
        RefPrice_GetSilkCost(*(const RefPrice*)&pUpdate->m_List))
    {
        BSAssertFail();
        return;
    }
    pUpdate->m_List.nCount |= 1 << nCurrency;
    pUpdate->m_List.anValue[nCurrency] = nCost;
}

} // namespace

void Msg_ReadStorageUpdate(CMsg* pMsg, STORAGE_UPDATE* pUpdate)
{
    *pMsg >> pUpdate->m_byOperation;

    BYTE byOperation = pUpdate->m_byOperation;
    if (byOperation >= STORAGE_REQUEST_OPERATION_COUNT)
    {
        BSAssertFail();                                 // default case
    }
    else
    {
        for (const BYTE* pField = s_abyStorageRequestFields[byOperation]; *pField != SRF_END;
             ++pField)
        {
            switch (*pField)
            {
            case SRF_BY02:  *pMsg >> pUpdate->m_by02; break;
            case SRF_BY03:  *pMsg >> pUpdate->m_bySrcSlot; break;
            case SRF_BY04:  *pMsg >> pUpdate->m_bySlot; break;
            case SRF_W06:   *pMsg >> pUpdate->m_wCount; break;
            case SRF_DW0C:  *pMsg >> pUpdate->m_dw0C; break;
            case SRF_DW30:  *pMsg >> pUpdate->m_dw30; break;
            case SRF_DW34:  *pMsg >> pUpdate->m_dwOwnerID; break;
            case SRF_DW44:  *pMsg >> pUpdate->m_adwParam[3]; break;
            case SRF_DW118: *pMsg >> pUpdate->m_dw118; break;
            case SRF_GOLD:
                {
                    __int64 nGold;
                    *pMsg >> nGold;                     // CMsg_ReadQword_Either
                    StorageRequest_SetCost(pUpdate, 0, nGold);
                }
                break;
            case SRF_SHOP:
                {
                    __int64 nPrice;
                    *pMsg >> pUpdate->m_w12;
                    *pMsg >> pUpdate->m_by14;
                    *pMsg >> pUpdate->m_by02;
                    *pMsg >> pUpdate->m_bySrcSlot;
                    *pMsg >> pUpdate->m_str11C;
                    *pMsg >> pUpdate->m_wCount;
                    *pMsg >> nPrice;                    // CMsg_ReadQword_Either
                    *pMsg >> pUpdate->m_dw0C;
                    StorageRequest_SetCost(pUpdate, 4, nPrice);
                }
                break;
            default:
                BSAssertFail();                         // SRF_INVALID: the default case
                break;
            }
        }
    }

    // Every operation (the asserted ones too): the gold amount (+0x90) clamped and set again.
    __int64 nLimit = (byOperation == 0x0A || byOperation == 0x18)
                   ? STORAGE_REQUEST_GOLD_LIMIT_SMALL : STORAGE_REQUEST_GOLD_LIMIT;
    __int64 nGold = pUpdate->m_List.anValue[0];
    if (nGold < 0)
        nGold = 0;
    else if (nGold >= nLimit)
        nGold = nLimit;
    StorageRequest_SetCost(pUpdate, 0, nGold);
}
