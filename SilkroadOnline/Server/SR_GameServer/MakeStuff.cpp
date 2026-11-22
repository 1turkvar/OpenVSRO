#include "SR_GameServer/MakeStuff.h"

#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataMisc.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/AlchemyMeritOp.h"
#include "SR_GameServer/Enchant_Reinforce.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/InventoryOp.h"
#include "SR_GameServer/LogBuilder.h"

// Provided by GS123: sub_7242E0 (index in eax, table in esi): the reference item drawn from the
// nIndex-th list of the table (CGameReferenceData +0x7B0 / +0x77C, lists of 28 bytes); NULL for
// an index out of the table or an empty list.
const RefObjItem* const* GameRefData_PickAlchemyItem(int nIndex, void* pTable);
// Provided by GS107: sub_6BF4D0 (reference data in eax, grade in edx): the grade entry of the
// sorted vector +0xAC8 (std::string at +10 the grade item's code name), NULL without one.
const BYTE* GameRefData_FindGradeItem(CGameReferenceData* pRef, const ITEM_GRADE_INFO* pInfo);

namespace
{

const WORD MSG_MAKESTUFF_ACK        = 0xB155;
const WORD MSG_RESOLVE_EQUIP_ACK    = 0xB157;
// The error answer of a failed tick step (sub_50A460).
const WORD MSG_MAKESTUFF_STEP_ERR   = 0x3156;

// The character state of a running make-stuff job (slot 171).
const DWORD CHAR_STATE_MAKESTUFF    = 15;

// The _LogItem operations.
const BYTE LOG_ITEM_COMPOUND        = 0x88;
const BYTE LOG_ITEM_RESOLVE_EQUIP   = 0x89;
const BYTE LOG_ITEM_RESOLVE         = 0x8A;

// The magic parameter codes that keep an equipment from being resolved.
const DWORD MAGPARAM_CODE_NREP      = 0x6E726570;
const DWORD MAGPARAM_CODE_REP       = 0x726570;

// The AddItem_EXT results that count as added (0x189A: added, the inventory event is late).
const WORD ADD_ITEM_DONE            = 1;
const WORD ADD_ITEM_DONE_2          = 0x189A;

const char RONDO_CODE_NAME[]        = "ITEM_ETC_ARCHEMY_RONDO_01";   // material resolution
const char RONDO_2_CODE_NAME[]      = "ITEM_ETC_ARCHEMY_RONDO_02";   // equipment resolution

typedef std::vector<PC_MAKESTUFF_ENTRY*> MakeStuffItems;
typedef std::vector<PC_MAKESTUFF_ENTRY> MakeStuffStacks;

inline WORD GetTypeID(CGItem* pItem)
{
    WORD wTypeID;
    return *GObj_GetTID((CGObj*)pItem, &wTypeID);
}

// sub_50CD40 (TypeID in eax): item 3-3-11-4.
BOOL RefTypeID_Is_3_3_11_4(const WORD* pwTypeID)
{
    return InstanceItem_IsTypeID(*pwTypeID, 3, 11, 4);
}

// sub_50CD00 (TypeID in eax): item 3-3-11-5.
BOOL RefTypeID_Is_3_3_11_5(const WORD* pwTypeID)
{
    return InstanceItem_IsTypeID(*pwTypeID, 3, 11, 5);
}

inline BOOL IsRondoType(WORD wTypeID)
{
    return InstanceItem_IsTypeID(wTypeID, 3, 11, 6);
}

// CompareStringA(0x400, NORM_IGNORECASE | SORT_STRINGSORT) == CSTR_EQUAL, the length of the
// second string taken first.
inline BOOL StrEqualNoCase(const char* psz1, const char* psz2)
{
    int n2 = lstrlenA(psz2);
    int n1 = lstrlenA(psz1);
    return CompareStringA(0x400, 0x10001, psz1, n1, psz2, n2) == CSTR_EQUAL;
}

inline const RefObjItem* GetRefItem(CGItem* pItem)
{
    return static_cast<const RefObjItem*>(GItem_GetRecord(pItem)->m_pRefObj);
}

// Params[nIndex].Param of the reference item; 0 for an index from 20 on or no reference.
inline DWORD GetItemParam(CGItem* pItem, int nIndex)
{
    const RefObjItem* pRef = GetRefItem(pItem);
    if (nIndex >= RefObjItem::PARAM_COUNT || !pRef)
        return 0;
    return pRef->Params[nIndex].Param;
}

inline const RefObjItem* FindRefItem(const std::string& strCodeName)
{
    return reinterpret_cast<const RefObjItem*>(
        GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(), strCodeName));
}

inline MakeStuffItems& GetItems(CGObjPC* pPC)
{
    return pPC->m_MakeStuff.vecOwned;
}

inline MakeStuffStacks& GetRondoStacks(CGObjPC* pPC)
{
    return pPC->m_MakeStuff.vec22;
}

// sub_50C3B0 (vector in eax, value in edi): push_back of a new'd entry.
inline void AddEntry(CGObjPC* pPC, PC_MAKESTUFF_ENTRY* pEntry)
{
    GetItems(pPC).push_back(pEntry);
}

inline PC_MAKESTUFF_ENTRY* NewEntry()
{
    PC_MAKESTUFF_ENTRY* pEntry = (PC_MAKESTUFF_ENTRY*)operator new(sizeof(PC_MAKESTUFF_ENTRY));
    if (pEntry)
    {
        pEntry->dw4 = 0;
        pEntry->dw8 = 0;
        pEntry->dwSlot = 0xFF;
    }
    return pEntry;
}

// BUG(GS-812): the make-stuff objects are freed without a destructor (j__free); the names of
// CMakeStuff_ResolveMaterial leak.
inline void FreeMakeStuff(CMakeStuff* pMakeStuff)
{
    operator delete(pMakeStuff);
}

// sub_50A1B0 / sub_50A460: the object of a kind (NULL for another kind; the callers assert).
CMakeStuff* CreateMakeStuff(CGObjPC* pPC, BYTE byKind)
{
    if (byKind == MAKESTUFF_KIND_RESOLVE_MATERIAL)
        return new CMakeStuff_ResolveMaterial(pPC);
    if (byKind == MAKESTUFF_KIND_COMPOUND)
        return new CMakeStuff_Compound(pPC);
    return NULL;
}

