#include "SR_GameServer/GObjPC.h"

#include <list>
#include <string>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RecordT.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/AQStorageUpdater.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameItem.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/InventoryOp.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/GObjPC_Calls.h"

// GObjPC_Items.cpp: the item slots of the quest scripts and of the server (0x4ED680 .. 0x4ED880,
// 0x4EE370 .. 0x4EEB70, 0x4EFA00, 0x4F15B0): find, count, add and delete items of the
// inventory of a player (kind 0), of his pet with an inventory (kind 2) or of his chest (kind 3,
// slot 137 only). The changes go to the database as an AQ_StorageUpdater (a new item, a deleted
// stack) or an AQ_CharDataSaver (a changed count).

namespace
{

// The storage kinds of the item slots.
enum
{
    PC_ITEM_KIND_INVENTORY  = 0,
    PC_ITEM_KIND_COS        = 2,
    PC_ITEM_KIND_CHEST      = 3,
    PC_ITEM_KIND_LINKED     = 6,        // slot 140: the item may be a container
};

// The first inventory slot after the equipment.
const int PC_INVENTORY_FIRST_SLOT = 13;

// The instance table of the items and of the binding options of g_pShardDB.
const unsigned int SHARDDB_TABLE_ITEMS = 4;
const unsigned int SHARDDB_TABLE_BINDING_OPTIONS = 0x34;

// 'pern' (mfunc_desc::m_dwCode of a magic option that raises the durability by a percent).
const DWORD MAGIC_OPT_DUR_PERCENT = 0x6E726570;

// A magic option of AddItem_EXT (the list of the tenth argument): the code name, the value and
// whether the value is used (else the option's descriptor draws one).
struct PC_ADD_ITEM_MAGIC_OPT
{
    std::string     strName;            // +00
    DWORD           dwValue;            // +1C
    DWORD           dwUseValue;         // +20 1: dwValue
};
typedef std::list<PC_ADD_ITEM_MAGIC_OPT> PCAddItemMagicOptList;

inline CDBTable* PC_ShardTable(unsigned int nIndex)
{
    if (!g_pShardDB)
        BSAssertFail();
    return g_pShardDB->GetTable(nIndex);
}

inline RefMagicOptTables* PC_MagicOptTables()
{
    return (RefMagicOptTables*)((BYTE*)GetSingleton_CGameReferenceData() + 0x268);
}

// The double of an unsigned DWORD (fild and the 2^32 correction of the original).
inline double PC_UnsignedToDouble(DWORD dw)
{
    double d = (double)(int)dw;
    if ((int)dw < 0)
        d += 4294967296.0;
    return d;
}

} // namespace

// 137 (0x4ED680): about the items of the code name (a 3-x item) in the inventory (kind 0), the
// pet (2) or the chest (3), from the first slot (-1: 0): mode 0 the slot of the first one (0xFF
// none), 1 its count, 2 the number of the items (bInDB the fifth argument). 0 otherwise.
int CGObjPC::InquireSameItem(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                             DWORD dwArg5)
{
    std::string strCodeName((const char*)dwArg2, strlen((const char*)dwArg2));
    const RefObjCommon* pRef = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
        GetSingleton_CGameReferenceData(), strCodeName);
    if (!pRef)
        return 0;
    WORD wTypeID = *(const WORD*)((const BYTE*)pRef + 0x80);
    if ((wTypeID & 2) || (wTypeID & 0x1C) != 0x0C)
        return 0;

    CGStorage* pStorage;
    switch (dwArg1)
    {
    case PC_ITEM_KIND_INVENTORY:
        pStorage = &m_Inventory;
        break;
    case PC_ITEM_KIND_COS:
        {
            DWORD dwUsable = 0;
            CGObjChar* pCOS = (CGObjChar*)m_COSManager.FindCartWithInventory((int*)&dwUsable);
            if (!pCOS)
                return 0;
            pStorage = &pCOS->m_Inventory;
        }
        break;
    case PC_ITEM_KIND_CHEST:
        pStorage = &m_Chest;
        break;
    default:
        return 0;
    }

    int nFirst = (int)dwArg4;
    if (nFirst == -1)
        nFirst = 0;
    switch (dwArg3)
    {
    case 0:
        {
            BYTE bySlot = 0xFF;
            GStorage_FindItemHasSameRefObj(pStorage, nFirst, pStorage->m_nSize,
                                           (RefObjCommon*)pRef, &bySlot);
            return bySlot;
        }
    case 1:
        {
            BYTE bySlot = 0xFF;
            CGItem* pItem = GStorage_FindItemHasSameRefObj(pStorage, nFirst, pStorage->m_nSize,
                                                           (RefObjCommon*)pRef, &bySlot);
            if (!pItem)
                return 0;
            return pItem->GetStockCount();
        }
    case 2:
        return GStorage_CountItemsHasSameRefObj(pStorage, (BOOL)dwArg5, nFirst,
                                                pStorage->m_nSize, (RefObjCommon*)pRef);
    default:
        BSAssertFail();
        return 0;
    }
}