// sub_5085D0 / sub_50A740 (slot 1 of the resolve objects): the rondo stacks of the code name
// in the inventory (slots 13 up to the inventory size, inclusive) go to vec22.
WORD CollectRondo(CGObjPC* pPC, const char* pszCodeName)
{
    MakeStuffStacks& vecRondo = GetRondoStacks(pPC);
    vecRondo.erase(vecRondo.begin(), vecRondo.end());
    int nLast = pPC->m_Inventory.m_nSize;
    for (int nSlot = 13; nSlot <= nLast; ++nSlot)
    {
        CGItem* pItem = pPC->GetInventoryItem(nSlot);
        if (!pItem)
            continue;
        if (IsRondoType(GetTypeID(pItem)) && StrEqualNoCase(pItem->GetCodeName(), pszCodeName))
        {
            PC_MAKESTUFF_ENTRY entry;
            entry.dwSlot = nSlot;
            entry.dw4 = (DWORD)pItem;
            entry.dw8 = pItem->GetStockCount();
            GetRondoStacks(pPC).push_back(entry);
        }
    }
    return GetRondoStacks(pPC).size() ? 1 : MAKESTUFF_ERR_ITEM;
}

// sub_508800 / sub_50AA50: every rondo stack with a count is still a rondo of the code name and
// they hold at least dwNeeded.
BOOL CheckRondoStacks(CGObjPC* pPC, const char* pszCodeName, DWORD dwNeeded)
{
    DWORD dwHave = 0;
    MakeStuffStacks& vecRondo = GetRondoStacks(pPC);
    for (MakeStuffStacks::iterator it = vecRondo.begin(); it != vecRondo.end(); ++it)
    {
        DWORD dwCount = it->dw8;
        CGItem* pItem = (CGItem*)it->dw4;
        if (!dwCount)
            continue;
        if (!pItem)
        {
            BSAssertFail();
            return FALSE;
        }
        if (!IsRondoType(GetTypeID(pItem)))
            return FALSE;
        if (!StrEqualNoCase(pItem->GetCodeName(), pszCodeName))
            return FALSE;
        dwHave += dwCount;
    }
    return dwHave >= dwNeeded;
}