// 138 (0x4ED880): the empty slots of the inventory from slot 13 (kind 0) or of the pet (2);
// 0x1843 for another kind (kind 3 asserted) or without a usable pet, 0x1807 when there is none.
BYTE CGObjPC::FindEmptySlotNum(DWORD dwArg1, DWORD dwArg2)
{
    WORD* pwResult = (WORD*)dwArg2;
    *pwResult = 1;
    CGObjChar* pOwner;
    CGStorage* pStorage;
    int nFirst = 0;
    switch (dwArg1)
    {
    case PC_ITEM_KIND_INVENTORY:
        pOwner = this;
        nFirst = PC_INVENTORY_FIRST_SLOT;
        pStorage = &m_Inventory;
        break;
    case PC_ITEM_KIND_COS:
        {
            DWORD dwUsable = 0;
            pOwner = (CGObjChar*)m_COSManager.FindCartWithInventory((int*)&dwUsable);
            if (!pOwner || !dwUsable)
            {
                *pwResult = 0x1843;
                return 0;
            }
            pStorage = &pOwner->m_Inventory;
        }
        break;
    case PC_ITEM_KIND_CHEST:
        BSAssertFail();
        // fall through
    default:
        *pwResult = 0x1843;
        return 0;
    }
    if (!pOwner || !pStorage)
        BSAssertFail();
    BYTE byCount = GStorage_FindTotalEmptySlot(pStorage, nFirst);
    if (!byCount)
        *pwResult = 0x1807;
    return byCount;
}