// sub_508F20 / sub_50BD30 (after the check): dwNeeded rondos are deleted, stack by stack (an
// emptied stack forgets its item).
BOOL DeleteRondo(CGObjPC* pPC, DWORD dwNeeded)
{
    DWORD dwResult = 0;
    MakeStuffStacks& vecRondo = GetRondoStacks(pPC);
    for (MakeStuffStacks::iterator it = vecRondo.begin(); it != vecRondo.end(); ++it)
    {
        DWORD dwCount = it->dw8;
        if (!dwCount)
            continue;
        if (dwNeeded < dwCount)
        {
            pPC->DelItem_EXT(0, (BYTE)it->dwSlot, dwNeeded, (DWORD)&dwResult, 4, 0);
            if ((WORD)dwResult == 1)
            {
                it->dw8 -= dwNeeded;
                return TRUE;
            }
            BSAssertFail();
            return FALSE;
        }
        pPC->DelItem_EXT(0, (BYTE)it->dwSlot, dwCount, (DWORD)&dwResult, 4, 0);
        if ((WORD)dwResult != 1)
        {
            BSAssertFail();
            return FALSE;
        }
        dwNeeded -= it->dw8;
        it->dw4 = 0;
        it->dw8 = 0;
        if (!dwNeeded)
            return TRUE;
    }
    return TRUE;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// CMakeStuff

BOOL CMakeStuff::HasEmptySlot()
{
    DWORD dwOut = 0;
    return m_pPC->FindEmptySlotNum(0, (DWORD)&dwOut) != 0;
}

// ---------------------------------------------------------------------------------------------
// CMakeStuff_ResolveMaterial

C_ASSERT(sizeof(MAKESTUFF_RONDO_LOG) == 0x88);
C_ASSERT(FIELD_OFFSET(CMakeStuff_ResolveMaterial, m_Log) == 0x08);
C_ASSERT(FIELD_OFFSET(CMakeStuff_ResolveMaterial, m_dwCount) == 0x90);
C_ASSERT(sizeof(CMakeStuff_ResolveMaterial) == 0x94);

// The counts, the reference ID and the rondo count are zeroed; m_dwCount is not set.
CMakeStuff_ResolveMaterial::CMakeStuff_ResolveMaterial(CGObjPC* pPC)
    : CMakeStuff(pPC)
{
    m_Log.adwCount[0] = 0;
    m_Log.adwCount[1] = 0;
    m_Log.adwCount[2] = 0;
    m_Log.adwCount[3] = 0;
    m_Log.dwRefObjID = 0;
    m_Log.dwRondo = 0;
}

WORD CMakeStuff_ResolveMaterial::AddItem(CGItem* pItem, BYTE bySlot)
{
    if (!pItem)
        return MAKESTUFF_ERR_ITEM;
    PC_MAKESTUFF_ENTRY* pEntry = NewEntry();
    WORD wTypeID;
    // BUG(GS-810): the new entry leaks when the item is no 3-3-11-4.
    if (!RefTypeID_Is_3_3_11_4(GObj_GetTID((CGObj*)pItem, &wTypeID)))
        return MAKESTUFF_ERR_ITEM;
    pEntry->dwSlot = bySlot;
    pEntry->dw4 = (DWORD)pItem;
    pEntry->dw8 = pItem->GetStockCount();
    AddEntry(m_pPC, pEntry);
    return 1;
}

WORD CMakeStuff_ResolveMaterial::Prepare()
{
    return CollectRondo(m_pPC, RONDO_CODE_NAME);
}

BOOL CMakeStuff_ResolveMaterial::HasEnoughRondo(CGItem* pItem, DWORD* pdwNeeded)
{
    if (!pItem)
        return FALSE;
    DWORD dwNeeded = m_dwCount * (pItem->GetRefPrice() / 1000 + 1);
    *pdwNeeded = dwNeeded;
    DWORD dwHave = 0;
    MakeStuffStacks& vecRondo = GetRondoStacks(m_pPC);
    for (MakeStuffStacks::iterator it = vecRondo.begin(); it != vecRondo.end(); ++it)
    {
        if (it->dw8)
            dwHave += it->dw8;
    }
    return dwHave >= dwNeeded;
}

BOOL CMakeStuff_ResolveMaterial::CheckRondo(DWORD dwNeeded)
{
    return CheckRondoStacks(m_pPC, RONDO_CODE_NAME, dwNeeded);
}

// Each material takes count * Params[i].Param: above a full stack it needs that many more
// slots, below a full stack it fits an existing stack (a free slot less needed); the inventory
// needs 4 plus the extra stacks.
BOOL CMakeStuff_ResolveMaterial::HasRoomForMaterials(CGItem* pItem)
{
    if (!pItem)
        return FALSE;
    DWORD dwOut = 0;
    BYTE byFree = m_pPC->FindEmptySlotNum(0, (DWORD)&dwOut);
    BYTE byNeeded = 4;
    for (int i = 0; ; )
    {
        std::string strCodeName(GItem_GetRefParamDesc(i, (CGObj*)pItem));
        const RefObjItem* pRef = FindRefItem(strCodeName);
        if (!pRef)
        {
            BSAssertFail();
            return FALSE;
        }
        DWORD dwTotal = m_dwCount * GetItemParam(pItem, i);
        DWORD dwMaxStack = pRef->MaxStack;
        if (dwTotal > dwMaxStack)
        {
            byNeeded += (BYTE)(dwTotal / dwMaxStack);
        }
        else if (dwTotal < dwMaxStack)
        {
            if (GObjPC_FindStackSlotByCodeName(strCodeName.c_str(), m_pPC, dwTotal) != 0xFF)
                ++byFree;
        }
        if (++i >= 4)
            return byFree >= byNeeded;
    }
}

// Full stacks first, then the rest (0 for a material without count is still added).
BOOL CMakeStuff_ResolveMaterial::AddMaterials(CGItem* pItem, DWORD dwSlot)
{
    if (!pItem)
        return FALSE;
    DWORD dwResult = 0;
    m_Log.dwRefObjID = pItem->GetRefObjID();
    for (int i = 0; i < 4; ++i)
    {
        std::string strCodeName(GItem_GetRefParamDesc(i, (CGObj*)pItem));
        if (strCodeName.empty())
            return FALSE;
        const RefObjItem* pRef = FindRefItem(strCodeName);
        if (!pRef)
        {
            BSAssertFail();
            return FALSE;
        }
        DWORD dwTotal = GetItemParam(pItem, i) * m_dwCount;
        m_Log.adwCount[i] = dwTotal;
        m_Log.astrName[i].assign(strCodeName.c_str() + 25);
        DWORD dwMaxStack = pRef->MaxStack;
        if (dwTotal > dwMaxStack)
        {
            for (;;)
            {
                m_pPC->AddItem_EXT(0, strCodeName.c_str(), dwMaxStack, &dwResult, 4, 0, 0, 0, 0,
                                   0, 0, 0);
                if ((WORD)dwResult != ADD_ITEM_DONE && (WORD)dwResult != ADD_ITEM_DONE_2)
                {
                    BSAssertFail();
                    return FALSE;
                }
                dwMaxStack = pRef->MaxStack;
                dwTotal -= dwMaxStack;
                if (dwTotal <= dwMaxStack)
                    break;
            }
        }
        m_pPC->AddItem_EXT(0, strCodeName.c_str(), dwTotal, &dwResult, 4, 0, 0, 0, 0, 0, 0, 0);
        if ((WORD)dwResult != ADD_ITEM_DONE && (WORD)dwResult != ADD_ITEM_DONE_2)
        {
            BSAssertFail();
            return FALSE;
        }
    }
    m_pPC->DelItem_EXT(0, dwSlot, m_dwCount, (DWORD)&dwResult, 4, 0);
    if ((WORD)dwResult == 1)
        return TRUE;
    BSAssertFail();
    return FALSE;
}

BOOL CMakeStuff_ResolveMaterial::ConsumeRondo(DWORD dwNeeded)
{
    if (!CheckRondo(dwNeeded))
        return FALSE;
    return DeleteRondo(m_pPC, dwNeeded);
}

// The first item of the request with a count left is resolved (a 3-3-11-4 into its
// materials; the rondos are consumed for any item).
WORD CMakeStuff_ResolveMaterial::Execute()
{
    DWORD dwNeeded = 0;
    MakeStuffItems& vecItems = GetItems(m_pPC);
    size_t i;
    for (i = 0; ; ++i)
    {
        if (i >= vecItems.size())
            return 2;
        if (vecItems[i]->dw8)
            break;
    }
    CGItem* pItem = (CGItem*)vecItems.at(i)->dw4;
    DWORD dwSlot = vecItems.at(i)->dwSlot;
    if (!pItem)
    {
        BSAssertFail();
        return 2;
    }
    m_dwCount = pItem->GetStockCount();
    if (!HasEnoughRondo(pItem, &dwNeeded))
        return MAKESTUFF_ERR_RONDO;
    GetItems(m_pPC).at(i)->dw8 = 0;
    WORD wTypeID;
    if (RefTypeID_Is_3_3_11_4(GObj_GetTID((CGObj*)pItem, &wTypeID)))
    {
        if (!HasRoomForMaterials(pItem))
            return MAKESTUFF_ERR_INVENTORY_FULL;
        if (!AddMaterials(pItem, dwSlot))
            return 2;
    }
    if (!ConsumeRondo(dwNeeded))
        return 2;
    m_Log.dwRondo = dwNeeded;
    GetSingleton_CLogBuilder()->LogItem(m_pPC, NULL, LOG_ITEM_RESOLVE, 0xFF, 0xFF, m_dwCount, 0,
                                        (CGItem*)&m_Log, m_Log.astrName, 0);
    CMsg* pMsg = m_pPC->AllocMsgForPeer(MSG_MAKESTUFF_ACK);
    DWORD dwCount = m_dwCount;
    BYTE byResult = 1;
    BYTE byOp = 2;
    BYTE bySlot = (BYTE)dwSlot;
    pMsg->WriteBytes(&byResult, 1);
    pMsg->WriteBytes(&byOp, 1);
    pMsg->WriteBytes(&bySlot, 1);
    pMsg->WriteBytes(&dwCount, 4);
    m_pPC->SendMsgToPeer(pMsg);
    return 1;
}

// A 3-3-11-4 not yet in the request.
WORD CMakeStuff_ResolveMaterial::CheckItem(CGItem* pItem, int nIndex, BYTE bySlot)
{
    if (!pItem)
        return 2;
    WORD wTypeID;
    if (!RefTypeID_Is_3_3_11_4(GObj_GetTID((CGObj*)pItem, &wTypeID)))
        return 2;
    MakeStuffItems& vecItems = GetItems(m_pPC);
    for (MakeStuffItems::iterator it = vecItems.begin(); it != vecItems.end(); ++it)
    {
        if ((*it)->dwSlot == bySlot)
            return 2;
    }
    return 1;
}

// ---------------------------------------------------------------------------------------------
// CMakeStuff_Compound

// The recipe (3-3-11-3) only as the first item, the materials (3-3-11-5) only behind one.
WORD CMakeStuff_Compound::AddItem(CGItem* pItem, BYTE bySlot)
{
    if (!pItem)
        return MAKESTUFF_ERR_ITEM;
    BOOL bRecipe = FALSE;
    PC_MAKESTUFF_ENTRY* pEntry = NewEntry();
    WORD wTypeID;
    // BUG(GS-810): the new entry leaks on every refusal.
    if (RefTID_Is_3_3_11_3(*GObj_GetTID((CGObj*)pItem, &wTypeID)))
    {
        if (GetItems(m_pPC).size())
            return MAKESTUFF_ERR_ITEM;
        bRecipe = TRUE;
    }
    if (RefTypeID_Is_3_3_11_5(GObj_GetTID((CGObj*)pItem, &wTypeID)))
    {
        if (!GetItems(m_pPC).size())
            return MAKESTUFF_ERR_ITEM;
    }
    else if (!bRecipe)
    {
        return MAKESTUFF_ERR_ITEM;
    }
    pEntry->dwSlot = bySlot;
    pEntry->dw4 = (DWORD)pItem;
    pEntry->dw8 = pItem->GetStockCount();
    AddEntry(m_pPC, pEntry);
    return 1;
}

// 0x506380 (ReturnConst_1_2, the Slot05 body of the enchant classes).
WORD CMakeStuff_Compound::Prepare()
{
    return 1;
}

// Each of the four materials needs an item of the request (from the second on) with its code
// name and at least the recipe's count; a matching name with too few is passed over.
BOOL CMakeStuff_Compound::CheckMaterials()
{
    CGItem* pRecipe = (CGItem*)GetItems(m_pPC).at(0)->dw4;
    if (!pRecipe)
        return FALSE;
    WORD wTypeID;
    if (!RefTID_Is_3_3_11_3(*GObj_GetTID((CGObj*)pRecipe, &wTypeID)))
        return FALSE;
    int nFound = 0;
    BOOL bResult = FALSE;
    for (int nParam = 0; nParam < 4; ++nParam)
    {
        std::string strCodeName(GItem_GetRefParamDesc(nParam, (CGObj*)pRecipe));
        if (strCodeName.empty())
            return FALSE;
        if (!FindRefItem(strCodeName))
        {
            BSAssertFail();
            return FALSE;
        }
        DWORD dwCount = GetItemParam(pRecipe, nParam);
        for (size_t i = 1; i < GetItems(m_pPC).size(); ++i)
        {
            CGItem* pItem = (CGItem*)GetItems(m_pPC)[i]->dw4;
            if (!pItem)
                return FALSE;
            if (StrEqualNoCase(strCodeName.c_str(), pItem->GetCodeName()))
            {
                if (dwCount <= GetItems(m_pPC).at(i)->dw8)
                {
                    ++nFound;
                    break;
                }
            }
        }
        bResult = TRUE;
    }
    if (nFound != 4)
        return FALSE;
    return bResult;
}

// A material without a matching item keeps slot 0 and is deleted from there.
BOOL CMakeStuff_Compound::ConsumeMaterials()
{
    DWORD dwResult = 0;
    DWORD adwCount[4] = { 0 };
    DWORD adwSlot[4] = { 0 };
    CGItem* pRecipe = (CGItem*)GetItems(m_pPC).at(0)->dw4;
    if (!pRecipe)
        return FALSE;
    for (int nParam = 0; nParam < 4; ++nParam)
    {
        std::string strCodeName(GItem_GetRefParamDesc(nParam, (CGObj*)pRecipe));
        if (strCodeName.empty())
            return FALSE;
        if (!FindRefItem(strCodeName))
        {
            BSAssertFail();
            return FALSE;
        }
        DWORD dwCount = GetItemParam(pRecipe, nParam);
        adwCount[nParam] = dwCount;
        size_t i;
        for (i = 1; ; ++i)
        {
            if (i >= GetItems(m_pPC).size())
                break;
            CGItem* pItem = (CGItem*)GetItems(m_pPC)[i]->dw4;
            if (!pItem)
            {
                BSAssertFail();
                return FALSE;
            }
            if (StrEqualNoCase(strCodeName.c_str(), pItem->GetCodeName()))
                break;
        }
        if (i >= GetItems(m_pPC).size())
            continue;
        adwSlot[nParam] = GetItems(m_pPC).at(i)->dwSlot;
        // The last argument 1: only a test of the delete.
        m_pPC->DelItem_EXT(0, (BYTE)adwSlot[nParam], dwCount, (DWORD)&dwResult, 4, 1);
        if ((WORD)dwResult != 1)
        {
            BSAssertFail();
            return FALSE;
        }
    }
    for (int k = 0; k < 4; ++k)
    {
        m_pPC->DelItem_EXT(0, (BYTE)adwSlot[k], adwCount[k], (DWORD)&dwResult, 4, 0);
        if ((WORD)dwResult != 1)
        {
            BSAssertFail();
            return FALSE;
        }
    }
    m_pPC->DelItem_EXT(0, (BYTE)GetItems(m_pPC).at(0)->dwSlot, 1, (DWORD)&dwResult, 4, 0);
    if ((WORD)dwResult == 1)
        return TRUE;
    BSAssertFail();
    return FALSE;
}

BOOL CMakeStuff_Compound::CreateResult()
{
    CGItem* pRecipe = (CGItem*)GetItems(m_pPC).at(0)->dw4;
    if (!pRecipe)
        return FALSE;
    const RefObjItem* pRecipeRef = GetRefItem(pRecipe);
    std::string strCodeName(pRecipeRef ? pRecipeRef->Params[4].Desc.c_str() : NULL);
    if (strCodeName.empty())
        return FALSE;
    const RefObjItem* pRef = FindRefItem(strCodeName);
    if (!pRef)
    {
        BSAssertFail();
        return FALSE;
    }
    DWORD dwResult = 0;
    // The original pushes a DWORD whose low byte only is set.
    BYTE byParam = 0;
    if (InstanceItem_IsTypeID(pRef->TypeID, 3, 11, 1) ||
        InstanceItem_IsTypeID(pRef->TypeID, 3, 11, 2))
        byParam = MakeStuff_PickParamByte(pRef);
    BYTE bySlot = GStorage_FindFirstEmptySlot(&m_pPC->m_Inventory, 13);
    m_pPC->AddItem_EXT(0, strCodeName.c_str(), 1, &dwResult, 0, 0, 0, 0, 0, 1, byParam, 0);
    if ((WORD)dwResult != ADD_ITEM_DONE && (WORD)dwResult != ADD_ITEM_DONE_2)
    {
        BSAssertFail();
        return FALSE;
    }
    CGItem* pItem = m_pPC->GetInventoryItem(bySlot);
    if (!Util_StrCmpNoCase(pItem->GetCodeName(), strCodeName.c_str()))
    {
        DWORD dwRefObjID = pRecipe->GetRefObjID();
        GetSingleton_CLogBuilder()->LogItem(m_pPC, NULL, LOG_ITEM_COMPOUND, bySlot, 0xFF,
                                            dwRefObjID, 0, NULL, NULL, 0);
    }
    if (ConsumeMaterials())
        return TRUE;
    BSAssertFail();
    return FALSE;
}

WORD CMakeStuff_Compound::Execute()
{
    if (!CheckMaterials())
        return MAKESTUFF_ERR_MATERIAL;
    if (!HasEmptySlot())
        return MAKESTUFF_ERR_INVENTORY_FULL;
    if (!CreateResult())
        return 2;
    --GetItems(m_pPC).at(0)->dw8;
    CMsg* pMsg = m_pPC->AllocMsgForPeer(MSG_MAKESTUFF_ACK);
    DWORD dwCount = 1;
    BYTE bySlot = (BYTE)GetItems(m_pPC).at(0)->dwSlot;
    BYTE byOp = 2;
    BYTE byResult = 1;
    pMsg->WriteBytes(&byResult, 1);
    pMsg->WriteBytes(&byOp, 1);
    pMsg->WriteBytes(&bySlot, 1);
    pMsg->WriteBytes(&dwCount, 4);
    m_pPC->SendMsgToPeer(pMsg);
    return 1;
}

// The first item must be a recipe, the others materials.
WORD CMakeStuff_Compound::CheckItem(CGItem* pItem, int nIndex, BYTE bySlot)
{
    WORD wTypeID;
    const WORD* pwTypeID = GObj_GetTID((CGObj*)pItem, &wTypeID);
    if (nIndex)
    {
        if (!RefTypeID_Is_3_3_11_5(pwTypeID))
            return 2;
    }
    else if (!RefTID_Is_3_3_11_3(*pwTypeID))
    {
        return 2;
    }
    return 1;
}

// ---------------------------------------------------------------------------------------------
// CMakeStuff_ResolveEquip

C_ASSERT(FIELD_OFFSET(ALCHEMY_RESOLVE_RESULT, nMatA) == 0x20);
C_ASSERT(FIELD_OFFSET(ALCHEMY_RESOLVE_RESULT, astrMatA) == 0x28);
C_ASSERT(FIELD_OFFSET(ALCHEMY_RESOLVE_RESULT, abyMatA) == 0x60);
C_ASSERT(FIELD_OFFSET(ALCHEMY_RESOLVE_RESULT, astrMatB) == 0x64);
C_ASSERT(FIELD_OFFSET(ALCHEMY_RESOLVE_RESULT, abyMatB) == 0x9C);
C_ASSERT(FIELD_OFFSET(ALCHEMY_RESOLVE_RESULT, strGradeItem) == 0xA0);
C_ASSERT(sizeof(ALCHEMY_RESOLVE_RESULT) == 0xBC);
C_ASSERT(sizeof(CMakeStuff_ResolveEquip) == 0x74);

ALCHEMY_RESOLVE_RESULT::ALCHEMY_RESOLVE_RESULT()
{
    for (int i = 0; i < 2; ++i)
    {
        adwElemA[i] = 0;
        anCountA[i] = 0;
        adwElemB[1] = 0;
        anCountB[i] = 0;
        abyMatA[i] = 0;
        abyMatB[i] = 0;
    }
    nMatA = 0;
    nMatB = 0;
}

CMakeStuff_ResolveEquip::CMakeStuff_ResolveEquip(CGObjPC* pPC)
    : CMakeStuff(pPC)
{
    for (int i = 0; i < 9; ++i)
    {
        m_aEntry[i].dwSlot = 0xFF;
        m_aEntry[i].dw4 = 0;
        m_aEntry[i].dw8 = 0;
    }
}

WORD CMakeStuff_ResolveEquip::AddItem(CGItem* pItem, BYTE bySlot)
{
    if (!pItem || !pItem->IsEquip())
        return MAKESTUFF_ERR_ITEM;
    if (m_aEntry[0].dw4)
        return MAKESTUFF_ERR_ITEM_SET;
    m_aEntry[0].dwSlot = bySlot;
    m_aEntry[0].dw4 = (DWORD)pItem;
    m_aEntry[0].dw8 = 1;
    return 1;
}

WORD CMakeStuff_ResolveEquip::Prepare()
{
    return CollectRondo(m_pPC, RONDO_2_CODE_NAME);
}

// No count test and no item test: an emptied stack (item 0) is read through its NULL item.
BOOL CMakeStuff_ResolveEquip::HasEnoughRondo(DWORD* pdwNeeded)
{
    CGItem* pItem = (CGItem*)m_aEntry[0].dw4;
    if (!pItem)
        return FALSE;
    if (!InstanceItem_IsTypeID(GetTypeID(pItem), 1))
        return FALSE;
    *pdwNeeded = pItem->GetRefPrice() / 20000 + 1;
    DWORD dwHave = 0;
    MakeStuffStacks& vecRondo = GetRondoStacks(m_pPC);
    for (MakeStuffStacks::iterator it = vecRondo.begin(); it != vecRondo.end(); ++it)
    {
        CGItem* pRondo = (CGItem*)it->dw4;
        DWORD dwCount = it->dw8;
        if (!IsRondoType(GetTypeID(pRondo)))
            break;
        if (!StrEqualNoCase(pRondo->GetCodeName(), RONDO_2_CODE_NAME))
            break;
        dwHave += dwCount;
    }
    return dwHave >= *pdwNeeded;
}

BOOL CMakeStuff_ResolveEquip::CheckRondo(DWORD dwNeeded)
{
    return CheckRondoStacks(m_pPC, RONDO_2_CODE_NAME, dwNeeded);
}

// The degree indexes this table from 1 ("WIND_" for degree 0, beyond 12 out of the table).
static const char* const s_apszElementPart[] =
{
    "EARTH_", "WATER_", "FIRE_", "WIND_",
    "01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11", "12",
};

BOOL CMakeStuff_ResolveEquip::AddElement(BYTE byElement, int nDegree, int nCount, int nTest,
                                         BYTE* pbyCount, int nArg10)
{
    std::string strCodeName("ITEM_ETC_ARCHEMY_ELEMENT_", 0x19);
    const char* pszElement = s_apszElementPart[byElement];
    strCodeName.append(pszElement, strlen(pszElement));
    const char* pszDegree = s_apszElementPart[3 + nDegree];
    strCodeName.append(pszDegree, strlen(pszDegree));
    DWORD dwResult = 0;
    const RefObjItem* pRef = FindRefItem(strCodeName);
    if (!pRef)
    {
        BSAssertFail();
        return FALSE;
    }
    int nMaxStack = pRef->MaxStack;
    if (nCount <= 0)
        return TRUE;
    while (nMaxStack < nCount)
    {
        m_pPC->AddItem_EXT(0, strCodeName.c_str(), nMaxStack, &dwResult, 0, 0, nTest, 0, 0,
                           nArg10, 0, 0);
        if ((WORD)dwResult == ADD_ITEM_DONE)
            ++*pbyCount;
        else if ((WORD)dwResult != ADD_ITEM_DONE_2)
            return FALSE;
        nCount -= nMaxStack;
        if (nCount <= 0)
            return TRUE;
    }
    m_pPC->AddItem_EXT(0, strCodeName.c_str(), nCount, &dwResult, 0, 0, nTest, 0, 0, nArg10, 0,
                       0);
    if ((WORD)dwResult == ADD_ITEM_DONE)
    {
        ++*pbyCount;
        return TRUE;
    }
    return (WORD)dwResult == ADD_ITEM_DONE_2;
}

BOOL CMakeStuff_ResolveEquip::AddMaterial(BYTE* pbyCount, int nTest, std::string strCodeName,
                                          BYTE byParam, int nArg10)
{
    DWORD dwResult = 0;
    m_pPC->AddItem_EXT(0, strCodeName.c_str(), 1, &dwResult, 0, 0, nTest, 0, 0, nArg10, byParam,
                       0);
    if ((WORD)dwResult == ADD_ITEM_DONE || (WORD)dwResult == ADD_ITEM_DONE_2)
    {
        ++*pbyCount;
        return TRUE;
    }
    if (!nTest)
    {
        LogPrintf(0x2000000, "ALCHEMY : Why Fail Add Item : [%s] error_code[%d]",
                  strCodeName.c_str(), (WORD)dwResult);
    }
    return FALSE;
}

BOOL CMakeStuff_ResolveEquip::AddGradeItem(BYTE* pbyCount, int nTest, std::string strCodeName,
                                           int nArg10)
{
    DWORD dwResult = 0;
    m_pPC->AddItem_EXT(0, strCodeName.c_str(), 1, &dwResult, 0, 0, nTest, 0, 0, nArg10, 0, 0);
    if ((WORD)dwResult == ADD_ITEM_DONE || (WORD)dwResult == ADD_ITEM_DONE_2)
    {
        ++*pbyCount;
        return TRUE;
    }
    if (!nTest)
    {
        LogPrintf(0x2000000, "ALCHEMY : Why Fail Add Item : [%s] error_code[%d]",
                  strCodeName.c_str(), (WORD)dwResult);
    }
    return FALSE;
}

BOOL CMakeStuff_ResolveEquip::HasRoomForResult(ALCHEMY_RESOLVE_RESULT* pResult)
{
    CGItem* pItem = (CGItem*)m_aEntry[0].dw4;
    if (!pItem || !pItem->IsEquip())
        return FALSE;
    int nDegree = GItem_GetDegree(pItem);
    BYTE byCount = 0;
    for (int i = 0; i < 2; ++i)
    {
        if (!AddElement((BYTE)pResult->adwElemA[i], nDegree, pResult->anCountA[i], 1, &byCount,
                        1) ||
            !AddElement((BYTE)pResult->adwElemB[i], nDegree, pResult->anCountB[i], 1, &byCount,
                        1))
        {
            return FALSE;
        }
    }
    if (pResult->nMatA > 2)
        pResult->nMatA = 2;
    for (int i = 0; i < pResult->nMatA; ++i)
    {
        if (!AddMaterial(&byCount, 1, pResult->astrMatA[i], pResult->abyMatA[i], 1))
            return FALSE;
    }
    if (pResult->nMatB > 2)
        pResult->nMatB = 2;
    for (int i = 0; i < pResult->nMatB; ++i)
    {
        if (!AddMaterial(&byCount, 1, pResult->astrMatB[i], pResult->abyMatB[i], 1))
            return FALSE;
    }
    if (pResult->strGradeItem.size() && !AddGradeItem(&byCount, 1, pResult->strGradeItem, 1))
        return FALSE;
    DWORD dwOut;
    return m_pPC->FindEmptySlotNum(0, (DWORD)&dwOut) >= byCount;
}

// The tables are indexed by the degree from 1 (the original's stack puts the magic parameter
// count before aDivisor and the last pair value before aStackDivisor).
BOOL CMakeStuff_ResolveEquip::CalcResult(ALCHEMY_RESOLVE_RESULT* pResult)
{
    CGItem* pItem = (CGItem*)m_aEntry[0].dw4;
    if (!pItem || !pItem->IsEquip())
        return FALSE;
    static const int aDivisor[12] =
    {
        75, 140, 215, 290, 365, 458, 551, 660, 776, 903, 1035, 1180,
    };
    static const int aStackDivisor[12] =
    {
        18750, 34950, 53700, 72340, 91150, 114280, 137690, 164830, 193830, 225240, 258180,
        294706,
    };
    // The twelve ordered pairs of two different elements.
    static const int aPair[12][2] =
    {
        { 0, 1 }, { 0, 2 }, { 0, 3 }, { 1, 0 }, { 1, 2 }, { 1, 3 },
        { 2, 0 }, { 2, 1 }, { 2, 3 }, { 3, 0 }, { 3, 1 }, { 3, 2 },
    };
    int nPrice = pItem->GetRefPrice();
    int nOptLevel = GItem_GetRecord(pItem)->OptLevel;
    int nDegree = GItem_GetDegree(pItem);
    BYTE byMagParamNum = GItem_GetRecord(pItem)->MagParamNum;
    if (byMagParamNum > 12)
    {
        LogPrintf(0x2000001, "Item's MagParamNum(%d) is out of range", byMagParamNum);
        BSAssertFail();
    }
    int nMagParamNum = byMagParamNum;
    int nPairA = rand() % 12;
    int nPairB = rand() % 12;
    float fOptLevel = (float)nOptLevel;
    double dOptA = (double)0.025f * fOptLevel;
    double dOptB = fOptLevel * (double)0.02f;
    float fPrice = (float)nPrice;
    double dRatio = fPrice / (double)aDivisor[nDegree - 1];
    for (int i = 0; i < 2; ++i)
    {
        pResult->adwElemA[i] = aPair[nPairA][i];
        pResult->adwElemB[i] = aPair[nPairB][i];
        pResult->anCountA[i] = (int)(((double)(rand() % 6 + 15) / 100.0 + dOptA) * dRatio) + 1;
        pResult->anCountB[i] = (int)(((double)(rand() % 6 + 10) / 100.0 + dOptB) * dRatio) + 1;
    }
    float fStackDivisor = (float)aStackDivisor[nDegree - 1];
    int nRand = rand() % 6 + 5;
    pResult->nMatA = (int)((double)nRand * fPrice / 100.0 / fStackDivisor);
    for (int i = 0; i < 2; ++i)
    {
        CGameReferenceData* pRefData = GetSingleton_CGameReferenceData();
        const RefObjItem* const* ppRef =
            GameRefData_PickAlchemyItem(nDegree - 1, (BYTE*)pRefData + 0x7B0);
        if (!ppRef || !*ppRef)
            return FALSE;
        const RefObjItem* pRef = *ppRef;
        if (!InstanceItem_IsTypeID(pRef->TypeID, 3, 11, 2))
            return FALSE;
        pResult->abyMatA[i] = MakeStuff_PickElementByte(pRef);
        pResult->astrMatA[i].assign(pRef->CodeName128.c_str());
    }
    nRand = rand() % 6 + 5;
    pResult->nMatB = (int)((double)nRand * ((double)nMagParamNum * fPrice) / 100.0 /
                           fStackDivisor);
    for (int i = 0; i < 2; ++i)
    {
        CGameReferenceData* pRefData = GetSingleton_CGameReferenceData();
        const RefObjItem* const* ppRef =
            GameRefData_PickAlchemyItem(nDegree - 1, (BYTE*)pRefData + 0x77C);
        if (!ppRef || !*ppRef)
            return FALSE;
        const RefObjItem* pRef = *ppRef;
        if (!InstanceItem_IsTypeID(pRef->TypeID, 3, 11, 1) &&
            !InstanceItem_IsTypeID(pRef->TypeID, 3, 11, 7))
        {
            return FALSE;
        }
        pResult->abyMatB[i] = MakeStuff_PickElementByte(pRef);
        pResult->astrMatB[i].assign(pRef->CodeName128.c_str());
    }
    // The merit is truncated to an integer; its low byte decides and goes to the grade.
    int nMerit = (int)GObjPC_CalcAlchemyMerit(m_pPC, pItem);
    if ((BYTE)nMerit)
    {
        ITEM_GRADE_INFO info;
        RefObjItem_GetGradeInfo(GetRefItem(pItem), &info, (BYTE)nMerit);
        const BYTE* pGrade = GameRefData_FindGradeItem(GetSingleton_CGameReferenceData(), &info);
        if (!pGrade)
        {
            BSAssertFail();
            return FALSE;
        }
        pResult->strGradeItem = *(const std::string*)(pGrade + 0x10);
    }
    return TRUE;
}

BOOL CMakeStuff_ResolveEquip::AddResult(ALCHEMY_RESOLVE_RESULT* pResult)
{
    CGItem* pItem = (CGItem*)m_aEntry[0].dw4;
    if (!pItem || !pItem->IsEquip())
        return FALSE;
    int nDegree = GItem_GetDegree(pItem);
    BYTE byCount = 0;
    for (int i = 0; i < 2; ++i)
    {
        if (!AddElement((BYTE)pResult->adwElemA[i], nDegree, pResult->anCountA[i], 0, &byCount,
                        0) ||
            !AddElement((BYTE)pResult->adwElemB[i], nDegree, pResult->anCountB[i], 0, &byCount,
                        0))
        {
            return FALSE;
        }
    }
    if (pResult->nMatA > 2)
        pResult->nMatA = 2;
    for (int i = 0; i < pResult->nMatA; ++i)
    {
        if (!AddMaterial(&byCount, 0, pResult->astrMatA[i], pResult->abyMatA[i], 0))
            return FALSE;
    }
    if (pResult->nMatB > 2)
        pResult->nMatB = 2;
    for (int i = 0; i < pResult->nMatB; ++i)
    {
        if (!AddMaterial(&byCount, 0, pResult->astrMatB[i], pResult->abyMatB[i], 0))
            return FALSE;
    }
    if (!pResult->strGradeItem.size())
        return TRUE;
    return AddGradeItem(&byCount, 0, pResult->strGradeItem, 0);
}

BOOL CMakeStuff_ResolveEquip::ConsumeRondo(DWORD dwNeeded)
{
    if (!CheckRondo(dwNeeded))
        return FALSE;
    if (!DeleteRondo(m_pPC, dwNeeded))
        return FALSE;
    DWORD dwResult = 0;
    if (m_aEntry[0].dw4)
    {
        m_pPC->DelItem_EXT(0, (BYTE)m_aEntry[0].dwSlot, 1, (DWORD)&dwResult, 4, 0);
        if ((WORD)dwResult == 1)
            return TRUE;
    }
    BSAssertFail();
    return FALSE;
}

WORD CMakeStuff_ResolveEquip::Execute()
{
    DWORD dwNeeded = 0;
    if (!HasEnoughRondo(&dwNeeded))
        return MAKESTUFF_ERR_RONDO;
    ALCHEMY_RESOLVE_RESULT result;
    if (!CalcResult(&result))
        return 2;
    if (!HasRoomForResult(&result))
        return MAKESTUFF_ERR_INVENTORY_FULL;
    if (!AddResult(&result))
        return 2;
    GetSingleton_CLogBuilder()->LogItem(m_pPC, NULL, LOG_ITEM_RESOLVE_EQUIP,
                                        (BYTE)m_aEntry[0].dwSlot, 0xFF, dwNeeded, 0, NULL, NULL,
                                        0);
    if (!ConsumeRondo(dwNeeded))
        return 2;
    return 1;
}

// An equipment that is no avatar item, no devil spirit and has neither the 'nrep' nor the
// 'rep' magic parameter.
WORD CMakeStuff_ResolveEquip::CheckItem(CGItem* pItem, int nIndex, BYTE bySlot)
{
    if (!pItem || !pItem->IsEquip())
        return 2;
    if (pItem->IsAvatarItem() == 1)
        return MAKESTUFF_ERR_AVATAR;
    if (pItem->IsDevilSpirit() == 1)
        return MAKESTUFF_ERR_DEVIL_SPIRIT;
    WORD wHigh;
    DWORD dwValue;
    WORD wID = 0;
    if (GItem_FindMagParam(pItem, MAGPARAM_CODE_NREP, &wHigh, &dwValue, NULL, &wID) != -1)
        return MAKESTUFF_ERR_MAGPARAM_NREP;
    if (GItem_FindMagParam(pItem, MAGPARAM_CODE_REP, &wHigh, &dwValue, NULL, &wID) != -1)
        return MAKESTUFF_ERR_MAGPARAM_REP;
    return 1;
}

BYTE MakeStuff_PickElementByte(const RefObjItem* pRef)
{
    if (!pRef)
        return 0;
    std::vector<BYTE> vecBytes;
    for (int nParam = 1; nParam < 3; ++nParam)
    {
        DWORD dwParam = pRef->Params[nParam].Param;
        for (int nShift = 0; nShift < 32; nShift += 8)
        {
            BYTE by = (BYTE)((dwParam & (0xFFu << nShift)) >> nShift);
            if (by)
                vecBytes.push_back(by);
        }
    }
    BYTE byPick = 0;
    if (vecBytes.size())
    {
        size_t nPick = rand() % vecBytes.size();
        byPick = vecBytes.at(nPick);
        vecBytes.erase(vecBytes.begin(), vecBytes.end());
    }
    return byPick;
}

// ---------------------------------------------------------------------------------------------

BYTE MakeStuff_PickParamByte(const RefObjItem* pRef)
{
    if (!pRef)
        return 0;
    DWORD dwParam = pRef->Params[1].Param;
    std::vector<BYTE> vecBytes;
    for (int nShift = 0; nShift < 32; nShift += 8)
    {
        BYTE by = (BYTE)((dwParam & (0xFFu << nShift)) >> nShift);
        if (by)
            vecBytes.push_back(by);
    }
    // BUG(GS-811): a Params[1] of 0 divides by zero.
    size_t nPick = rand() % vecBytes.size();
    return vecBytes.at(nPick);
}

// ---------------------------------------------------------------------------------------------
// The requests

void GObjPC_OnMakeStuffReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pMsg->ReadForwardOnly<BYTE>() == 2)
    {
        if (pPC->m_MakeStuff.dw02 != 1)
        {
            BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
            GObjPC_StartMakeStuff(pPC, byKind, pMsg);
        }
        return;
    }
    pPC->m_MakeStuff.Reset();
    pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
    CMsg* pAns = pPC->AllocMsgForPeer(MSG_MAKESTUFF_ACK);
    BYTE byOp = 1;
    BYTE byResult = 1;
    pAns->WriteBytes(&byResult, 1);
    pAns->WriteBytes(&byOp, 1);
    pPC->SendMsgToPeer(pAns);
}