// 139 (0x4EE370): adds nCount items of the code name (a 3-x item) to the inventory (kind 0) or
// to the pet (2). Unless bNewStack, a binding option set that does not allow it (sub_6AD800) or
// there is no stack that takes them (sub_4B26C0), they go onto a stack of the player's inventory
// (result 0x189A; the item unless nMode is set). Otherwise a new item record on the first empty
// slot (0x1807 without one; nMode 1 only checks): equipment with the durability of the reference
// and the plus nOptLevel (at most 12), expendables nCount (1 .. MaxStack), the plus of a 3-3-11-1
// / -2 item nOptLevel2, the random (bRandomOpt) or the listed magic options, the binding option
// set of the name; it goes to the database with an AQ_StorageUpdater (result 1, the job;
// 0x1811 when the job fails, 0x1842 when the record does not become an item).
int CGObjPC::AddItem_EXT(int nArg1, const char* pszCodeName, int nCount, DWORD* pdwResult,
                         int nArg5, int nArg6, int nArg7, int nArg8, int nArg9, int nArg10,
                         int nArg11, int nArg12)
{
    WORD* pwResult = (WORD*)pdwResult;
    int bRandomOpt = nArg6;
    int nMode = nArg7;
    DWORD dwOptLevel = (DWORD)nArg8;
    PCAddItemMagicOptList* pMagicOpts = (PCAddItemMagicOptList*)nArg9;
    int bNewStack = nArg10;
    DWORD dwOptLevel2 = (DWORD)nArg11;
    const char* pszBindingOptions = (const char*)nArg12;

    if (!pszCodeName)
    {
        *pwResult = 3;
        return 0;
    }
    std::string strCodeName(pszCodeName, strlen(pszCodeName));
    const RefObjItem* pRef = (const RefObjItem*)GameReferenceData_FindObjByCodeName(
        GetSingleton_CGameReferenceData(), strCodeName);
    void* pBindingOptions = NULL;
    if (pszBindingOptions)
    {
        pBindingOptions = (void*)GameReferenceData_FindB0CByName(
            pszBindingOptions, GetSingleton_CGameReferenceData());
        if (!pBindingOptions)
        {
            *pwResult = 2;
            // BUG(GS-711): the character name is the format string of the log line.
            LogPrintf(0x2000001, GetCharName());
            return 0;
        }
    }
    *pwResult = 1;
    WORD wTypeID = pRef ? *(const WORD*)((const BYTE*)pRef + 0x80) : 0;
    if (!pRef || (wTypeID & 2) || (wTypeID & 0x1C) != 0x0C)
    {
        *pwResult = 3;
        return 0;
    }

    STORAGE_UPDATE update;
    update.m_pPC = this;
    update.m_by08 = (BYTE)nArg5;
    CGObjChar* pOwner;
    CGStorage* pStorage;
    int nFirst = 0;
    switch (nArg1)
    {
    case PC_ITEM_KIND_INVENTORY:
        update.m_byOperation = 0x0E;
        pOwner = this;
        update.m_dw30 = m_dwGameID;
        nFirst = PC_INVENTORY_FIRST_SLOT;
        pStorage = &m_Inventory;
        break;
    case PC_ITEM_KIND_COS:
        {
            DWORD dwUsable = 0;
            CGObjChar* pCOS = (CGObjChar*)m_COSManager.FindCartWithInventory((int*)&dwUsable);
            if (!pCOS || !dwUsable)
                return 0;
            pOwner = pCOS;
            update.m_byOperation = 0x15;
            pStorage = &pCOS->m_Inventory;
        }
        break;
    case PC_ITEM_KIND_CHEST:
        BSAssertFail();
        // fall through
    default:
        *pwResult = 0x1843;
        return 0;
    }
    update.m_pPC2 = (CGObjPC*)pOwner;

    BOOL bEquip = InstanceItem_IsTypeID(wTypeID, 1);
    if (bEquip == 1)
    {
        update.m_wCount = 1;
    }
    else if (InstanceItem_IsTypeID(wTypeID, 2) == 1)
    {
        update.m_wCount = 0;
    }
    else if (nCount > 0 && (unsigned int)nCount <= (unsigned int)pRef->MaxStack)
    {
        update.m_wCount = (WORD)nCount;
    }
    else
    {
        BSAssertFail();
        update.m_wCount = (WORD)pRef->MaxStack;
    }

    BYTE bySlot;
    if (!bNewStack && (!pBindingOptions || BindingOptionList_Sub6AD800(pBindingOptions)) &&
        (bySlot = GObjPC_FindStackSlotByCodeName(pszCodeName, this, nCount)) != 0xFF)
    {
        // BUG(GS-712): the stack is looked up in the player's inventory for a pet too.
        CGItem* pItem = NULL;
        if (!nMode)
        {
            pItem = GetInventoryItem(bySlot);
            update.m_adwParam[0] = 1;
            pItem->AddStockCount(nCount);
            GObjPC_SendItemChange(NULL, this, bySlot, 8, 0, 0);
        }
        *pwResult = 0x189A;
        return (int)pItem;
    }

    if (!pOwner || !pStorage)
        BSAssertFail();
    bySlot = GStorage_FindFirstEmptySlot(pStorage, nFirst);
    if (bySlot == 0xFF)
    {
        *pwResult = 0x1807;
        return 0;
    }
    if (nMode == 1)
    {
        *pwResult = 1;
        return 0;
    }
    update.m_bySlot = bySlot;

    CInstanceItem* pRecord =
        (CInstanceItem*)DBTable_CreateBoundHelper(PC_ShardTable(SHARDDB_TABLE_ITEMS));
    pRecord->InitData();
    if (dwOptLevel >= 12)
        dwOptLevel = 12;
    const CDBTableInfo& info = CInstanceItem::s_TableInfo;
    DBRecord_SetColumn(pRecord, info, pRecord->RefItemID, pRef->ID, 0);       // sub_42EC60
    DBRecord_SetColumn(pRecord, info, pRecord->Variance, 0, 4);              // sub_42FB80
    DBRecord_SetColumn(pRecord, info, pRecord->OptLevel, bEquip ? (BYTE)dwOptLevel : 0, 3);
    int nData;
    if (bEquip)
    {
        float fDur = pRef->Dur.L;
        nData = (int)fDur;
    }
    else
    {
        nData = (short)update.m_wCount;
    }
    DBRecord_SetColumn(pRecord, info, pRecord->Data, nData, 2);              // sub_42FC10
    if (InstanceItem_IsTypeID(wTypeID, 2) == 1)
    {
        if (update.m_wCount || pRecord->Data)
            BSAssertFail();
        update.m_wCount = 0;
        DBRecord_SetColumn(pRecord, info, pRecord->Data, 0, 2);
    }
    if (dwOptLevel2)
    {
        BYTE byOpt = 0;
        if (InstanceItem_IsTypeID(wTypeID, 3, 11, 2) || InstanceItem_IsTypeID(wTypeID, 3, 11, 1))
            byOpt = (BYTE)dwOptLevel2;
        DBRecord_SetColumn(pRecord, info, pRecord->OptLevel, byOpt, 3);
    }
    DBRecord_SetColumn(pRecord, info, pRecord->MagParamNum, 0, 5);           // sub_42EC80
    pRecord->ResolveRefObj();
    if (bRandomOpt == 1)
        GameReferenceData_RollMagicOptions(GetSingleton_CGameReferenceData(), pRecord);

    if (pMagicOpts && pMagicOpts->size())
    {
        for (PCAddItemMagicOptList::iterator it = pMagicOpts->begin(); it != pMagicOpts->end();
             ++it)
        {
            PC_ADD_ITEM_MAGIC_OPT& opt = *it;
            if (!opt.strName.size())
                continue;
            RefMagicOptGroupByName* pGroup =
                PC_MagicOptTables()->FindMagicOptByCodeName(opt.strName);
            if (!pGroup)
                continue;
            RefMagicOptLevel* pLevel = MagOptEachLevel_FindByID(pGroup, opt.dwValue);
            if (!pLevel)
                continue;
            unsigned int nIndex = pRecord->MagParamNum;
            if ((int)nIndex >= (int)((const RefObjItem*)pRecord->m_pRefObj)->MaxMagicOptCount)
                continue;
            DWORD dwValue = opt.dwUseValue == 1 ? opt.dwValue : pLevel->pDesc->Random();
            __int64 nParam = ((__int64)dwValue << 32) | pLevel->ID;
            InstanceItem_SetMagParam(pRecord, nIndex, nParam);
            DBRecord_SetColumn(pRecord, info, pRecord->MagParamNum, (BYTE)(nIndex + 1), 5);
            if (pLevel->pDesc->m_dwCode == MAGIC_OPT_DUR_PERCENT)
            {
                DWORD dwPercent = *(const DWORD*)((const BYTE*)pLevel->pDesc + 0x10);
                DWORD dwDur = (DWORD)pRecord->Data;
                int nAdd = (int)(PC_UnsignedToDouble(dwPercent) / 100.0 *
                                 PC_UnsignedToDouble(dwDur));
                if (nAdd < 0)
                    nAdd = 0;
                DBRecord_SetColumn(pRecord, info, pRecord->Data, (int)(dwDur + nAdd), 2);
            }
        }
    }

    CGItem* pItem = NULL;
    if (!pBindingOptions ||
        BindingOptionList_Apply(pBindingOptions, PC_ShardTable(SHARDDB_TABLE_BINDING_OPTIONS),
                                pRecord))
    {
        GOBJ_POSITION pos;
        pItem = GObjFactory_CreateItem(pRecord, GetSingleton_CGObjFactory(),
                                       *(DWORD*)GetWorldID(&pos), 0, 0, 1);
    }
    if (!pItem)
    {
        DBTable_ReleaseRecord(PC_ShardTable(SHARDDB_TABLE_ITEMS), pRecord);  // sub_972210
        *pwResult = 0x1842;
        return 0;
    }
    update.m_nItemSerial = pItem->GetSerial();
    pStorage->SetItem(bySlot, pItem);

    AQ_StorageUpdater* pJob = AQ_StorageUpdater::Alloc();
    if (pJob->Init(&update) && GameDBJob_Post(pJob, 1))
    {
        GetSingleton_CLogBuilder()->LogStorageUpdate(&update);
        return (int)pJob;
    }
    update.m_byOperation = 0xFF;
    GStorage_RemoveItemByUpdate(pStorage, &update, 1);
    *pwResult = 0x1811;
    if (pJob)
        pJob->ReturnToPool();
    return 0;
}