// Kind 1 has one step per item (the character state only for more than one), kind 2 one.
void GObjPC_StartMakeStuff(CGObjPC* pPC, BYTE byKind, CMsg* pMsg)
{
    CMakeStuff* pMakeStuff = NULL;
    if (byKind == MAKESTUFF_KIND_RESOLVE_MATERIAL || byKind == MAKESTUFF_KIND_COMPOUND)
        pMakeStuff = CreateMakeStuff(pPC, byKind);
    else
        BSAssertFail();
    if (!pMakeStuff)
    {
        pMsg->SkipRemaining();
        return;
    }
    BYTE byCount = pMsg->ReadForwardOnly<BYTE>();
    DWORD dwSteps = byCount;
    WORD wResult;
    if (byKind == MAKESTUFF_KIND_COMPOUND)
        dwSteps = 1;
    else if (byCount > 1)
        pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 1);
    if (!byCount)
    {
        wResult = MAKESTUFF_ERR_NO_COUNT;
        goto Fail;
    }
    if (byKind == MAKESTUFF_KIND_RESOLVE_MATERIAL)
    {
        wResult = pMakeStuff->Prepare();
        if (wResult != 1)
            goto Fail;
    }
    for (int i = 0; i < (int)byCount; ++i)
    {
        BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
        if ((BYTE)(bySlot - 13) > 0x62)
        {
            wResult = MAKESTUFF_ERR_INVALID_SLOT;
            goto Fail;
        }
        CGItem* pItem = pPC->GetInventoryItem(bySlot);
        if (!pItem)
        {
            wResult = 3;
            goto Fail;
        }
        if (pMakeStuff->CheckItem(pItem, i, bySlot) == 2)
        {
            wResult = MAKESTUFF_ERR_ITEM;
            goto Fail;
        }
        wResult = pMakeStuff->AddItem(pItem, bySlot);
        if (wResult != 1)
            goto Fail;
    }
    wResult = pMakeStuff->Execute();
    if (wResult != 1)
        goto Fail;
    {
        PC_MAKESTUFF_STATE& state = pPC->m_MakeStuff;
        state.by01 = byKind;
        state.dw02 = 1;
        state.dw06 = 0;
        state.dw0E = 1;
        state.dw0A = dwSteps;
        if (dwSteps == 1)
            state.Reset();
    }
    FreeMakeStuff(pMakeStuff);
    return;