// 140 (0x4EEB70): deletes nCount (-1 or more than there are: all) of the item in the slot of the
// inventory (kind 0), of the pet (2) or, for kind 6, of the item in the storage of a 3-2-3-1
// container in the slot. Equipment only one by one (0x1814); nMode 1 only checks. A whole stack
// goes with an AQ_StorageUpdater, a part of it with an AQ_CharDataSaver (0x40 / 4); 0x1811
// when the job fails (the player is disconnected). The job on success.
int CGObjPC::DelItem_EXT(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4, DWORD dwArg5,
                         DWORD dwArg6)
{
    int nKind = (int)dwArg1;
    int nCount = (int)dwArg3;
    WORD* pwResult = (WORD*)dwArg4;
    *pwResult = 1;
    STORAGE_UPDATE update;
    update.m_pPC = this;
    update.m_by08 = (BYTE)dwArg5;

    CGStorage* pStorage;
    switch (dwArg1)
    {
    case PC_ITEM_KIND_INVENTORY:
        update.m_byOperation = 0x0F;
        update.m_pPC2 = this;
        pStorage = &m_Inventory;
        break;
    case PC_ITEM_KIND_COS:
        {
            DWORD dwUsable = 0;
            CGObjChar* pCOS = (CGObjChar*)m_COSManager.FindCartWithInventory((int*)&dwUsable);
            if (!pCOS || !dwUsable)
                return 0;
            update.m_byOperation = 0x16;
            update.m_pPC2 = (CGObjPC*)pCOS;
            update.m_dw30 = pCOS->m_dwGameID;
            pStorage = &pCOS->m_Inventory;
        }
        break;
    case PC_ITEM_KIND_LINKED:
        update.m_byOperation = 0x29;
        update.m_pPC2 = this;
        pStorage = &m_Inventory;
        break;
    case PC_ITEM_KIND_CHEST:
        BSAssertFail();
        // fall through
    default:
        *pwResult = 0x1843;
        return 0;
    }

    DWORD dwSlot = (BYTE)dwArg2;
    CGItem* pItem = pStorage->GetItem(dwSlot);
    if (!pItem)
    {
        *pwResult = 0x1809;
        return 0;
    }
    WORD wTypeID;
    if (nKind == PC_ITEM_KIND_LINKED &&
        InstanceItem_IsTypeID(*GObj_GetTID(pItem, &wTypeID), 2, 3, 1))
    {
        pStorage = GItem_GetLinkedStorage(pItem);
        BYTE bySub = GStorage_GetLatestAvailableSlot(pStorage);
        pItem = pStorage->GetItem(bySub);
        if (!pItem)
        {
            *pwResult = 0x1809;
            return 0;
        }
        update.m_bySrcSlot = bySub;
        update.m_adwParam[2] = dwSlot;
        update.m_adwParam[3] = GStorage_CountItemsHasSameRefObj(pStorage, TRUE, 0, 0, NULL);
    }
    else
    {
        update.m_bySrcSlot = (BYTE)dwArg2;
    }
    if (pItem->IsEquip() && nCount != 1)
    {
        *pwResult = 0x1814;
        return 0;
    }
    int nStock = pItem->GetStockCount();
    if (nCount < 0 || nCount > nStock)
        nCount = nStock;
    if (dwArg6 == 1)
    {
        *pwResult = 1;
        return 0;
    }
    update.m_wCount = (WORD)nCount;
    update.m_adwParam[1] = pItem->GetRefObjID();

    BOOL bWhole = nCount >= nStock;
    AQ_Base* pJob;
    if (bWhole)
    {
        update.m_nItemSerial = pItem->GetSerial();
        GStorage_RemoveItemByUpdate(pStorage, &update, 0);
        AQ_StorageUpdater* pUpdater = AQ_StorageUpdater::Alloc();
        pJob = pUpdater;
        if (!pUpdater->Init(&update))
        {
            *pwResult = 0x1811;
            pUpdater->ReturnToPool();
            pJob = NULL;
        }
    }
    else
    {
        if (!pItem->IsExpendables())
            BSAssertFail();
        pItem->AddStockCount(-nCount);
        AQ_CharDataSaver* pSaver = AQ_CharDataSaver::Alloc();
        pJob = pSaver;
        BOOL bInit;
        if (nKind == PC_ITEM_KIND_INVENTORY)
        {
            bInit = pSaver->Init(this, 0x40, 0);
        }
        else if (nKind == PC_ITEM_KIND_COS)
        {
            bInit = pSaver->Init(this, 4, 0);
        }
        else
        {
            BSAssertFail();
            bInit = FALSE;
        }
        if (!bInit)
        {
            *pwResult = 1;
            pSaver->ReturnToPool();
            pJob = NULL;
        }
    }

    if (*pwResult == 1 && pJob && !GameDBJob_Post(pJob, 1))
    {
        *pwResult = 0x1811;
        pJob->ReturnToPool();
        pJob = NULL;
    }
    if (*pwResult != 1)
    {
        if (*pwResult == 0x1811)
        {
            LogPrintf(0x1000000, "::DelItem_EXT() call AsyncQuery failed!! [MsgProcState: %d]",
                      m_pLifeState[4]);
            GObjPC_Disconnect(this, 4);
        }
        return 0;
    }
    if (!bWhole)
        GObjPC_SendItemChange(NULL, this, update.m_bySrcSlot, 8, 0, 0);
    if (!pJob)
        BSAssertFail();
    return (int)pJob;
}

// sub_4EFA00 (__stdcall, the inventory in esi unused; CGItemCOSSummoner::vf325 / vf326,
// CGObjPC::vf139 / vf140, sub_491890, sub_4EF8B0, sub_4FA8B0, sub_4FAAB0): 0x3040 with the
// slot, the mask and the fields of the item record it selects (1 RefItemID, 2 OptLevel, 4
// Variance, 8 the WORD / 0x10 the DWORD Data, 0x20 the magic parameters, 0x40 byValue, 0x80
// dwValue). 0 when the slot is empty.
int GObjPC_SendItemChange(CPCInventory* /*pInventory*/, CGObj* pOwner, BYTE bySlot, BYTE byMask,
                          BYTE byValue, DWORD dwValue)
{
    CGObjPC* pPC = (CGObjPC*)pOwner;
    CGItem* pItem = pPC->GetInventoryItem(bySlot);
    if (!pItem)
        return 0;
    CInstanceItem* pRecord = (CInstanceItem*)pItem->m_pRecord;
    CMsg* pMsg = pPC->AllocMsgForPeer(0x3040);
    pMsg->WriteBytes(&bySlot, 1);
    pMsg->WriteBytes(&byMask, 1);
    if (byMask & 1)
        pMsg->WriteBytes(&pRecord->RefItemID, 4);
    if (byMask & 2)
        pMsg->WriteBytes(&pRecord->OptLevel, 1);
    if (byMask & 4)
        pMsg->WriteBytes(&pRecord->Variance, 8);
    if (byMask & 8)
    {
        WORD wData = (WORD)pRecord->Data;
        pMsg->WriteBytes(&wData, 2);
    }
    else if (byMask & 0x10)
    {
        pMsg->WriteBytes(&pRecord->Data, 4);
    }
    if (byMask & 0x20)
    {
        pMsg->WriteBytes(&pRecord->MagParamNum, 1);
        for (unsigned int i = 0; i < pRecord->MagParamNum; ++i)
            pMsg->WriteBytes(&pRecord->MagParam[i], 8);
    }
    if (byMask & 0x40)
        pMsg->WriteBytes(&byValue, 1);
    if (byMask & 0x80)
        pMsg->WriteBytes(&dwValue, 4);
    return pPC->SendMsgToPeer(pMsg);
}