Fail:
    pPC->m_MakeStuff.Reset();
    pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
    FreeMakeStuff(pMakeStuff);
    GObjPC_SendError(pPC, MSG_MAKESTUFF_ACK, wResult);
}

void GObjPC_ContinueMakeStuff(CGObjPC* pPC)
{
    PC_MAKESTUFF_STATE& state = pPC->m_MakeStuff;
    CMakeStuff* pMakeStuff = NULL;
    WORD wResult;
    if (state.by01 == MAKESTUFF_KIND_RESOLVE_MATERIAL || state.by01 == MAKESTUFF_KIND_COMPOUND)
        pMakeStuff = CreateMakeStuff(pPC, state.by01);
    else
        BSAssertFail();
    if (!pMakeStuff)
    {
        wResult = 2;
        goto Fail;
    }
    wResult = pMakeStuff->Execute();
    if (wResult != 1)
        goto Fail;
    {
        BOOL bDone = ++state.dw0E == state.dw0A;
        state.dw06 = 0;
        if (bDone)
        {
            state.Reset();
            pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
        }
    }
    FreeMakeStuff(pMakeStuff);
    return;

Fail:
    state.Reset();
    pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
    if (pMakeStuff)
        FreeMakeStuff(pMakeStuff);
    // The error goes out as 0x3156, not as the 0xB155 of the request.
    GObjPC_SendError(pPC, MSG_MAKESTUFF_STEP_ERR, wResult);
}