// 199 (0x4F15B0): the empty slots of the inventory from nFirst to nEnd (-1: the used size);
// 0x1807 when there is none, 0x1843 for another kind.
int CGObjPC::CountEmptyInventory(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4)
{
    WORD* pwResult = (WORD*)dwArg2;
    CGStorage* pStorage = NULL;
    int nFirst = 0;
    int nEnd = 0;
    *pwResult = 1;
    switch (dwArg1)
    {
    case PC_ITEM_KIND_INVENTORY:
        nEnd = (int)dwArg4;
        nFirst = (int)dwArg3;
        pStorage = &m_Inventory;
        if (nEnd == -1)
            nEnd = pStorage->m_nSize;
        if (!this || !pStorage)
            BSAssertFail();
        break;
    case PC_ITEM_KIND_COS:
        // BUG(GS-713): asserted, then the empty slots of no storage are counted.
        BSAssertFail();
        *pwResult = 0x1843;
        BSAssertFail();
        break;
    case PC_ITEM_KIND_CHEST:
        BSAssertFail();
        // fall through
    default:
        *pwResult = 0x1843;
        return 0;
    }
    int nEmpty = GStorage_CountEmptySlot(pStorage, nFirst, nEnd);
    if (!nEmpty)
        *pwResult = 0x1807;
    return nEmpty;
}

// sub_6AD800 (list in eax; GS104, the class of the binding option list is not declared yet):
// bit 1 of the BYTE +8 is clear.
BOOL BindingOptionList_Sub6AD800(void* pList)
{
    return (BYTE)(~*((BYTE*)pList + 8) & 2) >> 1;
}