// The request runs the resolution at once; slot 1's result is not looked at (no rondo makes
// slot 2 fail with 0x5807).
void GObjPC_OnResolveEquipReq(CGObjPC* pPC, CMsg* pMsg)
{
    CMakeStuff* pMakeStuff = new CMakeStuff_ResolveEquip(pPC);
    if (!pMakeStuff)
    {
        pMsg->SkipRemaining();
        return;
    }
    WORD wResult;
    BYTE byCount = pMsg->ReadForwardOnly<BYTE>();
    if (!byCount)
    {
        wResult = MAKESTUFF_ERR_NO_COUNT;
        goto Fail;
    }
    pMakeStuff->Prepare();
    for (int i = 0; i < (int)byCount; ++i)
    {
        BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
        if (bySlot < 13 || bySlot >= 0x70)
        {
            wResult = MAKESTUFF_ERR_INVALID_SLOT;
            goto Fail;
        }
        CGItem* pItem = pPC->GetInventoryItem(bySlot);
        if (!pItem)
        {
            wResult = 3;
            goto Fail;
        }
        WORD wCheck = pMakeStuff->CheckItem(pItem, i, bySlot);
        // BUG(GS-813): 0x5816 (an avatar item) is not among the refusals; the item is resolved.
        if (wCheck == MAKESTUFF_ERR_DEVIL_SPIRIT || wCheck == MAKESTUFF_ERR_MAGPARAM_REP ||
            wCheck == MAKESTUFF_ERR_MAGPARAM_NREP)
        {
            wResult = wCheck;
            goto Fail;
        }
        if (wCheck == 2)
        {
            wResult = MAKESTUFF_ERR_ITEM;
            goto Fail;
        }
        wResult = pMakeStuff->AddItem(pItem, bySlot);
        if (wResult != 1)
            goto Fail;
    }
    wResult = pMakeStuff->Execute();
    if (wResult != 1)
        goto Fail;
    {
        pPC->m_MakeStuff.Reset();
        CMsg* pAns = pPC->AllocMsgForPeer(MSG_RESOLVE_EQUIP_ACK);
        BYTE byResult = 1;
        pAns->WriteBytes(&byResult, 1);
        FreeMakeStuff(pMakeStuff);
        pPC->SendMsgToPeer(pAns);
    }
    return;

Fail:
    FreeMakeStuff(pMakeStuff);
    GObjPC_SendError(pPC, MSG_RESOLVE_EQUIP_ACK, wResult);
}
